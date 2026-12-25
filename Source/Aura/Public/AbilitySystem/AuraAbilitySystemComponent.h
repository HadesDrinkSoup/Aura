// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AuraAbilitySystemComponent.generated.h"

struct FAbilityUnlockRequirements;
class UAuraAbilitySystemComponent;
class UAuraGameplayAbility;
class AActor;

DECLARE_MULTICAST_DELEGATE_OneParam(FEffectAssetTagsDelegate, const FGameplayTagContainer&)
DECLARE_MULTICAST_DELEGATE(FStartupAbilitiesGivenDelegate)
DECLARE_DELEGATE_OneParam(FForEachAbilitiesDelegate, const FGameplayAbilitySpec&)
DECLARE_MULTICAST_DELEGATE_TwoParams(FAbilityStatusChangedDelegate, const FGameplayTag& /*AbilityTag*/, const FGameplayTag& /*StatusTag*/)

UCLASS()
class AURA_API UAuraAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()
public:
	virtual void InitAbilityActorInfo(AActor* InOwnerActor, AActor* InAvatarActor) override;
	
	void AddCharacterProactiveAbilities(const TArray<TSubclassOf<UAuraGameplayAbility>>& Abilities);
	
	void AddCharacterPassiveAbilities(const TArray<TSubclassOf<UAuraGameplayAbility>>& Abilities);
	
	void UpdateAbilityStatuses();

	/**
	 * 输入「按下」（Enhanced Input 的 Started）。
	 * 遍历所有已授予且当前可激活的技能 Spec，标签精确匹配 InputTag 的才处理：
	 * 标记 Pressed 并把输入派发给能力实例；若该技能已在激活中，额外广播一次 InputPressed 复制事件，
	 * 供 WaitInputPress 一类 AbilityTask 监听（未激活的技能不需要广播，因为它的激活流程还没开始）。
	 * @param InputTag 输入映射里配置的能力标签，必须在 AddCharacterAbilities 时写进过某个 Spec
	 */
	void AbilityInputTagPressed(const FGameplayTag& InputTag);

	/**
	 * 输入「松开」（Enhanced Input 的 Completed）。
	 * 只调用 AbilitySpecInputReleased：基类会清掉 Pressed 标记并把 InputReleased 派发给能力实例。
	 * 蓄力/持续引导类技能通常在这一刻才真正结算效果，因此匹配不到任何 Spec 时什么都不发生。
	 * @param InputTag 与按下时同一个输入标签
	 */
	void AbilityInputTagReleased(const FGameplayTag& InputTag);

	/**
	 * 输入「持续按住」（Enhanced Input 的 Triggered，每帧触发）。
	 * 维持 Pressed 状态，并在技能尚未激活时发起 TryActivateAbility——
	 * 这是本项目的激活入口（按下函数只派发输入、不激活，符合 GAS 的示例用法）。
	 * 已在激活中的技能会被反复调用 AbilitySpecInputPressed，因此技能内部必须能容忍重复的输入通知。
	 * @param InputTag 与按下时同一个输入标签
	 */
	void AbilityInputTagHeld(const FGameplayTag& InputTag);
	
	/**
	 * 服务器 → 拥有者客户端：在本机执行一次 GameplayCue（不走 GAS 的 Cue 复制规则）。
	 *
	 * 为什么需要它（目前唯一用途是伤害飘字）：
	 *  - 伤害只在服务器结算，服务器没有屏幕；而 ExecuteGameplayCue 的 Cue 复制会发给
	 *    「看得到该 Actor 的所有客户端」，于是敌人互殴、别的玩家挨打也会在所有人屏幕上弹字；
	 *  - 这个 RPC 只发给「本 ASC 的拥有者客户端」，调用方可以先筛出真正该看的玩家
	 *    （见 UExecutionCalculation_Damage::ExecuteDamageCue），所以每个客户端只会看到
	 *    自己造成的伤害、或自己受到的伤害；
	 *  - listen server 的 host 也是玩家：调用它的 Client RPC 时 Callspace 为 Local，会就地执行，
	 *    因此 host 同样能看到自己的伤害数字；专用服务器上没有本地玩家，只发网络包，不会执行。
	 *
	 * @param GameplayCueTag        要执行的 Cue 标签（如 GameplayCue.Damage）
	 * @param GameplayCueParameters 上下文（EffectContext / RawMagnitude / 双方标签等由调用方填好）
	 * @param CueTargetActor        Cue 的执行目标 Actor：飘字就挂在它身上。
	 *                              例：施法者看到的是「被打的敌人」，受击者看到的是「自己」。
	 *                              客户端解析不到该 Actor 时直接不执行，不会退回自己的 Avatar。
	 */
	UFUNCTION(Client, Unreliable)
	void ExecuteGameplayCueLocal(const FGameplayTag GameplayCueTag, const FGameplayCueParameters& GameplayCueParameters, AActor* CueTargetActor) const;

	void ForEachAbilities(const FForEachAbilitiesDelegate& Delegate);

	static FGameplayTag GetAbilityTagByGameplaySpec(const FGameplayAbilitySpec& AbilitySpec);
	static FGameplayTag GetAbilityInputTagByGameplaySpec(const FGameplayAbilitySpec& AbilitySpec);
	static FGameplayTag GetAbilityStatusTagByGameplaySpec(const FGameplayAbilitySpec& AbilitySpec);
	FGameplayAbilitySpec* GetAbilitySpecByAbilityTag(const FGameplayTag AbilityTag);
	
	void UpgradeAttribute(const FGameplayTag& AttributeTag);
	
	UFUNCTION(Server, Reliable)
	void ServerUpgradeAttribute(const FGameplayTag& AttributeTag);
	
	/**
	 * GE 资产标签广播口：每次「GE 施加到本 ASC 自身」且到达拥有者客户端时触发一次。
	 * 只包含 GE 类上配置的 AssetTags（不是 GrantedTags / 不是 Spec 的 GetAssetTags 之外的内容），
	 * 因此它表达的是「发生了什么（拾取/升级/受击提示）」而非「当前拥有什么状态」。
	 */
	FEffectAssetTagsDelegate EffectAssetTags;
	
	FStartupAbilitiesGivenDelegate StartupAbilitiesGiven;
	
	FAbilityStatusChangedDelegate AbilityStatusChanged;
	
	bool bStartupAbilitiesGiven = false;

	/**
	 * 加点事件进行中：ServerUpgradeAttribute 在发送属性事件前设为 true，返回后立即清掉。
	 * 派生属性 GE 会在这次调用里同步重算 MaxHealth / MaxMana，
	 * UAuraAttributeSet::PostAttributeChange 看到它为真时，把上限增量补进当前血/蓝。
	 */
	bool bFillHealthAndMana = false;

protected:
	/** 客户端收到技能 Spec 复制后通知 UI；服务器授予时本地已 Broadcast，客户端靠这条路径。 */
	virtual void OnRep_ActivateAbilities() override;

	/**
	 * 服务器 → 拥有者客户端：把刚施加的 GE 的 AssetTags 转发给本地 UI。
	 *
	 * 由 InitAbilityActorInfo 中绑定的 OnGameplayEffectAppliedDelegateToSelf 触发。
	 * 之所以要绕一趟 RPC：GE 的施加发生在服务器（GE Spec 只复制给相关客户端），
	 * 而提示型 UI 需要「本次施加带了哪些资产标签」这种逐次事件，属性复制本身给不出。
	 * 注意实现体（_Implementation）在客户端同样可能被本地委托路径调用一次，
	 * 因此同一标签在客户端存在被广播两次的可能，UI 侧需自行去重/幂等。
	 * @param AbilitySystemComponent 发起广播的 ASC（本对象，RPC 参数用于保持与引擎委托签名一致）
	 * @param EffectSpec             刚施加的 GE Spec，用 GetAllAssetTags 取出资产标签
	 * @param ActiveEffectHandle     该 GE 的活动实例句柄（当前实现未使用，留给需要追踪实例的 UI）
	 */
	UFUNCTION(Client, Reliable)
	void ClientEffectApplied(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayEffectSpec& EffectSpec, FActiveGameplayEffectHandle ActiveEffectHandle) const;
	
	UFUNCTION(Client, Reliable)
	void ClientUpdateAbilityStatus(const FGameplayTag& AbilityTag, const FGameplayTag& StatusTag);

	/** 当前 Avatar 是否满足这一条技能的解锁条件。等级、前置技能、拥有标签、属性都要过。 */
	bool MeetsUnlockRequirements(const FAbilityUnlockRequirements& Requirements);
};
