// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PlayerInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UPlayerInterface : public UInterface
{
	GENERATED_BODY()
};


class AURA_API IPlayerInterface
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintNativeEvent)
	void AddXP(const int32 InXp);
	
	UFUNCTION(BlueprintNativeEvent)
	void AddAttributePoints(const int32 InAttributePoints);
	
	UFUNCTION(BlueprintNativeEvent)
	void AddAbilityPoints(const int32 InAbilityPoints);
	
	UFUNCTION(BlueprintNativeEvent)
	void AddPlayerLevel(const int32 InLevel);
	
	UFUNCTION(BlueprintNativeEvent)
	int32 GetXP() const;
	
	UFUNCTION(BlueprintNativeEvent)
	int32 GetAttributePointsReward(const int32 Level) const;
	
	UFUNCTION(BlueprintNativeEvent)
	int32 GetAbilityPointsReward(const int32 Level) const;
	
	UFUNCTION(BlueprintNativeEvent)
	int32 GetAvailableAttributePoints() const;
	
	UFUNCTION(BlueprintNativeEvent)
	int32 FindPlayerLevelByXP(const int32 InXP) const;
	
	UFUNCTION(BlueprintNativeEvent)
	void LevelUpEffect();
};
