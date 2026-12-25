// Study Game Ability System _Hades


#include "UI/WidgetController/AbilitiesMenuController.h"

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/Data/AbilityInfo.h"

void UAbilitiesMenuController::BroadCastInitialValues()
{
	BroadCastAbilitiesInfo();
}

void UAbilitiesMenuController::BindCallbacksToDependencies()
{
	AuraAbilitySystemComponent->AbilityStatusChanged.AddLambda([this](const FGameplayTag& AbilityTag, const FGameplayTag& StatusTag)
	{
		if (AbilitiesInfo)
		{
			FAuraAbilityInfo Info = AbilitiesInfo->FindAbilityInfoByAbilityTag(AbilityTag);
			Info.StatusTag = StatusTag;
			AbilityInfo.Broadcast(Info);
		}
	});
}
