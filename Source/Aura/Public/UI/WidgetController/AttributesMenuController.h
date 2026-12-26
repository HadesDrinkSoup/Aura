// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "UI/WidgetController/AuraWidgetController.h"
#include "AttributesMenuController.generated.h"

struct FAuraAttributeUIInfo;
struct FGameplayTag;
class UDataTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAttributeInfoChangedDelegate, FAuraAttributeUIInfo, AttributeInfo);

UCLASS()
class AURA_API UAttributesMenuController : public UAuraWidgetController
{
	GENERATED_BODY()
public:
	virtual void BroadCastInitialValues() override;
	virtual void BindCallbacksToDependencies() override;
	
	/** 属性行按钮调用。必须公开：WBP_ValueRowButton 不是本类蓝图，protected 下节点会失效。 */
	UFUNCTION(BlueprintCallable, Category = "Aura|UI|LevelUp")
	void UpgradeAttribute(const FGameplayTag& AttributeTag);
	
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnAttributeInfoChangedDelegate AttributeInfoChanged;
		
	UPROPERTY(BlueprintAssignable, Category = "Aura|UI|Delegate")
	FOnPlayerStateChangedDelegate OnAttributePointsChanged;

protected:
	/** 根据标签查找并广播单个属性信息；数据表或标签缺失时安全跳过 */
	void BroadcastAttributeInfo(const FGameplayTag& AttributeTag) const;

	/**
	 * 属性展示信息表（行类型 FAuraAttributeInfo）。
	 * Row Name 须与属性 Tag 完整路径一致，例如 Attributes.Pool.Health。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|UI|Attributes", meta = (RequiredAssetDataTags = "RowStructure=/Script/Aura.AuraAttributeInfo"))
	TObjectPtr<UDataTable> AttributeInfoDataTable;
	
private:
	/** 防止 BindCallbacksToDependencies 重复绑定 */
	bool bCallbacksBound = false;
};
