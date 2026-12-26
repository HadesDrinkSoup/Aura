// Study Game Ability System _Hades


#include "UI/WidgetController/AbilitiesMenuController.h"

#include "AuraGamepalyTags.h"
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
			AbilityInfoChanged.Broadcast(Info);
		}
	});
	
	AuraPlayerState->OnAbilityPointsChanged.AddLambda([this](const int32 NewAbilityPoints)
	{
		OnAbilityPointsChanged.Broadcast(NewAbilityPoints);
	});
	bCallbacksBound = true;
}

void UAbilitiesMenuController::AbilityGlobeSelected(const FGameplayTag& AbilityTag)
{
	const int32 AbilityPoints = AuraPlayerState->GetAbilityPoints();
	const FAuraGameplayTags GameplayTags = FAuraGameplayTags::Get();
	FGameplayTag AbilityStatus;
	const bool bTagValid = AbilityTag.IsValid();
	const bool bTagNone = AbilityTag.MatchesTagExact(GameplayTags.Abilities_None);
	const FGameplayAbilitySpec* AbilitySpec = AuraAbilitySystemComponent->GetAbilitySpecByAbilityTag(AbilityTag);
	const bool bAbilitySpecValid = AbilitySpec != nullptr;
	if (!bTagValid || bTagNone || !bAbilitySpecValid)
	{
		AbilityStatus = GameplayTags.Abilities_Status_Locked;
	}
	else
	{
		AbilityStatus = AuraAbilitySystemComponent->GetAbilityStatusTagByGameplaySpec(*AbilitySpec);
	}
	bool bShouldEnabledSpellAbilityPointsButton = false;
	bool bShouldEnabledEquipButton = false;
	
	ShouldEnableButtons(AbilityStatus, AbilityPoints, bShouldEnabledSpellAbilityPointsButton, bShouldEnabledEquipButton);
	OnAbilitySelect.Broadcast(bShouldEnabledSpellAbilityPointsButton, bShouldEnabledEquipButton);
}

void UAbilitiesMenuController::ShouldEnableButtons(const FGameplayTag& AbilityStatus, int32 AbilityPoints, bool& bShouldEnabledSpellAbilityPointsButton, bool& bShouldEnabledEquipButton)
{
	const FAuraGameplayTags GameplayTags = FAuraGameplayTags::Get();
	bShouldEnabledSpellAbilityPointsButton = false;
	bShouldEnabledEquipButton = false;
	if (AbilityStatus.MatchesTagExact(GameplayTags.Abilities_Status_Eligible))
	{
		bShouldEnabledEquipButton = false;
		if (AbilityPoints > 0)
		{
			bShouldEnabledSpellAbilityPointsButton = true;
		}
	}
	else if (AbilityStatus.MatchesTagExact(GameplayTags.Abilities_Status_Equipped))
	{
		bShouldEnabledEquipButton = false;
		if (AbilityPoints > 0)
		{
			bShouldEnabledSpellAbilityPointsButton = true;
		}
	}
	else if (AbilityStatus.MatchesTagExact(GameplayTags.Abilities_Status_UnLocked))
	{
		bShouldEnabledEquipButton = true;
		if (AbilityPoints > 0)
		{
			bShouldEnabledSpellAbilityPointsButton = true;
		}
	}
	else if (AbilityStatus.MatchesTagExact(GameplayTags.Abilities_Status_Locked))
	{
		bShouldEnabledEquipButton = false;
	}
}
