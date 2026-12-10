// Study Game Ability System _Hades

#include "UI/WidgetController/OverlayWidgetController.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Data/AbilityInfo.h"
#include "Aura/AuraLog.h"

void UOverlayWidgetController::BroadCastInitialValues()
{
	// 广播当前的初始值
	// 这对于正确显示 UI 初始状态至关重要：
	//   - 如果不广播初始值，Widget 会显示默认的 0/0，直到第一次属性变化
	//   - 广播后，立即显示正确的当前数值
	OnHealthChanged.Broadcast(AuraAttributeSet->GetHealth(), -1.f);
	OnMaxHealthChanged.Broadcast(AuraAttributeSet->GetMaxHealth(), -1.f);
	OnManaChanged.Broadcast(AuraAttributeSet->GetMana(), -1.f);
	OnMaxManaChanged.Broadcast(AuraAttributeSet->GetMaxMana(), -1.f);
}

void UOverlayWidgetController::BindCallbacksToDependencies()
{
	if (bCallbacksBound) return;

	AuraAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetHealthAttribute())
		.AddLambda([this](const FOnAttributeChangeData& Data)
		{
			OnHealthChanged.Broadcast(Data.NewValue, Data.OldValue);
		});
	AuraAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetMaxHealthAttribute())
		.AddLambda([this](const FOnAttributeChangeData& Data)
		{
			OnMaxHealthChanged.Broadcast(Data.NewValue, Data.OldValue);
		});
	AuraAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetManaAttribute())
		.AddLambda([this](const FOnAttributeChangeData& Data)
		{
			OnManaChanged.Broadcast(Data.NewValue, Data.OldValue);
		});
	AuraAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetMaxManaAttribute())
		.AddLambda([this](const FOnAttributeChangeData& Data)
		{
			OnMaxManaChanged.Broadcast(Data.NewValue, Data.OldValue);
		});
	AuraAbilitySystemComponent->EffectAssetTags.AddLambda(
		[this](const FGameplayTagContainer& AssetTags)
		{
			const FGameplayTag MessageTag = FGameplayTag::RequestGameplayTag(FName("Message"));
			for (const FGameplayTag& Tag : AssetTags)
			{
				if (Tag.MatchesTag(MessageTag))
				{
					const FUIWidgetRow* Row = GetDataTableRowByTag<FUIWidgetRow>(MessageWidgetDataTable, Tag);
					MessageWidgetRow.Broadcast(*Row);
				}
			}
		});
	
	if (AuraAbilitySystemComponent->bStartupAbilitiesGiven)
	{
		OnInitializeStartupAbilities();
	}
	else
	{
		AuraAbilitySystemComponent->StartupAbilitiesGiven.AddUObject(this, &UOverlayWidgetController::OnInitializeStartupAbilities);
	}

	bCallbacksBound = true;
}

void UOverlayWidgetController::OnInitializeStartupAbilities() const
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
		FAuraAbilityInfo Info = AbilitiesInfo->FindAbilityInfoByAbilityTag(AuraAbilitySystemComponent->GetAbilityTagForGameplaySpec(AbilitySpec));
		Info.InputTag = AuraAbilitySystemComponent->GetAbilityInputTagForGameplaySpec(AbilitySpec);
		AbilityInfo.Broadcast(Info);
	});
	AuraAbilitySystemComponent->ForEachAbilities(Delegate);
}
