// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/AuraGameplayAbility.h"
#include "AuraSummonAbility.generated.h"

UCLASS()
class AURA_API UAuraSummonAbility : public UAuraGameplayAbility
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable)
	TArray<FVector> GetSpawnLocations() const;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Summoning")
	TArray<TSubclassOf<AActor>> MinionsClasses;
	
	UPROPERTY(EditDefaultsOnly, Category = "Summoning")
	int32 NumMinions = 5;
	
	UPROPERTY(EditDefaultsOnly, Category = "Summoning")
	float InnerRadius = 80.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Summoning")
	float OuterRadius = 300.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Summoning")
	float Angle = 45.f;
};
