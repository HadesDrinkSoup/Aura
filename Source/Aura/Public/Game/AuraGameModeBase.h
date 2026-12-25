// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AuraGameModeBase.generated.h"

class UAbilityInfo;
class UCharacterClassInfo;

UCLASS()
class AURA_API AAuraGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	/** 取职业配置表；未配置时打警告（属性会全部下发失败，必须配） */
	const UCharacterClassInfo* GetCharacterClassInfo() const;
	
	const UAbilityInfo* GetAbilityInfo() const;
	
protected:
	/** 全局职业配置表（DA_CharacterClassInfo） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|GameMode|Data", meta = (DisplayName = "职业信息资产"))
	TObjectPtr<UCharacterClassInfo> CharacterClassInfo;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|GameMode|Data", meta = (DisplayName = "能力信息资产"))
	TObjectPtr<UAbilityInfo> AbilityInfo;
};
