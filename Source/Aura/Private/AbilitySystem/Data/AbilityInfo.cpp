// Study Game Ability System _Hades

#include "AbilitySystem/Data/AbilityInfo.h"

#include "Aura/AuraLog.h"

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
