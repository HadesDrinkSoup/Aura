// Study Game Ability System _Hades

#include "UI/WidgetController/AttributesMenuController.h"

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Data/AttributesInfoRow.h"
#include "Aura/AuraLog.h"
#include "Engine/DataTable.h"
#include "Player/AuraPlayerState.h"

void UAttributesMenuController::BroadCastInitialValues()
{
	// 委托只在数值变化时触发。菜单打开时点数往往已经发过，这里补一次当前值，
	// 已绑定的 Globe 才能立刻写出 Text_Points，而不是停在设计器里的默认文本。
	if (AuraPlayerState)
	{
		OnAttributePointsChanged.Broadcast(AuraPlayerState->GetAttributePoints());
		OnSkillPointsChanged.Broadcast(AuraPlayerState->GetSkillPoints());
	}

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
			[this, AttributeTag = Pair.Key](const FOnAttributeChangeData&)
			{
				BroadcastAttributeInfo(AttributeTag);
			});
	}
	AuraPlayerState->OnAttributePointsChanged.AddLambda(
	[this](const int32 NewAttributePoints)
		{
		OnAttributePointsChanged.Broadcast(NewAttributePoints);
		});
	
	AuraPlayerState->OnSkillPointsChanged.AddLambda(
		[this](const int32 NewSkillPoints)
		{
			OnSkillPointsChanged.Broadcast(NewSkillPoints);
		});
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
