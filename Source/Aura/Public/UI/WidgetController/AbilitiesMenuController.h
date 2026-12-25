// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "UI/WidgetController/AuraWidgetController.h"
#include "AbilitiesMenuController.generated.h"

UCLASS()
class AURA_API UAbilitiesMenuController : public UAuraWidgetController
{
	GENERATED_BODY()
public:
	virtual void BroadCastInitialValues() override;
	virtual void BindCallbacksToDependencies() override;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnPlayerStateChangedDelegae OnAbilityPointsChanged;

private:
	/** 防止菜单反复打开时把 AbilityStatusChanged 绑多次 */
	bool bCallbacksBound = false;
};
