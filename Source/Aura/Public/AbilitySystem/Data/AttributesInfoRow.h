// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataTable.h"
#include "AttributesInfoRow.generated.h"

/**
 * DataTable 行：属性 Tag → 展示用文案/图标（纯配置，不含运行时数值）。
 *
 * Row Name 必须等于 AttributeTag 完整路径（如 Attributes.Pool.Health）。
 */
USTRUCT(BlueprintType)
struct FAuraAttributeInfo : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	FGameplayTag AttributeTag = FGameplayTag();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	TSoftObjectPtr<UTexture2D> Image = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	FText AttributeName = FText();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	FText AttributeDescription = FText();
};

/**
 * 属性菜单 UI 用的运行时载荷：表行配置 + 当前数值。
 * 由 AttributesMenuController 组装后通过 AttributeInfoChanged 广播。
 */
USTRUCT(BlueprintType)
struct FAuraAttributeUIInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	FGameplayTag AttributeTag = FGameplayTag();

	UPROPERTY(BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	TSoftObjectPtr<UTexture2D> Image = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	FText AttributeName = FText();

	UPROPERTY(BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	FText AttributeDescription = FText();

	UPROPERTY(BlueprintReadOnly, Category = "Aura|Data|AttributeInfo")
	float AttributeValue = 0.f;

	static FAuraAttributeUIInfo FromRow(const FAuraAttributeInfo& Row, const float InAttributeValue)
	{
		FAuraAttributeUIInfo Info;
		Info.AttributeTag = Row.AttributeTag;
		Info.Image = Row.Image;
		Info.AttributeName = Row.AttributeName;
		Info.AttributeDescription = Row.AttributeDescription;
		Info.AttributeValue = InAttributeValue;
		return Info;
	}
};
