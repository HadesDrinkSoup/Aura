// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "UI/WidgetController/AuraWidgetController.h"
#include "AbilitiesMenuController.generated.h"

struct FGameplayTag;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAbilityGlobeSelectedDelegate, bool, bSpendAbilityPoints, bool, bEquippedButtonEnabled);

UCLASS()
class AURA_API UAbilitiesMenuController : public UAuraWidgetController
{
	GENERATED_BODY()
public:
	virtual void BroadCastInitialValues() override;
	virtual void BindCallbacksToDependencies() override;
	
	UFUNCTION(BlueprintCallable)
	void AbilityGlobeSelected(const FGameplayTag& AbilityTag);
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnPlayerStateChangedDelegate OnAbilityPointsChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnAbilityGlobeSelectedDelegate OnSpellAbilityPoints;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnAbilityGlobeSelectedDelegate OnAbilitySelect;

private:
	static void ShouldEnableButtons(const FGameplayTag& AbilityStatus, int32 AbilityPoints, bool& bShouldEnabledSpellAbilityPointsButton, bool& bShouldEnabledEquipButton);
	
	/** 防止菜单反复打开时把 AbilityStatusChanged 绑多次 */
	bool bCallbacksBound = false;
};
