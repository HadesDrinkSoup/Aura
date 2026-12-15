// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "WaitCooldownChange.generated.h"

struct FActiveGameplayEffectHandle;
struct FGameplayEffectSpec;
class UAbilitySystemComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCooldownChangedDelegate, FGameplayTag, CooldownTag, float, TimeRemaining, float, Duration);

UCLASS(BlueprintType, meta = (ExposedAsyncProxy = AsyncTask))
class AURA_API UWaitCooldownChange : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintAssignable)
	FOnCooldownChangedDelegate OnCooldownBegin;

	UPROPERTY(BlueprintAssignable)
	FOnCooldownChangedDelegate OnCooldownEnd;

	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true"))
	static UWaitCooldownChange* WaitForCooldownChange(UAbilitySystemComponent* AbilitySystemComponent,FGameplayTagContainer InCooldownTags,bool InUseServerCooldown = false);

	// 必须由调用方（通常是 UI Widget 的 Destruct）手动调用
	UFUNCTION(BlueprintCallable)
	void EndTask();
	
protected:
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> ASC;

	FGameplayTagContainer CooldownTags;

	bool UseServerCooldown = false;

	// ASC 添加 GE 时的回调
	void OnActiveGameplayEffectAddedCallback(UAbilitySystemComponent* Target,const FGameplayEffectSpec& SpecApplied,FActiveGameplayEffectHandle ActiveHandle) const;

	// 冷却标签计数变化时的回调
	void CooldownTagChanged(const FGameplayTag CooldownTag, int32 NewCount) const;

	// 查询某个冷却标签当前的剩余时间与总时长
	bool GetCooldownRemainingForTag(const FGameplayTagContainer& InCooldownTags, float& TimeRemaining, float& CooldownDuration) const;
};
