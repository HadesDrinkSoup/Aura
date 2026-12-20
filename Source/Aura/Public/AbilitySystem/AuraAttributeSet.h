// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "AuraAttributeSet.generated.h"

class ACharacter;

USTRUCT(BlueprintType)
struct FEffectProperties
{
	GENERATED_BODY()

	FEffectProperties() {};
	
	UPROPERTY()
	FGameplayEffectContextHandle EffectContextHandle;
	
	UPROPERTY()
	UAbilitySystemComponent* SourceASC = nullptr;
	
	UPROPERTY()
	AActor* SourceAvatarActor = nullptr;
	
	UPROPERTY()
	APlayerController* SourceController = nullptr;
	
	UPROPERTY()
	ACharacter* SourceCharacter = nullptr;
	
	UPROPERTY()
	UAbilitySystemComponent* TargetASC = nullptr;
	
	UPROPERTY()
	AActor* TargetAvatarActor = nullptr;
	
	UPROPERTY()
	APlayerController* TargetController = nullptr;
	
	UPROPERTY()
	ACharacter* TargetCharacter = nullptr;
};

template<class T>
using TStaticFuncPtr = TBaseStaticDelegateInstance<T, FDefaultDelegateUserPolicy>::FFuncPtr;

UCLASS()
class AURA_API UAuraAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	
	UAuraAttributeSet();

	/** 注册需要网络复制的属性列表 */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 属性被修改「之前」的钳制点：GAS 在把新值提交给聚合器之前调用 */
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

	/** 属性改变后回调：MaxHealth / MaxMana 变化时钳制、升级回满，或把加点带来的上限增量补进当前血/蓝 */
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

	/** GE 执行完毕后的收尾：在服务器调用（客户端的属性变化来自复制，不会走这里）*/
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** 属性标签 → 属性访问器（GetXxxAttribute）的映射，构造函数中一次性填好*/
	TMap<FGameplayTag, TStaticFuncPtr<FGameplayAttribute()>> TagsToAttributesMap;

	// ============================================================================
	//  Pool Attributes（池属性）
	// ============================================================================

	/**
	 * 池属性 · 当前生命值。
	 * 两条写入路径：① 伤害 GE 先写 Meta 属性 IncomingDamage，再由 PostGameplayEffectExecute 扣到这里；
	 * ② 周期型 GE / 环境伤害的 Modifier 直接改写它（不经过 Meta），此路径的死亡由 Health 分支兜底判定。
	 * 随后复制给客户端；
	 * 取值被钳制在 [0, MaxHealth]：PreAttributeChange 与 PostGameplayEffectExecute 各管一层，
	 * 上限变小时由 PostAttributeChange 兜底。UI 血条读的就是它。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Health, BlueprintReadOnly, Category = "Aura|Attributes|Pool", meta = (DisplayName = "生命值"))
	FGameplayAttributeData Health;
	/** 生成 Get/Set/Init 与 FGameplayAttribute 访问器；SetHealth 走聚合器，会先命中 PreAttributeChange 的 [0, MaxHealth] 钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Health)

	/**
	 * 池属性 · 当前法力值。
	 * 由技能消耗/回复 GE 改写，复制规则与 Health 相同（COND_None + REPNOTIFY_OnChanged）。
	 * 钳制范围 [0, MaxMana]，钳制点与 Health 完全对称（Pre/PostAttributeChange + PostGameplayEffectExecute）。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Mana, BlueprintReadOnly, Category = "Aura|Attributes|Pool", meta = (DisplayName = "法力值"))
	FGameplayAttributeData Mana;
	/** 生成访问器；SetMana 走聚合器，会先命中 PreAttributeChange 的 [0, MaxMana] 钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Mana)

	// ============================================================================
	//  Primary Attributes（重要属性）
	// ============================================================================

	/**
	 * 主属性 · 力量：影响物理攻击、最大生命、护甲（见 AuraGamepalyTags.h 中该标签的说明）。
	 * 由 Primary GE 以 Add 方式写入，本类不对它做钳制（理论上可被减益压到负值，
	 * MMC 读取时由 UAuraMMCBase::GetCapturedMagnitude 统一按 0 兜底）。
	 * 复制方式同其它属性：COND_None + REPNOTIFY_OnChanged。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Strength, BlueprintReadOnly, Category = "Aura|Attributes|Primary", meta = (DisplayName = "力量"))
	FGameplayAttributeData Strength;
	/** 生成访问器；SetStrength 走聚合器，会触发依赖它的派生属性 MMC 重算 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Strength)

	/**
	 * 主属性 · 智力：影响魔法攻击、最大法力、魔法抗性、暴击率、冷却缩减、法力恢复。
	 * 由 Primary GE 加法写入，本类不钳制（MMC 侧按非负读取）。复制：COND_None + REPNOTIFY_OnChanged。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Intelligence, BlueprintReadOnly, Category = "Aura|Attributes|Primary", meta = (DisplayName = "智力"))
	FGameplayAttributeData Intelligence;
	/** 生成访问器；SetIntelligence 走聚合器，会触发依赖它的派生属性 MMC 重算 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Intelligence)

	/**
	 * 主属性 · 敏捷：影响物理攻击、暴击率、命中、闪避、攻击速度、移动速度。
	 * 由 Primary GE 加法写入，本类不钳制（MMC 侧按非负读取）。复制：COND_None + REPNOTIFY_OnChanged。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Agility, BlueprintReadOnly, Category = "Aura|Attributes|Primary", meta = (DisplayName = "敏捷"))
	FGameplayAttributeData Agility;
	/** 生成访问器；SetAgility 走聚合器，会触发依赖它的派生属性 MMC 重算 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Agility)

	/**
	 * 主属性 · 活力：影响最大生命、最大法力、护甲、魔法抗性、生命恢复。
	 * 由 Primary GE 加法写入，本类不钳制（MMC 侧按非负读取）。复制：COND_None + REPNOTIFY_OnChanged。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Vigor, BlueprintReadOnly, Category = "Aura|Attributes|Primary", meta = (DisplayName = "活力"))
	FGameplayAttributeData Vigor;
	/** 生成访问器；SetVigor 走聚合器，会触发依赖它的派生属性 MMC 重算 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Vigor)

	// ============================================================================
	//  Derived Attributes（派生属性）
	// ============================================================================

	/**
	 * 派生属性 · 最大生命值。由职业 MMC 计算后经 Infinite 派生 GE 写入，主属性变化时自动重算。
	 * 以元素法师 UMMC_Elementalist_MaxHealth 为例：65 + 活力 × 7 + 力量 × 2 + 等级 × 7，下限 1；
	 * 其它职业用各自的 MMC（同目录 Warrior/Ranger/Tank），系数不同。
	 * 本类不钳制它，但它在 PostAttributeChange / PostGameplayEffectExecute 里是 Health 的钳制上限。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_MaxHealth, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "最大生命值"))
	FGameplayAttributeData MaxHealth;
	/** 生成访问器；由派生 GE 的 MMC 结果写入，不要用它手动改上限（会被聚合器覆盖） */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, MaxHealth)

	/**
	 * 派生属性 · 最大法力值。元素法师 MMC：120 + 智力 × 15 + 活力 × 2 + 等级 × 9，下限 0；
	 * 与 MaxHealth 一样经 Infinite 派生 GE 写入，并作为 Mana 的钳制上限。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_MaxMana, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "最大法力值"))
	FGameplayAttributeData MaxMana;
	/** 生成访问器；由派生 GE 的 MMC 结果写入 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, MaxMana)

	/**
	 * 派生属性 · 物理攻击力。元素法师 MMC：3 + 力量 × 1 + 敏捷 × 0.3 + 等级 × 0.6，下限 0。
	 * 供物理伤害类 GE/技能读取，本类不钳制（下限由 MMC 保证）。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_PhysicalAttack, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "物理攻击"))
	FGameplayAttributeData PhysicalAttack;
	/** 生成访问器；值与 MMC 结果一致，不参与池属性钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, PhysicalAttack)

	/**
	 * 派生属性 · 魔法攻击力。元素法师 MMC：12 + 智力 × 3.4 + 等级 × 1.5，下限 0。
	 * 供法术伤害类 GE/技能读取，本类不钳制。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_MagicalAttack, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "魔法攻击"))
	FGameplayAttributeData MagicalAttack;
	/** 生成访问器；值与 MMC 结果一致，不参与池属性钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, MagicalAttack)

	/**
	 * 派生属性 · 护甲（减免物理伤害）。元素法师 MMC：0 + 活力 × 0.8 + 力量 × 0.2 + 等级 × 0.15，下限 0。
	 * 注意这是"护甲值"而非百分比减伤，减伤公式在伤害计算侧，本类不钳制。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Armor, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "护甲"))
	FGameplayAttributeData Armor;
	/** 生成访问器；值与 MMC 结果一致，不参与池属性钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Armor)

	/**
	 * 派生属性 · 魔法抗性（减免魔法伤害）。
	 * 元素法师 MMC：3 + 活力 × 0.45 + 智力 × 0.35 + 等级 × 0.4，下限 0。本类不钳制。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_MagicResistance, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "魔法抗性"))
	FGameplayAttributeData MagicResistance;
	/** 生成访问器；值与 MMC 结果一致，不参与池属性钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, MagicResistance)

	/**
	 * 派生属性 · 暴击几率（百分比，100 = 必暴）。
	 * 元素法师 MMC：4 + 智力 × 0.05 + 敏捷 × 0.04，钳制在 [0, 75]（上限由 MMC 保证，本类不重复钳制）。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_CriticalChance, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "暴击率"))
	FGameplayAttributeData CriticalChance;
	/** 生成访问器；值域由 MMC 钳制，UI 直接按百分比显示 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, CriticalChance)

	/**
	 * 派生属性 · 命中几率（百分比）。
	 * 元素法师 MMC：80 + 敏捷 × 0.06 + 智力 × 0.05 + 等级 × 0.1，钳制在 [0, 100]。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_HitChance, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "命中率"))
	FGameplayAttributeData HitChance;
	/** 生成访问器；百分比属性，值域由 MMC 钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, HitChance)

	/**
	 * 派生属性 · 闪避几率（百分比）。
	 * 元素法师 MMC：2 + 敏捷 × 0.08，钳制在 [0, 60]（刻意不让闪避堆到无敌）。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_DodgeChance, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "闪避率"))
	FGameplayAttributeData DodgeChance;
	/** 生成访问器；百分比属性，值域由 MMC 钳制 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, DodgeChance)

	/**
	 * 派生属性 · 攻击速度（以 100 为基准的倍率刻度，不是秒数）。
	 * 元素法师 MMC：95 + 敏捷 × 0.15 + 等级 × 0.1，钳制在 [50, 250]（下限防止慢到无法出手）。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_AttackSpeed, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "攻击速度"))
	FGameplayAttributeData AttackSpeed;
	/** 生成访问器；值域由 MMC 钳制在 [50, 250] */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, AttackSpeed)

	/**
	 * 派生属性 · 冷却缩减（百分比）。
	 * 元素法师 MMC：3 + 智力 × 0.25 + 等级 × 0.1，钳制在 [0, 40]（上限 40% 防止冷却归零）。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_CooldownReduction, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "冷却缩减"))
	FGameplayAttributeData 	CooldownReduction;
	/** 生成访问器；值域由 MMC 钳制在 [0, 40] */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, CooldownReduction)

	/**
	 * 派生属性 · 生命恢复（每秒回复量）。
	 * 元素法师 MMC：0.5 + 活力 × 0.08 + 等级 × 0.03，下限 0。
	 * 这里只是"恢复速率"数值，实际的周期回复由对应的 Infinite GE（Period）施加。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_HealthRegen, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "生命回复"))
	FGameplayAttributeData 	HealthRegen;
	/** 生成访问器；值与 MMC 结果一致，下限由 MMC 保证 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, HealthRegen)

	/**
	 * 派生属性 · 法力恢复（每秒回复量）。
	 * 元素法师 MMC：3 + 智力 × 0.3 + 等级 × 0.1，下限 0；实际回复同样由周期型 Infinite GE 施加。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_ManaRegen, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "法力回复"))
	FGameplayAttributeData 	ManaRegen;
	/** 生成访问器；值与 MMC 结果一致，下限由 MMC 保证 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, ManaRegen)

	/**
	 * 派生属性 · 移动速度（UE 单位/秒，供 CharacterMovement 读取）。
	 * 元素法师 MMC：380 + 敏捷 × 0.25，下限 0；本类不钳制上限。
	 */
	UPROPERTY(ReplicatedUsing = OnRep_MoveSpeed, BlueprintReadOnly, Category = "Aura|Attributes|Derived", meta = (DisplayName = "移动速度"))
	FGameplayAttributeData MoveSpeed;
	/** 生成访问器；值与 MMC 结果一致 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, MoveSpeed)
	
	UPROPERTY(ReplicatedUsing = OnRep_Wood, BlueprintReadOnly, Category = "Aura|Attributes|Affinity", meta = (DisplayName = "木元素亲和"))
	FGameplayAttributeData Wood;
	/** 生成访问器；值与 MMC 结果一致 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Wood)
	
	UPROPERTY(ReplicatedUsing = OnRep_Earth, BlueprintReadOnly, Category = "Aura|Attributes|Affinity", meta = (DisplayName = "土元素亲和"))
	FGameplayAttributeData Earth;
	/** 生成访问器；值与 MMC 结果一致 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Earth)
	
	UPROPERTY(ReplicatedUsing = OnRep_Lightning, BlueprintReadOnly, Category = "Aura|Attributes|Affinity", meta = (DisplayName = "雷元素亲和"))
	FGameplayAttributeData Lightning;
	/** 生成访问器；值与 MMC 结果一致 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Lightning)
	
	UPROPERTY(ReplicatedUsing = OnRep_Water, BlueprintReadOnly, Category = "Aura|Attributes|Affinity", meta = (DisplayName = "水元素亲和"))
	FGameplayAttributeData Water;
	/** 生成访问器；值与 MMC 结果一致 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Water)
	
	UPROPERTY(ReplicatedUsing = OnRep_Fire, BlueprintReadOnly, Category = "Aura|Attributes|Affinity", meta = (DisplayName = "火元素亲和"))
	FGameplayAttributeData Fire;
	/** 生成访问器；值与 MMC 结果一致 */
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, Fire)
	
	// ============================================================================
	//  Meta Attributes（元属性） 将结果传递给目标，不需要网络复制
	// ============================================================================
	UPROPERTY(BlueprintReadOnly, Category = "Aura|Attributes|Meta", meta = (DisplayName = "受到伤害（元属性）"))
	FGameplayAttributeData IncomingDamage;
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, IncomingDamage)
	
	UPROPERTY(BlueprintReadOnly, Category = "Aura|Attributes|Meta", meta = (DisplayName = "经验（元属性）"))
	FGameplayAttributeData IncomingXPReward;
	ATTRIBUTE_ACCESSORS_BASIC(UAuraAttributeSet, IncomingXPReward)

	// ============================================================================
	//  OnRep 网络复制回调
	// ============================================================================

	/** Health 属性网络复制回调，属性值变化时自动调用 */
	/**
	 * Health 复制回调（仅在"值真的变了"且客户端收到时触发，服务器不触发）。
	 * 实现只有 GAMEPLAYATTRIBUTE_REPNOTIFY：把复制来的新值写进聚合器并按 OldValue 广播
	 * FOnAttributeChangeData，UI 血条的数值刷新依赖于它。没有额外的业务逻辑（不在这里做死亡判定）。
	 */
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth) const;

	/** Mana 属性网络复制回调，属性值变化时自动调用 */
	/**
	 * Mana 复制回调：同 OnRep_Health，仅把新值写入聚合器并广播变更委托（UI 蓝条据此刷新）。
	 * 本函数不做任何钳制——钳制发生在服务器写属性时，客户端只接收结果。
	 */
	UFUNCTION()
	void OnRep_Mana(const FGameplayAttributeData& OldMana) const;

	/**
	 * Strength 复制回调：客户端收到主属性变化时同步到聚合器并广播。
	 * 客户端的派生属性由服务器算好后单独复制下来，这里不需要（也不会）重算 MMC。
	 */
	UFUNCTION()
	void OnRep_Strength(const FGameplayAttributeData& OldStrength) const;

	/** Intelligence 复制回调：写入聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_Intelligence(const FGameplayAttributeData& OldIntelligence) const;

	/** Agility 复制回调：写入聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_Agility(const FGameplayAttributeData& OldAgility) const;

	/** Vigor 复制回调：写入聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_Vigor(const FGameplayAttributeData& OldVigor) const;

	/** MaxHealth 属性网络复制回调，属性值变化时自动调用 */
	/**
	 * MaxHealth 复制回调：写聚合器 + 广播变更委托（UI 的"当前/上限"显示依赖它）。
	 * 注意它不会在客户端重新钳制 Health：服务器已经在 PostAttributeChange / PostGameplayEffectExecute
	 * 里把 Health 压到新上限，随后 Health 自身的复制会把结果带到客户端。
	 */
	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth) const;

	/** MaxMana 属性网络复制回调，属性值变化时自动调用 */
	/**
	 * MaxMana 复制回调：写聚合器 + 广播变更委托。
	 * 与 MaxHealth 一样，不在客户端重做 Mana 的钳制，依赖服务器先钳制再复制。
	 */
	UFUNCTION()
	void OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana) const;

	/** PhysicalAttack 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_PhysicalAttack(const FGameplayAttributeData& OldPhysicalAttack) const;

	/** MagicalAttack 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_MagicalAttack(const FGameplayAttributeData& OldMagicalAttack) const;

	/** Armor 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_Armor(const FGameplayAttributeData& OldArmor) const;

	/** MagicResistance 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_MagicResistance(const FGameplayAttributeData& OldMagicResistance) const;

	/** CriticalChance 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_CriticalChance(const FGameplayAttributeData& OldCriticalChance) const;

	/** HitChance 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_HitChance(const FGameplayAttributeData& OldHitChance) const;

	/** DodgeChance 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_DodgeChance(const FGameplayAttributeData& OldDodgeChance) const;

	/** AttackSpeed 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_AttackSpeed(const FGameplayAttributeData& OldAttackSpeed) const;

	/** CooldownReduction 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_CooldownReduction(const FGameplayAttributeData& OldCooldownReduction) const;

	/** HealthRegen 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_HealthRegen(const FGameplayAttributeData& OldHealthRegen) const;

	/** ManaRegen 复制回调：写聚合器 + 广播变更委托，无额外逻辑 */
	UFUNCTION()
	void OnRep_ManaRegen(const FGameplayAttributeData& OldManaRegen) const;

	/** MoveSpeed 复制回调：写聚合器 + 广播变更委托；当前没有把新速度应用回 CharacterMovement 的逻辑 */
	UFUNCTION()
	void OnRep_MoveSpeed(const FGameplayAttributeData& OldMoveSpeed) const;

	UFUNCTION()
	void OnRep_Wood(const FGameplayAttributeData& OldWood) const;
	
	UFUNCTION()
	void OnRep_Earth(const FGameplayAttributeData& OldEarth) const;
	
	UFUNCTION()
	void OnRep_Lightning(const FGameplayAttributeData& OldLightning) const;
	
	UFUNCTION()
	void OnRep_Water(const FGameplayAttributeData& OldWater) const;
	
	UFUNCTION()
	void OnRep_Fire(const FGameplayAttributeData& OldFire) const;
	
private:
	/**
	 * 按标签激活目标身上的能力（Effects.Death / Effects.HitReact）。
	 *
	 * 死亡激活带"已死过"的去重守卫（GE_Death 是 Infinite 并授予 Effects.Death 标签，标签在即代表
	 * 死亡流程已跑过）：周期型 GE 在目标死后仍会每个 Period 调一次 PostGameplayEffectExecute，
	 * 没有守卫会反复执行 MulticastHandleDeath → Dissolve()，反复重建材质实例并重开 Timeline。
	 * 受击反应不去重，连击时需要每次重新触发。
	 *
	 * @param EffectProperties 本次 GE 的双方信息快照，TargetASC 为空时直接返回
	 * @param EffectTag        要激活的能力标签
	 */
	static void ActivateAbilityTag(const FEffectProperties& EffectProperties, const FGameplayTag& EffectTag);

	/**
	 * 从 GE 的 ModCallbackData 解析出「施法者 / 受击者」双方快照，填入传入的结构体。
	 *
	 * 为什么需要它：FGameplayEffectModCallbackData 只给 EffectSpec（含 EffectContext）与目标 ASC，
	 * 而"谁造成的这次效果"必须走 EffectContext 的原始 Source ASC，
	 * 再顺着 ASC 的 AbilityActorInfo 取 AvatarActor / PlayerController，逐级都有空的可能。
	 *
	 * 取值路径：
	 *  - Source：EffectContext.GetOriginalInstigatorAbilitySystemComponent() → AbilityActorInfo
	 *    → AvatarActor / PlayerController → Cast<ACharacter>；
	 *  - Target：Data.Target.AbilityActorInfo → AvatarActor → Cast<ACharacter> +
	 *    UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(AvatarActor) 反查 ASC。
	 * 任何一级无效时对应字段保持 nullptr，不做兜底猜测；结构体成员先由默认构造置空。
	 * 静态函数：不需要访问本 AttributeSet 的实例状态，纯粹是纯函数式的解析。
	 * @param Data             GE 执行回调数据（只读）
	 * @param EffectProperties 输出参数，调用方负责先默认构造
	 */
	static void SetEffectProperties(const FGameplayEffectModCallbackData& Data, FEffectProperties& EffectProperties);

	static void SendXPEvent(const FEffectProperties& EffectProperties);

	/** 升级回满标记：等 MaxHealth / MaxMana 随等级重算后，在 PostAttributeChange 里填满并清旗 */
	bool bFillHealth = false;
	bool bFillMana = false;
};
