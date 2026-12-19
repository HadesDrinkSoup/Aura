// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataTable.h"
#include "UI/WidgetController/AuraWidgetController.h"
#include "OverlayWidgetController.generated.h"

class UAbilityInfo;

UCLASS(Blueprintable)
class AURA_API UOverlayWidgetController : public UAuraWidgetController
{
	GENERATED_BODY()
public:
	/** 重写基类：广播 Health 和 MaxHealth 的初始值 */
	virtual void BroadCastInitialValues() override;
	
	virtual void BindCallbacksToDependencies() override;

	/** 生命值变化时广播的委托（蓝图绑定到 HealthGlobe 更新 UI） */
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnAttributeValueChangedDelegate OnHealthChanged;

	/** 最大生命值变化时广播的委托（蓝图绑定到 HealthGlobe 更新进度条上限） */
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnAttributeValueChangedDelegate OnMaxHealthChanged;

	/** 魔法值变化时广播的委托 */
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnAttributeValueChangedDelegate OnManaChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnAttributeValueChangedDelegate OnMaxManaChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FMessageWidgetRowDelegate MessageWidgetRow;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FAbilityInfoDelegate AbilityInfo;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnXPPercentChangedDelegate OnXPPercentChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnPlayerStateChangedDelegae OnPlayerLevelChanged;
	
protected:
	
	void OnInitializeStartupAbilities() const;
	void OnXPChanged(int32 NewXP) const;
	
	template <typename  T>
	static T* GetDataTableRowByTag(TObjectPtr<UDataTable> DataTable, const FGameplayTag& Tag);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|UI|Message")
	TObjectPtr<UDataTable> MessageWidgetDataTable;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|UI|AbilityInfo")
	TObjectPtr<UAbilityInfo> AbilitiesInfo;
	
private:
	/** 防止 BindCallbacksToDependencies 重复绑定 */
	bool bCallbacksBound = false;
};

template <typename T>
T* UOverlayWidgetController::GetDataTableRowByTag(const TObjectPtr<UDataTable> DataTable, const FGameplayTag& Tag)
{
	return DataTable->FindRow<T>(Tag.GetTagName(), TEXT(""));
}
