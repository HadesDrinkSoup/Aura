// Study Game Ability System _Hades

#include "AbilitySystem/AuraAttributeSet.h"

#include "AuraGamepalyTags.h"
#include "GameplayEffectExtension.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "Aura/AuraLog.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Interface/CombatInterface.h"
#include "Interface/EnemyInterface.h"
#include "Interface/PlayerInterface.h"
#include "Net/UnrealNetwork.h"

UAuraAttributeSet::UAuraAttributeSet()
{
	const FAuraGameplayTags GameplayTags = FAuraGameplayTags::Get();

	/** 池属性：UI 直接显示的两个数值，对应 Attributes_Pool_* 标签 */
	TagsToAttributesMap.Add(GameplayTags.Attributes_Pool_Health, GetHealthAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Pool_Mana, GetManaAttribute);

	/** 重要属性：主属性由 Primary GE 加法写入，是派生属性的输入 */
	TagsToAttributesMap.Add(GameplayTags.Attributes_Primary_Strength, GetStrengthAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Primary_Intelligence, GetIntelligenceAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Primary_Agility, GetAgilityAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Primary_Vigor, GetVigorAttribute);
	
	/** 派生属性：数值来自各职业 MMC（Infinite 派生 GE 写入），主属性变化时自动重算 */
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_MaxHealth, GetMaxHealthAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_MaxMana, GetMaxManaAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_PhysicalAttack, GetPhysicalAttackAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_MagicalAttack, GetMagicalAttackAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_Armor, GetArmorAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_MagicResistance, GetMagicResistanceAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_CriticalChance, GetCriticalChanceAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_HitChance, GetHitChanceAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_DodgeChance, GetDodgeChanceAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_AttackSpeed, GetAttackSpeedAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_CooldownReduction, GetCooldownReductionAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_MoveSpeed, GetMoveSpeedAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_HealthRegen, GetHealthRegenAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Derived_ManaRegen, GetManaRegenAttribute);
	
	/** 灵属 */
	TagsToAttributesMap.Add(GameplayTags.Attributes_Affinity_Wood, GetWoodAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Affinity_Earth, GetEarthAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Affinity_Lightning, GetLightningAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Affinity_Water, GetWaterAttribute);
	TagsToAttributesMap.Add(GameplayTags.Attributes_Affinity_Fire, GetFireAttribute);
}

void UAuraAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Health, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Mana, COND_None, REPNOTIFY_OnChanged);

	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Strength, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Intelligence, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Agility, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Vigor, COND_None, REPNOTIFY_OnChanged);

	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, MaxHealth, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, MaxMana, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, PhysicalAttack, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, MagicalAttack, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Armor, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, MagicResistance, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, CriticalChance, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, HitChance, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, DodgeChance, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, AttackSpeed, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, CooldownReduction, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, HealthRegen, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, ManaRegen, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, MoveSpeed, COND_None, REPNOTIFY_OnChanged);
	
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Wood, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Earth, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Lightning, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Water, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Fire, COND_None, REPNOTIFY_OnChanged);
}

/**
 * 属性写入前的钳制：把池属性限制在 [0, 当前上限]。
 *
 * 调用时机：GAS 在属性即将被修改时调用（GE 施加、SetNumericAttributeBase/SetHealth 等写入路径都会走到），
 * 传入的 NewValue 是"即将生效的值"，改它就能改写本次结果。
 *
 * 关键限制（为什么还需要另外两处钳制）：
 *  - 在这里改 NewValue 只影响"这一次修改的最终值"，不会写回 BaseValue；
 *    需要钳制 BaseValue 时要用 PreAttributeBaseChange（本类未重写）；
 *  - 修改 MaxHealth/MaxMana 时，此处 GetMaxHealth() 读到的仍是旧上限，
 *    所以"上限变小、当前血超过上限"必须在 PostAttributeChange 里补一次；
 *  - 只有 Health/Mana 被钳制，主属性/派生属性不在这里限制（百分比类属性的上限在各自 MMC 里钳制）。
 *
 * 上下界都用 GetMaxHealth()/GetMaxMana()：属性未初始化时为 0，此时任何写入都会被压成 0。
 */
void UAuraAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	
	if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxMana());
	}
}

/** 属性改变后的回调：上限变化时把池属性重新钳制回新上限 */
void UAuraAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, const float OldValue, const float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	UAbilitySystemComponent* OwningASC = GetOwningAbilitySystemComponent();
	if (!OwningASC || !OwningASC->IsOwnerActorAuthoritative())
	{
		return;
	}

	const UAuraAbilitySystemComponent* AuraASC = Cast<UAuraAbilitySystemComponent>(OwningASC);
	const bool bAttributePointPoolFill = AuraASC && AuraASC->bFillHealthAndMana;
	const float MaxIncrease = NewValue - OldValue;

	if (Attribute == GetMaxHealthAttribute())
	{
		if (bFillHealth)
		{
			SetHealth(GetMaxHealth());
			bFillHealth = false;
		}
		else if (bAttributePointPoolFill && MaxIncrease > 0.f && GetHealth() > 0.f)
		{
			SetHealth(GetHealth() + MaxIncrease);
		}
		else if (GetHealth() > NewValue)
		{
			SetHealth(NewValue);
		}
	}
	if (Attribute == GetMaxManaAttribute())
	{
		if (bFillMana)
		{
			SetMana(GetMaxMana());
			bFillMana = false;
		}
		else if (bAttributePointPoolFill && MaxIncrease > 0.f)
		{
			SetMana(GetMana() + MaxIncrease);
		}
		else if (GetMana() > NewValue)
		{
			SetMana(NewValue);
		}
	}
}

/**
 * GE 执行完毕后的收尾（在服务器执行；Instant GE 与周期性 GE 的每个 Period 都会调用）
 *
 * 两条伤害路径在这里汇合，死亡判定都必须落到 Effects.Death 标签上：
 *  - IncomingDamage（Meta 中转，玩家攻击）：负责扣血、飘字、受击反应与致命判定；
 *  - 直接写 Health（周期 GE / 环境伤害，如灼烧）：没有 Meta 中转，只能由 Health 分支兜底判死。
 */
void UAuraAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// 先把施法者/受击者信息解析出来，后续死亡判定、受击表现、UI 通知都要用它
	FEffectProperties EffectProperties;
	SetEffectProperties(Data, EffectProperties);

	// 在 GE 执行完毕后对属性进行钳制
	// 这是正确钳制位置 —— 此时所有属性修改都已生效，
	// GetMaxHealth() / GetMaxMana() 返回的都是最终值
	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
		if (GetHealth() <= 0.f)
		{
			// 周期/环境 GE 直接写 Health 时也要结算此前记录的玩家贡献。
			SendXPEvent(EffectProperties);
			// 激活统一走 ActivateAbilityTag：死亡带"已死过"的去重守卫，受击反应每次都触发
			ActivateAbilityTag(EffectProperties, FAuraGameplayTags::Get().Effects_Death);
		}
	}
	if (Data.EvaluatedData.Attribute == GetManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.f, GetMaxMana()));
	}
	// 当 MaxHealth 降低时，重新钳制 Health 防止 CurrentHealth > MaxHealth
	if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
	if (Data.EvaluatedData.Attribute == GetMaxManaAttribute())
	{
		SetMana(FMath::Clamp(GetMana(), 0.f, GetMaxMana()));
	}
	
	// 当造成伤害时，读出 Meta 值造成伤害并钳制
	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float LocalIncomingDamage = GetIncomingDamage();
		SetIncomingDamage(0.f);
		// 闪避与正常伤害共用同一条飘字路径：区别只在「伤害值取 0」和「不扣血」

		// 闪避到此为止：本次没有扣血，也不触发受击/死亡表现
		if (UAuraAbilitySystemLibrary::IsDodge(EffectProperties.EffectContextHandle)) return;
		
		// 只处理正伤害
		if (LocalIncomingDamage <= 0.f) return;
		
		// 已死则忽略后续伤害，防止重复触发死亡
		if (GetHealth() <= 0.f)
		{
			UE_LOG(AuraLog, Warning, TEXT("%s 已死亡"), *GetNameSafe(EffectProperties.TargetAvatarActor));
			return;
		}
		
		// 只累计实际扣掉的生命值，不把过量伤害算作额外贡献。
		const float AppliedDamage = FMath::Min(LocalIncomingDamage, GetHealth());
		if (EffectProperties.TargetAvatarActor && EffectProperties.TargetAvatarActor->Implements<UEnemyInterface>())
		{
			if (const APawn* SourcePawn = Cast<APawn>(EffectProperties.SourceAvatarActor))
			{
				IEnemyInterface::Execute_RecordDamageContribution(EffectProperties.TargetAvatarActor, SourcePawn->GetPlayerState(), AppliedDamage);
			}
		}

		const float NewHealth = GetHealth() - LocalIncomingDamage;
		
		SetHealth(FMath::Clamp(NewHealth, 0.f, GetMaxHealth()));
		
		UE_LOG(AuraLog, Log, TEXT("%s 受到伤害 %f， 当前生命值%f"), *GetNameSafe(EffectProperties.TargetAvatarActor), AppliedDamage, GetHealth());
		//是否致命
		const bool bFatal = NewHealth <= 0.f;
		FGameplayTag EffectTag =  FAuraGameplayTags::Get().Effects_HitReact;
		if (bFatal)
		{
			EffectTag = FAuraGameplayTags::Get().Effects_Death;
			SendXPEvent(EffectProperties);
		}
		// 激活统一走 ActivateAbilityTag：死亡带"已死过"的去重守卫，受击反应每次都触发
		ActivateAbilityTag(EffectProperties, EffectTag);
	}
	
	if (Data.EvaluatedData.Attribute == GetIncomingXPRewardAttribute())
	{
		const float LocalIncomingXPReward = GetIncomingXPReward();
		SetIncomingXPReward(0.f);
		if (EffectProperties.SourceAvatarActor && EffectProperties.SourceAvatarActor->Implements<UPlayerInterface>() && EffectProperties.SourceAvatarActor->Implements<UCombatInterface>())
		{
			const int32 CurrentLevel = ICombatInterface::Execute_GetCharacterLevel(EffectProperties.SourceAvatarActor);
			const int32 CurrentXP = IPlayerInterface::Execute_GetXP(EffectProperties.SourceAvatarActor);
			
			const int32 NewLevel = IPlayerInterface::Execute_FindPlayerLevelByXP(EffectProperties.SourceAvatarActor, CurrentXP + LocalIncomingXPReward);
			if (const int32 NumLevelUps = NewLevel - CurrentLevel; NumLevelUps > 0)
			{
				IPlayerInterface::Execute_AddPlayerLevel(EffectProperties.SourceAvatarActor, NumLevelUps);
				// 表行名是「到达的等级」。升 1→2 时 CurrentLevel 仍是 1，查 1 级会直接得到 0 点。
				// 一次经验跨多级时，把每一级的奖励加总。
				int32 AttributePointsReward = 0;
				int32 AbilityPointsReward = 0;
				for (int32 Level = CurrentLevel + 1; Level <= NewLevel; ++Level)
				{
					AttributePointsReward += IPlayerInterface::Execute_GetAttributePointsReward(EffectProperties.SourceAvatarActor, Level);
					AbilityPointsReward += IPlayerInterface::Execute_GetAbilityPointsReward(EffectProperties.SourceAvatarActor, Level);
				}
				IPlayerInterface::Execute_AddAttributePoints(EffectProperties.SourceAvatarActor, AttributePointsReward);
				IPlayerInterface::Execute_AddAbilityPoints(EffectProperties.SourceAvatarActor, AbilityPointsReward);
				IPlayerInterface::Execute_LevelUpEffect(EffectProperties.SourceAvatarActor);
				if (UAuraAbilitySystemComponent* AuraASC = Cast<UAuraAbilitySystemComponent>(GetOwningAbilitySystemComponent()))
				{
					AuraASC->UpdateAbilityStatuses();
				}
				bFillHealth = true;
				bFillMana = true;
			}
			
			IPlayerInterface::Execute_AddXP(EffectProperties.SourceAvatarActor, LocalIncomingXPReward);
		}
	}
}

// ----------------------------------------------------------------------------
// 能力激活（死亡 / 受击反应）
// ----------------------------------------------------------------------------

/**
 * 按标签激活目标身上的能力，并对"死亡"做去重。
 *
 * 为什么要去重：GE_Death 是 Infinite 型并授予 Effects.Death 标签，能力激活一次后标签会一直留在
 * ASC 上，因此它天然就是"已经死过一次"的标记。周期型 GE（GE_FireArea）在敌人死后若仍覆盖着目标，
 * 每个 Period 都会再进一次 PostGameplayEffectExecute，没有这道守卫就会反复激活 GA_Death，
 * 进而反复执行 MulticastHandleDeath → Dissolve()：每次都重新 Create 一次 UMaterialInstanceDynamic、
 * 重新 SetMaterial 并重开两条 Timeline，表现为材质闪烁 / 性能浪费。
 *
 * 受击反应（Effects.HitReact）不做去重：它在时间轴上是一段可重入的表现，连击时需要每次重新触发。
 *
 * @param EffectProperties 本次 GE 的双方信息快照（TargetASC 为空时直接返回）
 * @param EffectTag        要激活的能力标签（Effects.Death 或 Effects.HitReact）
 */
void UAuraAttributeSet::ActivateAbilityTag(const FEffectProperties& EffectProperties, const FGameplayTag& EffectTag)
{
	UAbilitySystemComponent* TargetASC = EffectProperties.TargetASC;
	if (!TargetASC || !EffectTag.IsValid()) return;

	// 死亡去重：Effects.Death 标签还在，说明死亡能力已经激活过，不要重复跑死亡流程
	if (EffectTag == FAuraGameplayTags::Get().Effects_Death && TargetASC->HasMatchingGameplayTag(EffectTag))
	{
		return;
	}

	// TryActivateAbilitiesByTag 会挑选所有 AbilityTags 匹配该标签、且当前可激活的能力；GA_Death 就是靠这条被激活的
	FGameplayTagContainer TagContainer;
	TagContainer.AddTag(EffectTag);
	TargetASC->TryActivateAbilitiesByTag(TagContainer);
}

// ----------------------------------------------------------------------------
// 属性复制回调（OnRep）
//
// 当属性在服务器端发生变化、同步到客户端时调用。
// GAMEPLAYATTRIBUTE_REP NOTIFY 宏会自动处理：
//   1. 将新值同步到 AbilitySystemComponent
//   2. 触发属性变更委托，通知所有监听者（UI、GameplayEffect 等）
//
// 补充：这些函数只在客户端因复制而触发，服务器上属性变化不会走 OnRep（服务器是权威端，直接改值）；
// 每个函数体都只有一行宏调用，没有任何额外的业务逻辑——不在这里做死亡判定、不在这里钳制、
// 也不在这里重算派生属性（派生值由服务器算好后单独复制）。
// ----------------------------------------------------------------------------

/** Health 由服务器变化并复制到客户端：把复制值写入聚合器并按 OldHealth 广播变更，UI 血条依赖这次广播 */
void UAuraAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Health, OldHealth);
}

/** Mana 复制回调：写聚合器 + 广播变更委托；此处不做钳制（服务器已钳制后再复制） */
void UAuraAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldMana) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Mana, OldMana);
}

/** Strength 复制回调：写聚合器 + 广播；客户端不据此重算 MMC，派生属性由服务器算好后单独复制 */
void UAuraAttributeSet::OnRep_Strength(const FGameplayAttributeData& OldStrength) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Strength, OldStrength);
}

/** Intelligence 复制回调：写聚合器 + 广播；不重算 MMC */
void UAuraAttributeSet::OnRep_Intelligence(const FGameplayAttributeData& OldIntelligence) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Intelligence, OldIntelligence);
}

/** Agility 复制回调：写聚合器 + 广播；不重算 MMC */
void UAuraAttributeSet::OnRep_Agility(const FGameplayAttributeData& OldAgility) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Agility, OldAgility);
}

/** Vigor 复制回调：写聚合器 + 广播；不重算 MMC */
void UAuraAttributeSet::OnRep_Vigor(const FGameplayAttributeData& OldVigor) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Vigor, OldVigor);
}

/** MaxHealth 复制回调：写聚合器 + 广播（UI 的"当前/上限"依赖它）；不在客户端重钳 Health */
void UAuraAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, MaxHealth, OldMaxHealth);
}

/** MaxMana 复制回调：写聚合器 + 广播；不在客户端重钳 Mana */
void UAuraAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, MaxMana, OldMaxMana);
}

/** PhysicalAttack 复制回调：写聚合器 + 广播；纯展示/计算用数值，无额外逻辑 */
void UAuraAttributeSet::OnRep_PhysicalAttack(const FGameplayAttributeData& OldPhysicalAttack) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, PhysicalAttack, OldPhysicalAttack);
}

/** MagicalAttack 复制回调：写聚合器 + 广播；无额外逻辑 */
void UAuraAttributeSet::OnRep_MagicalAttack(const FGameplayAttributeData& OldMagicalAttack) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, MagicalAttack, OldMagicalAttack);
}

/** Armor 复制回调：写聚合器 + 广播；无额外逻辑 */
void UAuraAttributeSet::OnRep_Armor(const FGameplayAttributeData& OldArmor) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Armor, OldArmor);
}

/** MagicResistance 复制回调：写聚合器 + 广播；无额外逻辑 */
void UAuraAttributeSet::OnRep_MagicResistance(const FGameplayAttributeData& OldMagicResistance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, MagicResistance, OldMagicResistance);
}

/** CriticalChance 复制回调：写聚合器 + 广播；值域 [0,75] 由 MMC 保证，这里不重复钳制 */
void UAuraAttributeSet::OnRep_CriticalChance(const FGameplayAttributeData& OldCriticalChance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, CriticalChance, OldCriticalChance);
}

/** HitChance 复制回调：写聚合器 + 广播；值域 [0,100] 由 MMC 保证 */
void UAuraAttributeSet::OnRep_HitChance(const FGameplayAttributeData& OldHitChance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, HitChance, OldHitChance);
}

/** DodgeChance 复制回调：写聚合器 + 广播；值域 [0,60] 由 MMC 保证 */
void UAuraAttributeSet::OnRep_DodgeChance(const FGameplayAttributeData& OldDodgeChance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, DodgeChance, OldDodgeChance);
}

/** AttackSpeed 复制回调：写聚合器 + 广播；值域 [50,250] 由 MMC 保证 */
void UAuraAttributeSet::OnRep_AttackSpeed(const FGameplayAttributeData& OldAttackSpeed) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, AttackSpeed, OldAttackSpeed);
}

/** CooldownReduction 复制回调：写聚合器 + 广播；值域 [0,40] 由 MMC 保证 */
void UAuraAttributeSet::OnRep_CooldownReduction(const FGameplayAttributeData& OldCooldownReduction) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, CooldownReduction, OldCooldownReduction);
}

/** HealthRegen 复制回调：写聚合器 + 广播；这里只是恢复速率数值，周期回复由 Infinite GE 施加 */
void UAuraAttributeSet::OnRep_HealthRegen(const FGameplayAttributeData& OldHealthRegen) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, HealthRegen, OldHealthRegen);
}

/** ManaRegen 复制回调：写聚合器 + 广播；周期回复同样由 Infinite GE 施加 */
void UAuraAttributeSet::OnRep_ManaRegen(const FGameplayAttributeData& OldManaRegen) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, ManaRegen, OldManaRegen);
}

/** MoveSpeed 复制回调：写聚合器 + 广播；当前没有把新速度写回 CharacterMovement 的逻辑 */
void UAuraAttributeSet::OnRep_MoveSpeed(const FGameplayAttributeData& OldMoveSpeed) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, MoveSpeed, OldMoveSpeed);
}

void UAuraAttributeSet::OnRep_Wood(const FGameplayAttributeData& OldWood) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Wood, OldWood);
}

void UAuraAttributeSet::OnRep_Earth(const FGameplayAttributeData& OldEarth) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Earth, OldEarth);
}

void UAuraAttributeSet::OnRep_Lightning(const FGameplayAttributeData& OldLightning) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Lightning, OldLightning);
}

void UAuraAttributeSet::OnRep_Water(const FGameplayAttributeData& OldWater) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Water, OldWater);
}

void UAuraAttributeSet::OnRep_Fire(const FGameplayAttributeData& OldFire) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Fire, OldFire);
}

/**
 * 从 GE 的 ModCallbackData 解析「施法者 / 受击者」双方信息。
 *
 * 为什么需要自己拆：GE 回调只提供 EffectSpec（含 EffectContext）与目标 ASC，
 * "这次效果是谁造成的"必须顺着 EffectContext 取原始施法者的 ASC，再沿 ASC 的 AbilityActorInfo
 * 取 AvatarActor / PlayerController——每一级都可能为空，所以必须逐级判空而不是强转。
 *
 * 为什么用 GetOriginalInstigatorAbilitySystemComponent 而不是 GetInstigator：
 * 后者返回的是"最近一次设置"的 AActor，且被嵌套的 GE（如由 GE 触发的 GE）会把它覆盖成中间对象；
 * "Original" 版本沿上下文链回溯到最初施加者，且直接用 ASC 指针，省掉一次 Actor→ASC 的查找。
 * 之所以从 AbilityActorInfo 取 PlayerController 而不是 Cast<APlayerController>(ASC->GetOwner())：
 * 玩家侧 ASC 挂在 PlayerState 上，它的 Owner 是 PlayerState 而不是 Controller。
 *
 * 目标侧同理：先看 Data.Target 的 AbilityActorInfo 是否有效，再从 AvatarActor 反查 ASC
 * （UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent 会沿 Avatar/Owner 链找 IAbilitySystemInterface），
 * 这样拿到的 ASC 与 Avatar 是同一实体，避免把"属性所在对象"和"表现对象"搞混。
 *
 * 空值后果（本函数不做兜底赋值，全部保持默认构造的 nullptr）：
 *  - AI 敌人施法：SourceController 为空，但 SourceASC/AvatarActor/Character 有值；
 *  - 初始化属性 GE（AAuraCharacterBase::InitDefaultAttributes 设置 Source=Character）：
 *    SourceController 有值（玩家）或为空（敌人），Avatar 是角色本身；
 *  - 目标是道具/可破坏物：TargetCharacter 为空。
 * 调用方（PostGameplayEffectExecute）必须按需判空；当前实现里的日志没有判空（仅描述现状）。
 *
 * @param Data             GE 执行回调数据（只读，不修改）
 * @param EffectProperties 输出参数，调用方负责先默认构造（成员默认均为 nullptr）
 */
void UAuraAttributeSet::SetEffectProperties(const FGameplayEffectModCallbackData& Data, FEffectProperties& EffectProperties)
{
	// --- 获取事件源（Source）信息 ---
	EffectProperties.EffectContextHandle = Data.EffectSpec.GetContext();
	// 原始施法者的 ASC：为 nullptr 说明这次 GE 没有设置过 Source（例如某些系统性/环境 GE）
	EffectProperties.SourceASC = EffectProperties.EffectContextHandle.GetOriginalInstigatorAbilitySystemComponent();

	if (EffectProperties.SourceASC)
	{
		// 双重判空：ASC 存在不代表它完成过 InitAbilityActorInfo（未初始化的 ASC 拿不到 Avatar）
		if (EffectProperties.SourceASC->AbilityActorInfo.IsValid() && EffectProperties.SourceASC->AbilityActorInfo->AvatarActor.IsValid())
		{
			EffectProperties.SourceAvatarActor = EffectProperties.SourceASC->AbilityActorInfo->AvatarActor.Get();
			// Avatar 不一定是 Character（可能是挂 ASC 的道具），转换失败时保持 nullptr
			EffectProperties.SourceCharacter = Cast<ACharacter>(EffectProperties.SourceAvatarActor);

			// 只有玩家控制的 ASC 才有 PlayerController（AI 施法者为空）
			if (EffectProperties.SourceASC->AbilityActorInfo->PlayerController.IsValid())
			{
				EffectProperties.SourceController = EffectProperties.SourceASC->AbilityActorInfo->PlayerController.Get();
			}
		}
	}

	// --- 获取目标（Target）信息 ---
	// 目标 ASC 由 Data.Target 给出，但"目标是谁"仍要经 AvatarActor 解析：
	// 玩家侧的 ASC 属于 PlayerState，属性所在对象并不是玩家看到的那具角色
	if (Data.Target.AbilityActorInfo.IsValid() && Data.Target.AbilityActorInfo->AvatarActor.IsValid())
	{
		EffectProperties.TargetAvatarActor = Data.Target.AbilityActorInfo->AvatarActor.Get();
		EffectProperties.TargetCharacter = Cast<ACharacter>(EffectProperties.TargetAvatarActor);
		EffectProperties.TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(EffectProperties.TargetAvatarActor);

		// 目标不是玩家（敌人/道具）时为空
		if (Data.Target.AbilityActorInfo->PlayerController.IsValid())
		{
			EffectProperties.TargetController = Data.Target.AbilityActorInfo->PlayerController.Get();
		}
	}
}

void UAuraAttributeSet::SendXPEvent(const FEffectProperties& EffectProperties)
{
	if (!EffectProperties.TargetAvatarActor || !EffectProperties.TargetAvatarActor->Implements<UEnemyInterface>() || !EffectProperties.TargetCharacter)
	{
		return;
	}

	const int32 CharacterLevel = ICombatInterface::Execute_GetCharacterLevel(EffectProperties.TargetAvatarActor);
	const ECharacterClass CharacterClass = ICombatInterface::Execute_GetCharacterClass(EffectProperties.TargetCharacter);
	const int32 XPReward = UAuraAbilitySystemLibrary::GetXPRewardByCharacterClassAndLevel(EffectProperties.TargetAvatarActor, CharacterClass, CharacterLevel);
	IEnemyInterface::Execute_RewardDamageContributors(EffectProperties.TargetAvatarActor, XPReward);
}
