// Study Game Ability System _Hades

#include "UI/WidgetController/OverlayWidgetController.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Data/AbilityInfo.h"
#include "AbilitySystem/Data/LevelUpInfoRow.h"
#include "Aura/AuraLog.h"
#include "Engine/DataTable.h"
#include "Player/AuraPlayerState.h"
#include "UI/Widget/AuraWidgetRow.h"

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
	OnXPChanged(AuraPlayerState->GetXP());
}

void UOverlayWidgetController::BindCallbacksToDependencies()
{
	if (bCallbacksBound) return;
	AuraPlayerState->OnXPChanged.AddUObject(this, &UOverlayWidgetController::OnXPChanged);
	AuraPlayerState->OnPlayerLevelChanged.AddLambda(
		[this](const int32 NewLevel)
		{
			OnPlayerLevelChanged.Broadcast(NewLevel);
		});
	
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

void UOverlayWidgetController::OnXPChanged(const int32 NewXP) const
{
	const UDataTable* LevelUpTable = AuraPlayerState->LevelUpTable;
	if (!LevelUpTable)
	{
		UE_LOG(AuraLog, Error, TEXT("[OverlayWidgetController] LevelUpTable 未配置，请在 BP_AuraPlayerState 中指定升级信息表"));
		return;
	}

	// 当前等级：表行名是等级数字，LevelUpRequirement 为到达该级的累计 XP
	const int32 Level = UAuraAbilitySystemLibrary::FindLevelByXP(LevelUpTable, NewXP);

	// 本级起点：1 级从 0 开始，否则取「当前等级」那一行的累计要求
	int32 PrevRequirement = 0;
	if (Level >= 2)
	{
		if (const FLevelUpInformation* CurrentRow = LevelUpTable->FindRow<FLevelUpInformation>(FName(*FString::FromInt(Level)), TEXT("OnXPChanged")))
		{
			PrevRequirement = CurrentRow->LevelUpRequirement;
		}
	}

	// 下一级门槛：没有下一行说明已满级，进度条拉满
	const FLevelUpInformation* NextRow = LevelUpTable->FindRow<FLevelUpInformation>(FName(*FString::FromInt(Level + 1)), TEXT("OnXPChanged"));
	if (!NextRow)
	{
		OnXPPercentChanged.Broadcast(1.f);
		return;
	}

	const int32 Delta = NextRow->LevelUpRequirement - PrevRequirement;
	if (Delta <= 0)
	{
		OnXPPercentChanged.Broadcast(1.f);
		return;
	}

	const float Percent = static_cast<float>(NewXP - PrevRequirement) / static_cast<float>(Delta);
	OnXPPercentChanged.Broadcast(FMath::Clamp(Percent, 0.f, 1.f));
}

