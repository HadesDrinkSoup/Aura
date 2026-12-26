// Study Game Ability System _Hades

#include "UI/WidgetController/AuraWidgetController.h"

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/Data/AbilityInfo.h"
#include "Aura/AuraLog.h"

void UAuraWidgetController::SetWidgetControllerParams(const FWidgetControllerParams& WidgetControllerParams)
{
	// 将 FWidgetControllerParams 中的四个核心 GAS 引用复制到成员变量
	AuraPlayerController = WidgetControllerParams.AuraPlayerController;
	AuraPlayerState = WidgetControllerParams.AuraPlayerState;
	AuraAbilitySystemComponent = WidgetControllerParams.AuraAbilitySystemComponent;
	AuraAttributeSet = WidgetControllerParams.AuraAttributeSet;
}

void UAuraWidgetController::BroadCastInitialValues()
{
}

void UAuraWidgetController::BindCallbacksToDependencies()
{
}

void UAuraWidgetController::BroadCastAbilitiesInfo() const
{
	if (!AuraAbilitySystemComponent->bStartupAbilitiesGiven) return;
	FForEachAbilitiesDelegate Delegate;
	Delegate.BindLambda([this](const FGameplayAbilitySpec& AbilitySpec)
	{
		if (!AbilitiesInfo)
		{
			UE_LOG(AuraLog, Error, TEXT("AbilitiesInfo为空请在 %s 中设置"), *GetNameSafe(this));
			return;
		}
		FAuraAbilityInfo Info = AbilitiesInfo->FindAbilityInfoByAbilityTag(AuraAbilitySystemComponent->GetAbilityTagByGameplaySpec(AbilitySpec));
		Info.InputTag = AuraAbilitySystemComponent->GetAbilityInputTagByGameplaySpec(AbilitySpec);
		Info.StatusTag = AuraAbilitySystemComponent->GetAbilityStatusTagByGameplaySpec(AbilitySpec);
		AbilityInfoChanged.Broadcast(Info);
	});
	AuraAbilitySystemComponent->ForEachAbilities(Delegate);
}
