// Study Game Ability System _Hades

/**
 * @file TargetDataUnderMouse.cpp
 * @brief AbilityTask 实现：本地控制端采集鼠标光标下的命中结果，同步给服务器并在两端广播 ValidData。
 *        光标命中角色时，落点会被收敛到该角色的中心点（胶囊体中心），而不是鼠标在模型表面上的命中位置。
 *
 * 三条执行阶段（与文件内编号一致）：
 *   第 0 步 CreateTargetDataUnderMouse：只 new 出 Task 并挂到技能上；
 *   第 1 步 Activate：按"是否本地控制"分流——本地采集，远程注册回调；
 *   第 2 步 SendMouseCursorData：开预测窗口 → 射线检测 →（命中角色则换算成角色中心）→ 本地广播 → Server RPC 同步；
 *   第 3 步 OnTargetDataReplicatedCallback：远程端收到数据后清缓存并广播。
 *
 * 本 Task 不主动 EndTask()：它只产出一次目标数据，生命周期跟着技能走
 * （技能 EndAbility 时由 GAS 统一清理所有 Task），因此广播完不需要也不应该自己结束。
 */

#include "AbilitySystem/AbilityTasks/TargetDataUnderMouse.h"

#include "AbilitySystemComponent.h"	// ServerSetReplicatedTargetData / 复制数据缓存 / 目标数据委托都在这里
// 备注：FGameplayAbilityTargetData_SingleTargetHit、FGameplayAbilityTargetDataHandle 等类型来自
//       Abilities/GameplayAbilityTargetTypes.h，由 AbilityTask.h 间接包含，无需再写 include。
#include "GameFramework/Character.h"	// ACharacter：判断光标命中的是不是"角色"，并取它的中心点
#include "Aura/Aura.h"				// ECC_Click：点击射线专用通道
#include "Player/AuraPlayerController.h" // TraceCursorUnderMouse：与光标高亮共用"跳过已淡出遮挡物"的瞄准规则

// ═════════════════════════════════════════════════════════════════════════════
// 第 0 步：工厂函数 —— 只做"创建对象 + 注册进技能"，不做任何业务逻辑
// 触发时机：GA_FireBall 蓝图里 TargetDataUnderMouse 节点执行时，
//           引擎的 Latent 节点（K2Node_LatentAbilityCall）调用这个 static 函数。
// ═════════════════════════════════════════════════════════════════════════════
UTargetDataUnderMouse* UTargetDataUnderMouse::CreateTargetDataUnderMouse(UGameplayAbility* OwningAbility)
{
	// NewAbilityTask<T>(ThisAbility) 内部（AbilityTask.h:136-147）做了三件事：
	//   1) NewObject<T>() 创建 Task 实例（UObject，生命周期受 GC/技能管理）；
	//   2) MyObj->InitTask(*ThisAbility, ThisAbility->GetGameplayTaskDefaultPriority())
	//      把 Task 挂到技能的 Task 列表上，并填充基类的 Ability / AbilitySystemComponent /
	//      TasksComponent 指针 —— 所以后面 Activate() 里能直接用这些成员；
	//   3) DebugRecordAbilityTaskCreatedByAbility() 做调试记录（统计/调试用）。
	//
	// 注意：工厂函数里不要写逻辑、不要广播委托（AbilityTask.h:31-33 的官方约定）。
	UTargetDataUnderMouse* MyObj = NewAbilityTask<UTargetDataUnderMouse>(OwningAbility);
	return MyObj;
}

// ═════════════════════════════════════════════════════════════════════════════
// 第 1 步：Activate() —— 任务真正开始执行的地方
// 蓝图里工厂节点执行后会自动调用 ReadyForActivation() → 内部调用本函数；
// 如果是在纯 C++ 里手工创建 Task，必须自己显式调用 ReadyForActivation()。
// ═════════════════════════════════════════════════════════════════════════════
void UTargetDataUnderMouse::Activate()
{
	// 1.1 必须调用父类：UAbilityTask::Activate() 会设置 Task 的运行/激活状态等，
	//     后面的 ShouldBroadcastAbilityTaskDelegates() 依赖这套状态。
	Super::Activate();

	// 1.2 用"是不是本地控制"把逻辑分成两条完全不同的路径：
	//     - 拥有者客户端（以及单机/ListenServer 的主机）：鼠标在本机，自己采集数据；
	//     - 服务器上为非本地控制的角色、或别的代理：没有鼠标光标，只能等客户端同步数据。
	if (Ability->GetCurrentActorInfo()->IsLocallyControlled())
	{
		// 1.3 本地控制路径：采集鼠标下的目标 → 广播 → 同步给服务器
		SendMouseCursorData();
	}
	else
	{
		// 1.4 远程路径：向 ASC 注册"目标数据已设置"的回调
		//     key = (技能实例句柄 SpecHandle, 本次激活的预测键 PredictionKey)
		//     用这个组合做 key，保证只有"本次激活、本技能"的数据才会进这个回调，不会串台。
		const FGameplayAbilitySpecHandle SpecHandle = GetAbilitySpecHandle();
		const FPredictionKey ActivationPredictionKey = GetActivationPredictionKey();
		// AbilityTargetDataSetDelegate(...) 语义是 FindOrAdd：返回 ASC 内部
		// AbilityTargetDataMap[SpecHandle+PredictionKey].TargetSetDelegate，并在这里挂上我们的回调。
		AbilitySystemComponent.Get()->AbilityTargetDataSetDelegate(SpecHandle, ActivationPredictionKey).AddUObject(this, &UTargetDataUnderMouse::OnTargetDataReplicatedCallback);

		// 1.5 处理竞态（这是最容易看漏的一步）：
		//     客户端的 ServerSetReplicatedTargetData RPC 有可能"先于"本 Task 激活而到达服务器，
		//     此时数据已经躺在 ASC 的缓存里、委托也已经广播过一次（没人听）。
		//     CallReplicatedTargetDataDelegatesIfSet() 会去查缓存（AbilitySystemComponent_Abilities.cpp:4090）：
		//        - 若数据已到：用缓存里的预测键开一个 FScopedPredictionWindow，立刻广播委托，
		//          触发我们刚注册的 OnTargetDataReplicatedCallback，返回 true；
		//        - 若数据没到：返回 false（这次的 delegate 只是被 Add，等 RPC 到了再广播）。
		const bool  bCallDelegate = AbilitySystemComponent.Get()->CallReplicatedTargetDataDelegatesIfSet(SpecHandle, ActivationPredictionKey);
		if (!bCallDelegate)
		{
			// 1.6 数据还没来：把 Task 标记为"等待远程玩家数据"
			//     内部：WaitStateBitMask |= WaitingOnUser，并 Ability->NotifyAbilityTaskWaitingOnPlayerData(this)
			//     （AbilityTask.cpp:234-241）。作用是：
			//       - 让技能知道还有一个 Task 在等远程数据，不能当作"任务已全部结束"；
			//       - 如果远端（客户端）已经把技能结束了，服务器这边会 ForceCancelAbilityDueToReplication
			//         直接把技能强制取消（GameplayAbility.cpp:2298-2308），避免技能悬挂。
			SetWaitingOnRemotePlayerData();
		}
	}
}

// ═════════════════════════════════════════════════════════════════════════════
// 第 2 步：SendMouseCursorData() —— 只在本地控制端执行：采集鼠标目标 → 同步服务器 → 本地广播
// ═════════════════════════════════════════════════════════════════════════════
void UTargetDataUnderMouse::SendMouseCursorData() const
{
	// 2.1 开一个"预测窗口"（RAII，函数结束自动关闭）。
	//     作用：让本次预测拥有有效的 ScopedPredictionKey，从而
	//       - 后续 ServerSetReplicatedTargetData 能带上正确的 CurrentPredictionKey；
	//       - 期间触发的 GameplayEffect 等也能挂到同一个预测键上做客户端预测/回滚。
	FScopedPredictionWindow ScopedPrediction(AbilitySystemComponent.Get());
	
	// 2.2 取当前角色信息里的玩家控制器；再用它把"鼠标屏幕坐标"反投影到世界里做射线检测。
	//     检测走 AAuraPlayerController::TraceCursorUnderMouse（而不是 GetHitResultUnderCursor）：
	//     它用 LineTraceMultiByChannel 检查 Click 通道上的命中，并按 UAuraFadeSubsystem 的判定
	//     跳过此刻已经透明（淡出）的墙——这样透过半透明的墙也能瞄准墙后的敌人，且与鼠标高亮
	//     使用完全相同的目标选择规则（见 AuraPlayerController.h 中 TraceCursorUnderMouse 的说明）。
	//     ECC_Click 只检测对 Click 通道有响应的物体：地面默认 Block 会挡住射线；
	//     角色的 Pawn / CharacterMesh 碰撞体由 AuraCharacterBase 构造函数显式设为 Block，
	//     否则射线会直接穿过角色打到地面。
	const APlayerController* PC = Ability->GetCurrentActorInfo()->PlayerController.Get();
	if (!PC) return;

	FHitResult CursorHit;
	if (const AAuraPlayerController* AuraPC = Cast<AAuraPlayerController>(PC))
	{
		// 反投影失败时 TraceCursorUnderMouse 不会写入有效落点，此时必须放弃本次采集：
		// 否则会把默认的 (0,0,0) 当成落点同步给服务器，投射物朝世界原点飞
		const EAuraCursorTraceResult TraceResult = AuraPC->TraceCursorUnderMouse(CursorHit);
		if (TraceResult == EAuraCursorTraceResult::Invalid) return;
		// 指向天空、且"与角色水平面求交"也拿不到点（相机几乎水平）时，Location 仍是默认的 (0,0,0)：
		// 这种"没有落点"的数据同样不该发出去
		if (TraceResult != EAuraCursorTraceResult::Hit && CursorHit.Location.IsNearlyZero()) return;
	}
	else
	{
		// 兜底：控制器不是 Aura 子类时退回引擎的单次光标检测
		PC->GetHitResultUnderCursor(ECC_Click, false, CursorHit);
	}
	
	// 2.3 命中角色时把落点收敛到角色中心点。
	//     鼠标射线命中角色时，ImpactPoint/Location 落在"模型朝向摄像机那一侧的表面"上；
	//     俯视角下那往往就是脚下或身体边缘，直接把鼠标位置当落点，投射物容易打在角色脚边，
	//     或者贴着模型擦过去而打不中。这里把落点换成角色的中心点（Actor 原点 = 胶囊体中心，
	//     位于身体中段），让"瞄准谁"等价于"打向谁的身体中心"。
	//     只改 Location 与 ImpactPoint：
	//       - HitActor 必须原样保留，蓝图还要靠它判断"这次选中的是不是角色/敌人"；
	//       - TraceStart / TraceEnd / ImpactNormal 描述的是射线本身的几何关系，保持原样，
	//         不伪造出一个"不存在的命中"。
	//     不需要先判 bBlockingHit：没命中时 GetActor() 就是 nullptr，Cast 会直接失败。
	//     命中时 Location 与 ImpactPoint 本来就是同一个点，两个都写，蓝图取哪个字段都正确。
	if (const ACharacter* HitCharacter = Cast<ACharacter>(CursorHit.GetActor()))
	{
		// 默认 Character 的 Capsule 是根组件且位于 Actor 原点，因此 GetActorLocation()
		// 就是胶囊体中心（身体中段）。即使某个 BP 改了网格偏移，取的仍然是"身体中心"；
		// 比网格体包围盒中心更稳定——包围盒会随动画和武器摆动而漂移。
		const FVector CharacterCenter = HitCharacter->GetActorLocation();
		CursorHit.Location = CharacterCenter;
		CursorHit.ImpactPoint = CharacterCenter;
	}
	
	// 2.4 把命中结果包成 GAS 的目标数据结构：
	//     先用 new 造一个 FGameplayAbilityTargetData_SingleTargetHit（它带虚函数、要被 TSharedPtr 托管），
	//     填好 HitResult 后交给 DataHandle::Add()，所有权随即转交给句柄，不需要我们 delete。
	FGameplayAbilityTargetDataHandle DataHandle;
	FGameplayAbilityTargetData_SingleTargetHit* Data = new FGameplayAbilityTargetData_SingleTargetHit();
	
	Data->HitResult = CursorHit;
	DataHandle.Add(Data);
	
	// 2.5 把目标数据同步给服务器。
	//     ServerSetReplicatedTargetData 是一个 UFUNCTION(Server, reliable, WithValidation) 的 RPC
	//     （AbilitySystemComponent.h:1572），只在客户端拥有该 ASC 时才会真正发网络包；
	//     参数依次是：
	//       - 本技能的 SpecHandle：告诉服务器"这是哪个技能实例要的数据"；
	//       - 本次激活的预测键：服务器用它把数据配对回对应的技能激活；
	//       - DataHandle：目标数据本体；
	//       - FGameplayTag()：ApplicationTag，本类不用，留空；
	//       - ScopedPredictionKey：上面预测窗口当前生效的预测键（本次预测的"当前键"）。
	//     服务器收到后执行 ServerSetReplicatedTargetData_Implementation
	//     （AbilitySystemComponent_Abilities.cpp:4007）：写入 AbilityTargetDataMap[SpecHandle+PredictionKey]，
	//     置 bTargetConfirmed=true，并广播 TargetSetDelegate → 触发第 3 步的回调。
	//     单机/ListenServer 主机自己就是权威，这个 Server RPC 会直接本地执行，不会真的发包。
	AbilitySystemComponent->ServerSetReplicatedTargetData(
		GetAbilitySpecHandle(),
		GetActivationPredictionKey(),
		DataHandle,
		FGameplayTag(),
		AbilitySystemComponent->ScopedPredictionKey);
	
	// 2.6 本地立刻广播 ValidData：这样技能在客户端"当场"就能拿到目标数据，
	//     不必等服务器 RPC 往返，这就是 GAS 的预测手感。
	//     ShouldBroadcastAbilityTaskDelegates() 会检查 Ability && Ability->IsActive()
	//     （AbilityTask.cpp:197-207）：技能已经结束就不再广播，避免往已销毁的蓝图图里回调。
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		ValidData.Broadcast(DataHandle);
	}
}

// ═════════════════════════════════════════════════════════════════════════════
// 第 3 步：OnTargetDataReplicatedCallback() —— 服务器/代理端：客户端数据到达后的收尾
// 触发来源有两个：
//   a) 正常时序：客户端 RPC 到达 → ServerSetReplicatedTargetData_Implementation 广播 TargetSetDelegate
//      （AbilitySystemComponent_Abilities.cpp:4030）；
//   b) 竞态时序：数据先到，Activate() 里的 CallReplicatedTargetDataDelegatesIfSet 补广播。
// ═════════════════════════════════════════════════════════════════════════════
void UTargetDataUnderMouse::OnTargetDataReplicatedCallback(const FGameplayAbilityTargetDataHandle& DataHandle, FGameplayTag ActivationTag) const
{
	// 3.0 关于两个不像"业务参数"的参数：
	//     ActivationTag 是 ASC 广播委托时带上的 ApplicationTag（对应 ServerSetReplicatedTargetData 的第 4 个参数），
	//     本类发 RPC 时传的是空 FGameplayTag，所以这个值在这里恒为空、不使用；
	//     函数声明为 const 是因为回调只负责把数据转发到广播口，不修改 Task 自身状态。
	// 3.1 消费（清空）ASC 里缓存的目标数据与确认标记（AbilitySystemComponent_Abilities.cpp:3900）。
	//     数据只应该被这次技能激活使用一次，不清掉的话会被下一次激活/下一次查询重复拿到。
	//     顺序上先消费再广播：这样广播进技能蓝图后，蓝图的后续逻辑再去查 ASC 也拿不到这份旧数据。
	AbilitySystemComponent->ConsumeClientReplicatedTargetData(GetAbilitySpecHandle(), GetActivationPredictionKey());
	// 3.2 把数据往上交给技能蓝图（与本地路径同一个输出口 ValidData）。
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		ValidData.Broadcast(DataHandle);
	}
}
