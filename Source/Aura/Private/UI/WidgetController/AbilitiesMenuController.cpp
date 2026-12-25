// Study Game Ability System _Hades


#include "UI/WidgetController/AbilitiesMenuController.h"

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/Data/AbilityInfo.h"
#include "Player/AuraPlayerState.h"

void UAbilitiesMenuController::BroadCastInitialValues()
{
	BroadCastAbilitiesInfo();
	if (AuraPlayerState)
	{
		OnAbilityPointsChanged.Broadcast(AuraPlayerState->GetAbilityPoints());
	}
}

void UAbilitiesMenuController::BindCallbacksToDependencies()
{
	if (bCallbacksBound || !AuraAbilitySystemComponent) return;

	// 菜单开着时属性跨过门槛，ASC 会发这条；不绑的话图标要等下次 BroadCastInitialValues 才变。
	AuraAbilitySystemComponent->AbilityStatusChanged.AddLambda([this](const FGameplayTag& AbilityTag, const FGameplayTag& StatusTag)
	{
		if (AbilitiesInfo)
		{
			FAuraAbilityInfo Info = AbilitiesInfo->FindAbilityInfoByAbilityTag(AbilityTag);
			Info.StatusTag = StatusTag;
			AbilityInfo.Broadcast(Info);
		}
	});
	
	AuraPlayerState->OnAbilityPointsChanged.AddLambda([this](const int32 NewAbilityPoints)
	{
		OnAbilityPointsChanged.Broadcast(NewAbilityPoints);
	});
	bCallbacksBound = true;
}
