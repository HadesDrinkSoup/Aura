// Study Game Ability System _Hades

#include "UI/WidgetController/AttributesMenuController.h"

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Data/AttributesInfoRow.h"
#include "Aura/AuraLog.h"
#include "Engine/DataTable.h"

void UAttributesMenuController::BroadCastInitialValues()
{
	if (!AttributeInfoDataTable)
	{
		UE_LOG(AuraLog, Error, TEXT("[AttributesMenuController] AttributeInfoDataTable 未配置，请在 Bp_AttributesMenuController 的 Attributes Information 中指定 DT_AttributesInfo"));
		return;
	}

	for (TPair<FGameplayTag, TStaticFuncPtr<FGameplayAttribute()>>& Pair : AuraAttributeSet->TagsToAttributesMap)
	{
		BroadcastAttributeInfo(Pair.Key);
	}
}

void UAttributesMenuController::BindCallbacksToDependencies()
{
	if (bCallbacksBound) return;
	for (TPair<FGameplayTag, TStaticFuncPtr<FGameplayAttribute()>>& Pair : AuraAttributeSet->TagsToAttributesMap)
	{
		AuraAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Pair.Value()).AddLambda(
			[this, AttributeTag = Pair.Key](const FOnAttributeChangeData& Data)
			{
				BroadcastAttributeInfo(AttributeTag);
			});
	}
	bCallbacksBound = true;
}

void UAttributesMenuController::BroadcastAttributeInfo(const FGameplayTag& AttributeTag) const
{
	if (!AttributeInfoDataTable)
	{
		UE_LOG(AuraLog, Error, TEXT("[AttributesMenuController] AttributeInfoDataTable 未配置，请在 Bp_AttributesMenuController 的 Attributes Information 中指定 DT_AttributesInfo"));
		return;
	}

	const FAuraAttributeInfo* Row = AttributeInfoDataTable->FindRow<FAuraAttributeInfo>(AttributeTag.GetTagName(),TEXT("AttributesMenuController::BroadcastAttributeInfo"));
	if (!Row)
	{
		UE_LOG(AuraLog, Warning, TEXT("[AttributesMenuController] DT_AttributesInfo 中缺少行 [%s]，已跳过该属性"), *AttributeTag.ToString());
		return;
	}

	const TStaticFuncPtr<FGameplayAttribute()>* AttributeDelegate = AuraAttributeSet->TagsToAttributesMap.Find(AttributeTag);
	if (!AttributeDelegate)
	{
		return;
	}

	const float Value = (*AttributeDelegate)().GetNumericValue(AuraAttributeSet);
	AttributeInfoChanged.Broadcast(FAuraAttributeUIInfo::FromRow(*Row, Value));
}
