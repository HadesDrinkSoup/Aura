// Study Game Ability System _Hades

/**
 * @file AuraPlayerController.cpp
 * @brief 玩家控制器实现 —— 处理玩家输入并将移动指令转发给受控 Pawn。
 *
 * 该类继承自 APlayerController，使用 Enhanced Input 系统绑定输入操作。
 * 主要职责：
 * - 在 BeginPlay 中配置鼠标光标和输入模式（Game & UI）
 * - 注册 AuraContext（输入映射上下文）
 * - 在 SetupInputComponent 中将 MoveAction 绑定到 OnMove 回调
 * - OnMove 负责根据控制器的 Yaw 朝向将二维输入向量转化为世界空间移动
 */

#include "Player/AuraPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "Input/AuraEnhancedInputComponent.h"
#include "Interface/EnemyInterface.h"
#include "Player/AuraPlayerState.h"
#include "UI/Widget/WidgetComponent/FloatingTextWidgetComponent.h"
#include "Aura/Aura.h"
#include "World/AuraFadeSubsystem.h"
// 相机遮挡检测需要用到相机位置、射线查询与 PrimitiveComponent 的碰撞响应接口
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

// -----------------------------------------------------------------------------
// 构造 & 初始化
// -----------------------------------------------------------------------------

AAuraPlayerController::AAuraPlayerController()
{
	// 启用网络复制，使该 PlayerController 在多人环境下能被同步到其他客户端
	bReplicates = true;
}

void AAuraPlayerController::PlayerTick(const float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	// 光标高亮：TraceCursorUnderMouse 会向 UAuraFadeSubsystem 询问"这个命中点此刻是否处于淡出状态"，
	// 已经透明（可透视）的墙不会再抢走点击
	// 传 DeltaTime 给 UpdateCursorTarget：鼠标/相机都静止时按 CursorRefreshInterval 节流，省掉每帧射线
	UpdateCursorTarget(DeltaTime);
}

void AAuraPlayerController::ShowFloatingText(const float InDamage, AActor* TargetActor, const bool bIsDodge, const bool bIsCriticalHit) const
{
	// 只在本机执行：调用方是本地客户端上的 GC_Damage，服务器/其它客户端不会走到这里。
	if (!IsLocalController() || !FloatingTextWidgetClass || !IsValid(TargetActor)) return;
	UFloatingTextWidgetComponent* FloatingText = NewObject<UFloatingTextWidgetComponent>(TargetActor, FloatingTextWidgetClass);
	FloatingText->RegisterComponent();
	FloatingText->AttachToComponent(TargetActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	FloatingText->SetFloatingText(InDamage, bIsDodge, bIsCriticalHit);
}

void AAuraPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 缓存淡出判定子系统：TraceCursorUnderMouse 每帧都要问它"这点是否透明"，
	// 每帧 GetSubsystem 查表虽然不贵，但没有理由不做成一次缓存（弱指针，换图自动失效）
	CachedFadeSubsystem = UAuraFadeSubsystem::Get(GetWorld());

	// --- 光标 & 输入模式 ---
	// 显示鼠标光标，使玩家可以同时与 UI 和游戏世界交互
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;

	FInputModeGameAndUI InputModeData;
	// 不将鼠标锁定到视口 —— 允许鼠标自由移出窗口
	InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	// 鼠标捕获期间仍显示光标，避免光标突然消失
	InputModeData.SetHideCursorDuringCapture(false);
	SetInputMode(InputModeData);

	// --- 注册 Enhanced Input 映射上下文 ---
	// 通过 LocalPlayer 获取 EnhancedInput 子系统，并将 AuraContext 映射上下文添加到最高优先级
	// 注意：每个 LocalPlayer 有自己独立的 EnhancedInput 子系统，因此客户端各自注册即可
	if (const ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(Player))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (AuraContext)
			{
				// 优先级 0 表示最高优先级（数字越小优先级越高）
				Subsystem->AddMappingContext(AuraContext, 0);
			}
		}
	}
}

// -----------------------------------------------------------------------------
// 输入绑定
// -----------------------------------------------------------------------------

void AAuraPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// 将输入组件转换为 EnhancedInputComponent 以支持 Enhanced Input 绑定
	if (UAuraEnhancedInputComponent* AuraEnhancedInput = CastChecked<UAuraEnhancedInputComponent>(InputComponent))
	{
		// 绑定 MoveAction：在 Triggered 阶段持续调用 OnMove，实现按住方向键/WASD 时的连续移动
		AuraEnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAuraPlayerController::Move);
		AuraEnhancedInput->BindAbilityActions(AuraInputConfig, this, &ThisClass::AbilityInputTagPressed, &ThisClass::AbilityInputTagReleased, &ThisClass::AbilityInputTagHeld);
	}
}

// -----------------------------------------------------------------------------
// 输入回调
// -----------------------------------------------------------------------------

void AAuraPlayerController::Move(const FInputActionValue &Value)
{
	if (APawn* ControlledPawn = GetPawn())
	{
		// 从 InputActionValue 中提取二维移动向量
		// X = 水平分量（左右），Y = 垂直分量（前后）
		const FVector2D MovementVector = Value.Get<FVector2D>();

		// 基于控制器的 Yaw 旋转构建世界空间方向向量
		// 仅使用 Yaw（忽略 Pitch 和 Roll），保证移动始终在水平面上
		const FRotator YawRotation(0.f, GetControlRotation().Yaw, 0.f);

		// 从旋转矩阵中提取前向和右向单位轴
		// X 轴 = Forward，Y 轴 = Right
		const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector Right   = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// 将输入分量分别沿 Forward 和 Right 轴施加到受控 Pawn
		// MovementVector.Y = 前后输入（W/S 或摇杆上下）→ 沿 Forward 移动
		// MovementVector.X = 左右输入（A/D 或摇杆左右）→ 沿 Right  移动
		ControlledPawn->AddMovementInput(Forward, MovementVector.Y);
		ControlledPawn->AddMovementInput(Right, MovementVector.X);
	}
}

EAuraCursorTraceResult AAuraPlayerController::TraceCursorUnderMouse(FHitResult& OutValidHit) const
{
	// 从屏幕光标反投影出一条世界空间射线。
	// 光标射线只认 Click 通道（不是 Visibility：Visibility 还要留给 AI 视线等其它逻辑）。
	//
	// 关于"淡出的墙"：视觉透明由材质渲染但碰撞仍在，所以这里要跳过"此刻透明"的墙。
	// 该判定不在这里猜，统一交给 UAuraFadeSubsystem（按"命中点到相机的距离"与材质参数比较）。
	FVector WorldLocation, WorldDirection;
	if (!DeprojectMousePositionToWorld(WorldLocation, WorldDirection)) return EAuraCursorTraceResult::Invalid;

	const FVector TraceEnd = WorldLocation + WorldDirection * 100000.f;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AuraCursorTrace), false);
	// 光标射线忽略自己：否则鼠标移到角色身上时，射线会先停在自身胶囊上，把"瞄准点"变成自己
	if (const APawn* ControlledPawn = GetPawn())
	{
		QueryParams.AddIgnoredActor(ControlledPawn);
	}

	// 命中判定用的淡出子系统：优先用 BeginPlay 缓存的指针；
	// 缓存为空（BeginPlay 之前被调用、或子系统尚未创建）时才回退到每帧查表
	const UAuraFadeSubsystem* FadeSubsystem = CachedFadeSubsystem.Get();
	if (FadeSubsystem == nullptr)
	{
		FadeSubsystem = UAuraFadeSubsystem::Get(GetWorld());
	}
	// 判定口径必须与材质一致：材质按"像素到相机的距离"溶解，所以这里也取相机位置，
	// 而不是反投影射线起点（两者在同一位置时才是等价的，分开写清楚避免以后改错）
	const FVector ViewLocation = PlayerCameraManager ? PlayerCameraManager->GetCameraLocation() : WorldLocation;

	OutValidHit.Reset();
	// 任意一轮射线命中过东西就置 true：用来区分"光标指向虚空"与"命中的全是淡出物"
	bool bHitAnything = false;

	TArray<FHitResult> CursorHits;
	// 引擎的多重检测遇到第一个 Blocking 命中就停止收集，看不到墙后的目标；
	// 因此命中淡出物时把它加入忽略列表后重打一条射线，直到第一个"未淡出"的命中。
	// 上限防止极端情况下（大量叠在一起的淡出物）死循环。
	for (int32 Iteration = 0; Iteration < 16; ++Iteration)
	{
		CursorHits.Reset();
		GetWorld()->LineTraceMultiByChannel(CursorHits, WorldLocation, TraceEnd, ECC_Click, QueryParams);
		if (CursorHits.Num() == 0) break;
		bHitAnything = true;

		// 命中结果按距离由近到远排列，第一个就是这条射线上最近的阻挡物
		const FHitResult& NearestHit = CursorHits[0];
		const UPrimitiveComponent* HitComponent = NearestHit.GetComponent();
		// 是否"此刻透明"统一由 UAuraFadeSubsystem 回答：它比较"命中点到相机的距离"与材质参数，
		// 所以半面墙淡出时只有真正透明的那一段能点穿，与材质逐像素的结果保持一致
		const bool bFaded = FadeSubsystem && HitComponent && FadeSubsystem->IsFadedAt(HitComponent, NearestHit.ImpactPoint, ViewLocation);
		if (!bFaded)
		{
			OutValidHit = NearestHit;
			break;
		}

		// 该像素处已经是透明的墙：忽略整个组件再打一次，继续找它后面的目标
		QueryParams.AddIgnoredComponent(HitComponent);
	}

	if (OutValidHit.bBlockingHit) return EAuraCursorTraceResult::Hit;

	// 没有有效命中（光标指向天空，或淡出墙后既没有敌人也没有地面）时，
	// 退化成"光标射线与角色所在水平面的交点"：技能落点仍然沿玩家所指的方向，
	// 而不是默认的 (0,0,0)——后者会让投射物朝世界原点乱飞。
	// 这只是一个兜底落点：bBlockingHit 仍为 false，高亮路径不会把它当成目标。
	if (const APawn* ControlledPawn = GetPawn())
	{
		const float PlaneZ = ControlledPawn->GetActorLocation().Z;
		if (!FMath::IsNearlyZero(WorldDirection.Z, 0.001f))
		{
			const float IntersectT = (PlaneZ - WorldLocation.Z) / WorldDirection.Z;
			if (IntersectT > 0.f)
			{
				OutValidHit.Location = WorldLocation + WorldDirection * IntersectT;
				OutValidHit.ImpactPoint = OutValidHit.Location;
				OutValidHit.TraceStart = WorldLocation;
				OutValidHit.TraceEnd = OutValidHit.Location;
			}
		}
	}

	return bHitAnything ? EAuraCursorTraceResult::FadedOnly : EAuraCursorTraceResult::Nothing;
}

bool AAuraPlayerController::ShouldRefreshCursorTarget(const float DeltaSeconds)
{
	// 关闭节流（<=0）时退回每帧重算，方便逐帧排查
	if (CursorRefreshInterval <= 0.f) return true;

	TimeSinceCursorRefresh += DeltaSeconds;

	// 鼠标：窗口失焦 / 鼠标不在视口时 GetMousePosition 返回 false，
	// 这种状态下不做“没动就跳过”的判断，避免高亮因为拿不到坐标而卡死
	float MouseX = 0.f;
	float MouseY = 0.f;
	const bool bHasMouse = GetMousePosition(MouseX, MouseY);
	const FVector2D MousePosition(MouseX, MouseY);

	FVector CameraLocation = FVector::ZeroVector;
	FRotator CameraRotation = FRotator::ZeroRotator;
	if (const APlayerCameraManager* CameraManager = PlayerCameraManager)
	{
		CameraLocation = CameraManager->GetCameraLocation();
		CameraRotation = CameraManager->GetCameraRotation();
	}

	// 首帧没有基准快照，必须完整算一次
	const bool bMouseMoved = !bHasCursorSnapshot || !bHasMouse || !MousePosition.Equals(LastMousePosition, 0.5f);

	// 0.01 的容差：相机静止时矩阵反算会有浮点抖动，严格相等会退化成每帧都算
	const bool bCameraMoved = !bHasCursorSnapshot || !CameraLocation.Equals(LastCameraLocation, 0.01f) || !CameraRotation.Equals(LastCameraRotation, 0.01f);

	// 兜底：即使光标和相机都静止，也按固定间隔重算一次。
	// 因为世界也在动（敌人走进光标、场景物体移动），完全依赖输入变化会让高亮“卡住”在上一帧结论
	const bool bStale = TimeSinceCursorRefresh >= CursorRefreshInterval;

	if (!bMouseMoved && !bCameraMoved && !bStale) return false;

	// 记录本次快照，下一次从这一刻开始比较
	LastMousePosition = MousePosition;
	LastCameraLocation = CameraLocation;
	LastCameraRotation = CameraRotation;
	TimeSinceCursorRefresh = 0.f;
	bHasCursorSnapshot = true;
	return true;
}

void AAuraPlayerController::UpdateCursorTarget(const float DeltaSeconds)
{
	// 帧级节流：鼠标与相机都静止时跳过光标射线，只按 CursorRefreshInterval 兜底重算
	if (!ShouldRefreshCursorTarget(DeltaSeconds)) return;

	// 沿光标射线多重检测，跳过"已淡出"的遮挡物；规则与技能瞄准共用（见 TraceCursorUnderMouse）
	FHitResult CursorHit;
	const EAuraCursorTraceResult TraceResult = TraceCursorUnderMouse(CursorHit);
	// 反投影失败（例如窗口失去焦点）：本帧不参与高亮判定，保持上一帧状态
	if (TraceResult == EAuraCursorTraceResult::Invalid) return;
	// 光标指向天空 / 无碰撞区域：保持上一帧结论，与旧实现一致
	if (TraceResult == EAuraCursorTraceResult::Nothing) return;
	// 剩下的可能是 Hit，也可能是 FadedOnly（命中的全是淡出物、墙后没有东西）。
	// 后者 GetActor() 为空，交给下面的比较逻辑正常清空高亮即可。

	// 帧状态：保存上一帧命中的 Actor，更新当前帧命中
	LastActor = CurrentActor;
	CurrentActor = Cast<IEnemyInterface>(CursorHit.GetActor());

	// --- 高亮状态切换逻辑 ---
	// 仅当目标发生变化时才更新高亮：先取消旧目标，再高亮新目标
	if (CurrentActor != LastActor)
	{
		if (LastActor != nullptr)
		{
			LastActor->UnHighlightActor();
		}
		if (CurrentActor != nullptr)
		{
			CurrentActor->HighlightActor();
		}
	}
}

// -----------------------------------------------------------------------------
// 能力输入回调
// 由 BindAbilityActions 在 SetupInputComponent 中绑定，分别对应输入动作的
// Started / Completed / Triggered 阶段。这里只负责「输入事件 → ASC」的转发，
// 真正的能力激活 / 触发逻辑在 UAuraAbilitySystemComponent 中处理。
// -----------------------------------------------------------------------------

void AAuraPlayerController::AbilityInputTagPressed(const FGameplayTag InputTag)
{
	// 按下（Started）→ 转发给 ASC，处理能力的「按下」事件
	GetASC()->AbilityInputTagPressed(InputTag);
}

void AAuraPlayerController::AbilityInputTagReleased(const FGameplayTag InputTag)
{
	if (GetASC() == nullptr) return;
	// 松开（Completed）→ 转发给 ASC，处理能力的「松开」事件（如蓄力技能施放）
	GetASC()->AbilityInputTagReleased(InputTag);
}

void AAuraPlayerController::AbilityInputTagHeld(const FGameplayTag InputTag)
{
	if (GetASC() == nullptr) return;
	// 按住（Triggered，每帧触发）→ 转发给 ASC，负责激活尚未激活的能力
	GetASC()->AbilityInputTagHeld(InputTag);
}

UAuraAbilitySystemComponent* AAuraPlayerController::GetASC()
{
	// 懒加载缓存：首次调用时借道 PlayerState 获取 ASC，之后直接返回缓存指针
	if (AuraAbilitySystemComponent == nullptr)
	{
		// ASC 由 AAuraPlayerState 持有（见其构造函数），PlayerController 仅缓存引用
		if (const AAuraPlayerState* AuraPlayerState = GetPlayerState<AAuraPlayerState>())
		{
			AuraAbilitySystemComponent = AuraPlayerState->GetAbilitySystemComponent();
		}
	}
	return AuraAbilitySystemComponent;
}
