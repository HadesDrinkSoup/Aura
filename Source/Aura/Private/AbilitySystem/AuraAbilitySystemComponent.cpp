// Study Game Ability System _Hades

/**
 * @file AuraAbilitySystemComponent.cpp
 * @brief ASC 实现：ActorInfo 初始化时挂接 GE 回调、技能授予、输入标签到技能事件的翻译。
 *
 * 要点：
 *  - 本类不设置复制模式，复制模式由持有者（AAuraPlayerState / AAuraEnemy）各自决定；
 *  - 输入是「标签驱动」而非「槽位驱动」：技能用 DynamicSpecSourceTags 携带输入标签，输入回调按标签匹配；
 *  - 所有 Server/Client RPC 的权威逻辑都留在服务器，客户端只发请求、只接收结果。
 */

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AuraGamepalyTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemGlobals.h"
#include "GameplayCueManager.h"
#include "AbilitySystem/Abilities/AuraGameplayAbility.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AbilitySystem/Data/AbilityInfo.h"
#include "Aura/AuraLog.h"
#include "Interface/CombatInterface.h"
#include "Interface/PlayerInterface.h"


/**
 * 调用基类完成 Owner/Avatar 绑定，然后把本 ASC 挂到「GE 施加到自身」的引擎委托上。
 * 必须放在 Super 之后：OnGameplayEffectAppliedDelegateToSelf 的回调里会用到已绑定的 AbilityActorInfo。
 * 该委托在服务器与客户端都会触发（服务器施加 GE、客户端收到 GE 复制各一次），
 * 因此 ClientEffectApplied 是 Client RPC，由服务器这边的触发负责把标签送到拥有者客户端。
 * 重复调用会累积多份绑定（AddUObject 不去重），见头文件说明。
 */
void UAuraAbilitySystemComponent::InitAbilityActorInfo(AActor* InOwnerActor, AActor* InAvatarActor)
{
	Super::InitAbilityActorInfo(InOwnerActor, InAvatarActor);
	OnGameplayEffectAppliedDelegateToSelf.AddUObject(this, &UAuraAbilitySystemComponent::ClientEffectApplied);
}

void UAuraAbilitySystemComponent::AddCharacterProactiveAbilities(const TArray<TSubclassOf<UAuraGameplayAbility>>& Abilities)
{
	for (const TSubclassOf AbilityClass : Abilities)
	{
		if (!AbilityClass) return;
		const AActor* OwnerAvatarActor = GetAvatarActor();
		if (!OwnerAvatarActor || !OwnerAvatarActor->Implements<UCombatInterface>()) continue;
		FGameplayAbilitySpec AbilitySpec(AbilityClass, 1);
		if (const UAuraGameplayAbility* AuraAbility = CastChecked<UAuraGameplayAbility>(AbilitySpec.Ability))
		{
			//添加输入标签
			AbilitySpec.GetDynamicSpecSourceTags().AddTag(AuraAbility->AbilityInputTag);
			//添加能力状态标签
			AbilitySpec.GetDynamicSpecSourceTags().AddTag(FAuraGameplayTags::Get().Abilities_Status_Equipped);
			GiveAbility(AbilitySpec);
		}
	}
	bStartupAbilitiesGiven = true;
	StartupAbilitiesGiven.Broadcast();
}

void UAuraAbilitySystemComponent::AddCharacterPassiveAbilities(const TArray<TSubclassOf<UAuraGameplayAbility>>& Abilities)
{
	for (const TSubclassOf AbilityClass: Abilities)
	{
		FGameplayAbilitySpec AbilitySpec(AbilityClass, 1);
		GiveAbilityAndActivateOnce(AbilitySpec);
	}
}

void UAuraAbilitySystemComponent::UpdateAbilityStatuses()
{
	if (!IsOwnerActorAuthoritative()) return;

	const UAbilityInfo* AbilityInfo = UAuraAbilitySystemLibrary::GetAbilityInfo(this);
	if (!AbilityInfo) return;

	for (const FAuraAbilityInfo& Info : AbilityInfo->AbilitiesInformation)
	{
		if (!Info.AbilityTag.IsValid() || !Info.Ability) continue;
		if (!MeetsUnlockRequirements(Info.AbilityUnlockRequirements)) continue;

		if (GetAbilitySpecByAbilityTag(Info.AbilityTag) == nullptr)
		{
			FGameplayAbilitySpec AbilitySpec = FGameplayAbilitySpec(Info.Ability, 1);
			AbilitySpec.GetDynamicSpecSourceTags().AddTag(FAuraGameplayTags::Get().Abilities_Status_Eligible);
			GiveAbility(AbilitySpec);
			MarkAbilitySpecDirty(AbilitySpec);
			ClientUpdateAbilityStatus(Info.AbilityTag, FAuraGameplayTags::Get().Abilities_Status_Eligible);
		}
	}
}

void UAuraAbilitySystemComponent::ClientUpdateAbilityStatus_Implementation(const FGameplayTag& AbilityTag, const FGameplayTag& StatusTag)
{
	AbilityStatusChanged.Broadcast(AbilityTag, StatusTag);
}

bool UAuraAbilitySystemComponent::MeetsUnlockRequirements(const FAbilityUnlockRequirements& Requirements)
{
	//前置：Avatar 必须有效，否则后续接口调用无从谈起
	const AActor* Avatar = GetAvatarActor();
	if (!Avatar) return false;

	//1. 角色等级门槛
	int32 Level = 0;
	if (Avatar->Implements<UCombatInterface>())
	{
		Level = ICombatInterface::Execute_GetCharacterLevel(Avatar);
	}
	if (Level < Requirements.PlayerLevel) return false;

	//2.前置技能（AND：全部已学会才解锁）
	//Locked/Eligible视为未学会
	//Equipped视为已学会
	const FAuraGameplayTags& Tags = FAuraGameplayTags::Get();
	for (const FGameplayTag& AbilityTag : Requirements.AbilityTags)
	{
		// 无效标签跳过
		if (!AbilityTag.IsValid()) continue;

		// 找不到 spec -> 前置技能尚未授予，直接判失败
		const FGameplayAbilitySpec* Spec = GetAbilitySpecByAbilityTag(AbilityTag);
		if (!Spec) return false;

		// 有 spec 时看状态标签：Locked / Eligible 都算「还没学会」
		const FGameplayTag Status = GetAbilityStatusTagByGameplaySpec(*Spec);
		if (Status.IsValid() && (Status.MatchesTagExact(Tags.Abilities_Status_Locked) || Status.MatchesTagExact(Tags.Abilities_Status_Eligible)))
		{
			return false;
		}
	}

	//3.必须拥有的标签（AND：全部拥有才解锁）
	//OwnedTags 来自 ASC 当前持有的 GameplayTag（通过 GE / GiveAbility 授予的状态标签），
	//常用于「先学了某被动才解锁本技能」这类状态门控。
	FGameplayTagContainer OwnedTags;
	GetOwnedGameplayTags(OwnedTags);
	for (const FGameplayTag& Tag : Requirements.OwnedTags)
	{
		// 无效标签跳过
		if (Tag.IsValid() && !OwnedTags.HasTagExact(Tag))
		{
			return false;
		}
	}

	//4.多选一的标签（OR：至少拥有一个才解锁）
	//AnyOfOwnedTags 为空表示「无此要求」，直接跳过整段。
	if (!Requirements.AnyOfOwnedTags.IsEmpty())
	{
		bool bHasAny = false;
		for (const FGameplayTag& Tag : Requirements.AnyOfOwnedTags)
		{
			if (Tag.IsValid() && OwnedTags.HasTagExact(Tag))
			{
				bHasAny = true;
				break; // 命中一个即可，提前结束
			}
		}
		// 一个都没命中 -> 判失败
		if (!bHasAny) return false;
	}

	//5.属性门槛（AND：全部满足才解锁）
	//每个 FAttributeRequirement携带Attribute+比较 +阈值，
	//由 CompareAttributeValue 统一做近似比较（相等用 epsilon）。
	for (const FAttributeRequirement& AttributeRequirement : Requirements.Attributes)
	{
		// 无效属性跳过：编辑器里未选属性时不视为失败
		if (!AttributeRequirement.Attribute.IsValid()) continue;

		const float Current = GetNumericAttribute(AttributeRequirement.Attribute);
		if (!AttributeRequirement.CompareAttributeValue(Current))
		{
			return false;
		}
	}

	// 所有门槛都通过
	return true;
}

// -----------------------------------------------------------------------------
// 能力输入处理
// 三个函数由 AAuraPlayerController 的输入回调转发而来，分别对应
// Enhanced Input 的 Started / Triggered / Completed。
// 这里按 GameplayTag 匹配能力（Tag 在 AddCharacterAbilities 中写入 DynamicAbilityTags），
// 再调用基类 AbilitySpecInputPressed / AbilitySpecInputReleased 把输入事件派发给能力实例。
// -----------------------------------------------------------------------------

/**
 * 按下：只标记并派发输入，不主动激活技能（激活发生在 Held 分支）。
 * 每个匹配的 Spec 都会收到事件，因此「一个输入标签被多个技能复用」时它们会同时收到按下。
 * 空标签直接返回：空标签会匹配到所有未配置标签的 Spec，必须提前挡掉。
 */
void UAuraAbilitySystemComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) return;

	// 遍历所有已授予且可激活的能力，找到 DynamicAbilityTags 精确匹配 InputTag 的 Spec
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			// 标记「按下」并派发给能力实例（基类已处理 InstancedPerExecution 的多实例遍历）
			AbilitySpecInputPressed(AbilitySpec);
			// 能力处于激活中时广播 InputPressed 复制事件，供 WaitInputPress 等 GameplayTask 监听
			if (AbilitySpec.IsActive())
			{
				InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, AbilitySpec.Handle, FPredictionKey());
			}
		}
	}
}

/**
 * 松开：清掉 Pressed 状态并把 InputReleased 派发给能力实例。
 * 这里不广播 InvokeReplicatedEvent（只有按下路径广播了 InputPressed），
 * 因此依赖「松开复制事件」的预测型 AbilityTask 拿不到 InputReleased 的复制通知；
 * 当前项目没有这类 Task，若有需要应在此补 InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputReleased, ...)。
 */
void UAuraAbilitySystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) return;

	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			// 松开 → 基类将 InputPressed 置 false，并派发 InputReleased 给能力实例
			// （蓄力类技能通常在松开的瞬间触发真正施放）
			AbilitySpecInputReleased(AbilitySpec);
		}
	}
}

/**
 * 按住：每帧由输入系统触发。
 * 第一次触发时技能通常还没激活，所以在此 TryActivateAbility；之后每帧只维持 Pressed 状态。
 * TryActivateAbility 自带 CanActivate 校验（冷却、消耗、Blocked 标签等），失败时静默返回，
 * 下一帧 Triggered 会再试，所以本函数不需要自己判断失败原因。
 */
void UAuraAbilitySystemComponent::AbilityInputTagHeld(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) return;

	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			// 持续按住 → 同样标记按下状态
			AbilitySpecInputPressed(AbilitySpec);
			// Triggered 每帧触发，首次触发时能力通常尚未激活，故在此激活
			if (!AbilitySpec.IsActive())
			{
				TryActivateAbility(AbilitySpec.Handle);
			}
		}
	}
}

void UAuraAbilitySystemComponent::ForEachAbilities(const FForEachAbilitiesDelegate& Delegate)
{
	FScopedAbilityListLock AbilityListLock(*this);
	for (const FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (!Delegate.ExecuteIfBound(AbilitySpec))
		{
			UE_LOG(AuraLog, Error, TEXT("未能执行委托 %hs"), __FUNCTION__);
		}
	}
}

FGameplayTag UAuraAbilitySystemComponent::GetAbilityTagByGameplaySpec(const FGameplayAbilitySpec& AbilitySpec)
{
	if (AbilitySpec.Ability)
	{
		for (FGameplayTag Tag : AbilitySpec.Ability.Get()->AbilityTags)
		{
			if (Tag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Abilities"))))
			{
				return Tag;
			}
		}
	}
	return FGameplayTag();
}

FGameplayTag UAuraAbilitySystemComponent::GetAbilityInputTagByGameplaySpec(const FGameplayAbilitySpec& AbilitySpec)
{
	if (AbilitySpec.Ability)
	{
		for (FGameplayTag Tag : AbilitySpec.GetDynamicSpecSourceTags())
		{
			if (Tag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("InputTag"))))
			{
				return Tag;
			}
		}
	}
	return FGameplayTag();
}

FGameplayTag UAuraAbilitySystemComponent::GetAbilityStatusTagByGameplaySpec(const FGameplayAbilitySpec& AbilitySpec)
{
	if (AbilitySpec.Ability)
	{
		for (FGameplayTag Tag : AbilitySpec.GetDynamicSpecSourceTags())
		{
			if (Tag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Abilities.Status"))))
			{
				return Tag;
			}
		}
	}
	return FGameplayTag();
}

FGameplayAbilitySpec* UAuraAbilitySystemComponent::GetAbilitySpecByAbilityTag(const FGameplayTag AbilityTag)
{
	FScopedAbilityListLock AbilityListLock(*this);
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (!AbilitySpec.Ability) continue;
		for (FGameplayTag Tag : AbilitySpec.Ability.Get()->AbilityTags)
		{
			if (Tag.MatchesTag(AbilityTag))
			{
				return &AbilitySpec;
			}
		}
	}
	return nullptr;
}

void UAuraAbilitySystemComponent::UpgradeAttribute(const FGameplayTag& AttributeTag)
{
	if (GetAvatarActor()->Implements<UPlayerInterface>())
	{
		if (IPlayerInterface::Execute_GetAvailableAttributePoints(GetAvatarActor()) > 0)
		{
			ServerUpgradeAttribute(AttributeTag);
		}
	}
}

void UAuraAbilitySystemComponent::ServerUpgradeAttribute_Implementation(const FGameplayTag& AttributeTag)
{
	bFillHealthAndMana = true;
	FGameplayEventData Payload;
	Payload.EventTag = AttributeTag;
	Payload.EventMagnitude = 1;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(GetAvatarActor(), AttributeTag, Payload);
	bFillHealthAndMana = false;
	// 属性门槛可能刚被跨过，升级事件返回后再刷一次技能状态。
	UpdateAbilityStatuses();
	if (GetAvatarActor()->Implements<UPlayerInterface>())
	{
		IPlayerInterface::Execute_AddAttributePoints(GetAvatarActor(), -1);
	}
}

void UAuraAbilitySystemComponent::ExecuteGameplayCueLocal_Implementation(const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters, AActor* CueTargetActor) const
{
	if (!GameplayCueTag.IsValid()) return;

	// 与基类 ExecuteGameplayCue 保持一致：ASC 被标记为「抑制所有 Cue」时（例如无缝旅行、过场）不播放。
	if (bSuppressGameplayCues) return;

	// 调用方指定了「数字挂在谁身上」：施法者看的是被打的敌人，受击者看的是自己。
	// 客户端解析不到这个 Actor（不可见/已销毁）时宁可不弹，也不能退回自己的 Avatar ——
	// 否则「打不到的敌人」会把数字飘在自己身上，看起来像自己受了伤。
	AActor* TargetActor = CueTargetActor;
	if (!IsValid(TargetActor)) return;

	// GetGameplayCueManager 内部有兜底创建，正常不会返回空；这里仍判空，避免早期调用直接崩。
	UGameplayCueManager* GameplayCueManager = UAbilitySystemGlobals::Get().GetGameplayCueManager();
	if (!GameplayCueManager) return;

	GameplayCueManager->HandleGameplayCue(TargetActor, GameplayCueTag, EGameplayCueEvent::Executed, GameplayCueParameters);
}

void UAuraAbilitySystemComponent::OnRep_ActivateAbilities()
{
	Super::OnRep_ActivateAbilities();

	// GiveAbility 只在服务器执行；客户端靠 ActivatableAbilities 复制。此处补齐「启动技能已就绪」信号，
	// 否则客户端 Overlay 绑到 StartupAbilitiesGiven 后永远等不到广播，技能图标不显示。
	if (!bStartupAbilitiesGiven)
	{
		bStartupAbilitiesGiven = true;
		StartupAbilitiesGiven.Broadcast();
	}
}

/**
 * Client RPC 的实现：在拥有者客户端上把 GE 的资产标签转交 UI 层。
 * 只取 AssetTags（GE 类上配置的"发生什么事"标签），不取 GrantedTags / OngoingTagRequirements，
 * 因为 UI 需要的是逐次事件，而状态类标签应该通过属性/标签委托去查询。
 * 广播前不做任何过滤，Message.* 的筛选发生在 UOverlayWidgetController 的订阅回调里。
 */
void UAuraAbilitySystemComponent::ClientEffectApplied_Implementation(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayEffectSpec& EffectSpec, FActiveGameplayEffectHandle ActiveEffectHandle) const
{
	FGameplayTagContainer TagContainer;
	EffectSpec.GetAllAssetTags(TagContainer);
	EffectAssetTags.Broadcast(TagContainer);
}

