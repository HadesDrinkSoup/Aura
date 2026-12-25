// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "AbilityInfo.generated.h"

class UGameplayAbility;

UENUM(BlueprintType)
enum class EAttributeCompare : uint8
{
	GreaterOrEqual,   // >=
	Greater,          // >
	LessOrEqual,      // <=
	Less,             // <
	Equal,            // ==
	NotEqual,         // !=
};

USTRUCT(BlueprintType)
struct FAttributeRequirement
{
	GENERATED_BODY()

	/** 要检查的 Attribute，编辑器里会列出所有注册过的 AttributeSet 属性 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayAttribute Attribute;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	EAttributeCompare Comparison = EAttributeCompare::GreaterOrEqual;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Value = 0.f;

	/** 当前属性值是否满足 Comparison 与 Value。相等用近似比较。 */
	bool CompareAttributeValue(float Current) const;
};

USTRUCT(BlueprintType)
struct FAbilityUnlockRequirements
{
	GENERATED_BODY()
	/** 需要的角色等级 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 PlayerLevel = 1;

	/** 前置技能：全部已学会才解锁（AND） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FGameplayTag> AbilityTags;

	/** 状态解锁标记、被动解锁 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FGameplayTag> OwnedTags;

	/** 多选一的前置 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FGameplayTag> AnyOfOwnedTags;
	
	/** 属性值要求（全部满足才解锁） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FAttributeRequirement> Attributes;
};

USTRUCT(BlueprintType)
struct FAuraAbilityInfo
{
	GENERATED_BODY()
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayAbility> Ability;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FAbilityUnlockRequirements AbilityUnlockRequirements = FAbilityUnlockRequirements();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag AbilityTag = FGameplayTag();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGameplayTag CooldownTag = FGameplayTag();
	
	UPROPERTY( BlueprintReadOnly)
	FGameplayTag StatusTag = FGameplayTag();
	
	UPROPERTY(BlueprintReadOnly)
	FGameplayTag InputTag = FGameplayTag();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<const UTexture2D> Icon = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<const UMaterialInstance> BackgroundMaterial = nullptr;
};

UCLASS()
class AURA_API UAbilityInfo : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AbilityInformation")
	TArray<FAuraAbilityInfo> AbilitiesInformation;
	
	FAuraAbilityInfo FindAbilityInfoByAbilityTag(FGameplayTag AbilityTag, bool bLogNotFound = true) const;
};
