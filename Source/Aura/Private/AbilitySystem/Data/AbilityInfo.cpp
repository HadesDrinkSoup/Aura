// Study Game Ability System _Hades

#include "AbilitySystem/Data/AbilityInfo.h"

#include "Aura/AuraLog.h"

bool FAttributeRequirement::CompareAttributeValue(const float Current) const
{
	switch (Comparison)
	{
	case EAttributeCompare::GreaterOrEqual: return Current >= Value;
	case EAttributeCompare::Greater:        return Current > Value;
	case EAttributeCompare::LessOrEqual:    return Current <= Value;
	case EAttributeCompare::Less:           return Current < Value;
	case EAttributeCompare::Equal:          return FMath::IsNearlyEqual(Current, Value);
	case EAttributeCompare::NotEqual:       return !FMath::IsNearlyEqual(Current, Value);
	default:                                return false;
	}
}

FAuraAbilityInfo UAbilityInfo::FindAbilityInfoByAbilityTag(const FGameplayTag AbilityTag, const bool bLogNotFound) const
{
	for (FAuraAbilityInfo AbilityInfo : AbilitiesInformation)
	{
		if (AbilityInfo.AbilityTag.MatchesTagExact(AbilityTag))
		{
			return AbilityInfo;
		}
	}
	if (bLogNotFound)
	{
		UE_LOG(AuraLog, Error, TEXT("未能在[%s]能力信息中找到对应能力标签标签[%s]"), *GetNameSafe(this), *AbilityTag.ToString());	
	}
	return FAuraAbilityInfo();
}
