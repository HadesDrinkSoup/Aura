// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AuraWidgetController.generated.h"

class UAbilityInfo;
struct FAuraAbilityInfo;
class UAuraAttributeSet;
class UAuraAbilitySystemComponent;
class AAuraPlayerState;
class AAuraPlayerController;

/** 浮点属性值变化委托：NewValue — 变化后的属性值，OldValue — 变化前的属性值 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAttributeValueChangedDelegate, float, NewValue, float, OldValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMessageWidgetRowDelegate, FUIWidgetRow, Row);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAbilityInfoChangedDelegate, const FAuraAbilityInfo&, AbilityInfo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnXPPercentChangedDelegate, float, Percent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerStateChangedDelegate, int32, NewNum);


/**
 * WidgetController 初始化参数结构体
 *
 * 将 GAS 所需的四个核心对象打包传递给 WidgetController。
 * 设计为结构体而非散列参数，便于扩展且避免参数列表过长。
 */
USTRUCT(BlueprintType)
struct FWidgetControllerParams
{
	GENERATED_BODY()

	FWidgetControllerParams() {}

	FWidgetControllerParams(AAuraPlayerController* PC, AAuraPlayerState* PS, UAuraAbilitySystemComponent* ASC, UAuraAttributeSet* AS)
	{
		AuraPlayerController = PC;
		AuraPlayerState = PS;
		AuraAbilitySystemComponent = ASC;
		AuraAttributeSet = AS;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|UI|WidgetController")
	TObjectPtr<AAuraPlayerController> AuraPlayerController;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|UI|WidgetController")
	TObjectPtr<AAuraPlayerState> AuraPlayerState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|UI|WidgetController")
	TObjectPtr<UAuraAbilitySystemComponent> AuraAbilitySystemComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|UI|WidgetController")
	TObjectPtr<UAuraAttributeSet> AuraAttributeSet;
};

UCLASS(Blueprintable, Abstract)
class AURA_API UAuraWidgetController : public UObject
{
	GENERATED_BODY()
public:
	/** 设置 GAS 所需的四个核心对象引用 */
	UFUNCTION(BlueprintCallable)
	void SetWidgetControllerParams(const FWidgetControllerParams& WidgetControllerParams);
	
	
	UFUNCTION(BlueprintCallable)
	virtual void BroadCastInitialValues();
	virtual void BindCallbacksToDependencies();
	
	void BroadCastAbilitiesInfo() const;
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FAbilityInfoChangedDelegate AbilityInfoChanged;
	
protected:
	/** 玩家控制器 */
	UPROPERTY(BlueprintReadOnly, Category = "Aura|UI|WidgetController")
	TObjectPtr<AAuraPlayerController> AuraPlayerController;

	/** 玩家状态（网络复制） */
	UPROPERTY(BlueprintReadOnly, Category = "Aura|UI|WidgetController")
	TObjectPtr<AAuraPlayerState> AuraPlayerState;

	/** 技能系统组件 */
	UPROPERTY(BlueprintReadOnly, Category = "Aura|UI|WidgetController")
	TObjectPtr<UAuraAbilitySystemComponent> AuraAbilitySystemComponent;

	/** 属性集（包含 Health, Mana, MaxHealth, MaxMana 等） */
	UPROPERTY(BlueprintReadOnly, Category = "Aura|UI|WidgetController")
	TObjectPtr<UAuraAttributeSet> AuraAttributeSet;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|UI|AbilityInfo")
	TObjectPtr<UAbilityInfo> AbilitiesInfo;
};
