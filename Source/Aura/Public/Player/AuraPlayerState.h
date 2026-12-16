// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "Interface/CombatInterface.h"
#include "AuraPlayerState.generated.h"

class UAuraAttributeSet;
class UAttributeSet;
class UAbilitySystemComponent;
class UDataTable;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnPlayerStateChangedDelegate, int32);

UCLASS()
class AURA_API AAuraPlayerState : public APlayerState, public IAbilitySystemInterface, public ICombatInterface
{
	GENERATED_BODY() 
public:
	AAuraPlayerState();
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	// 获取 ASC
	virtual UAuraAbilitySystemComponent* GetAbilitySystemComponent() const override {return AbilitySystemComponent;}
	// 获取属性集的便捷访问方法
	UAuraAttributeSet* GetAttributeSet() const {return AttributeSet;}
	int32 GetPlayerLevel() const {return PlayerLevel;}
	int32 GetXP() const {return XP;}
	
	void SetXP(const int32 InXP);
	void SetPlayerLevel(const int32 InPlayerLevel);
	
	void AddXP(const int32 InXP);
	void AddPlayerLevel(const int32 InLevel);
	
	FOnPlayerStateChangedDelegate OnXPChanged;
	FOnPlayerStateChangedDelegate OnPlayerLevelChanged;
	
	/** 升级信息表（行类型 FLevelUpInformation），在 BP_AuraPlayerState 中指定 DT_LevelUpInfo */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|PlayerState|Defaults", meta = (DisplayName = "升级信息表"))
	TObjectPtr<UDataTable> LevelUpTable;
	
protected:
	// 技能系统组件 —— GAS 核心，管理技能授予、激活与 GameplayEffect
	UPROPERTY(VisibleAnywhere, meta = (DisplayName = "技能系统组件"))
	TObjectPtr<UAuraAbilitySystemComponent> AbilitySystemComponent;
	// 属性集 —— 存储玩家所有 GameplayAttribute（生命值、魔力值等）
	UPROPERTY(VisibleAnywhere, meta = (DisplayName = "属性集"))
	TObjectPtr<UAuraAttributeSet> AttributeSet;
	
	UPROPERTY(VisibleAnywhere, ReplicatedUsing= OnRep_PlayerLevel)
	int32 PlayerLevel = 1;

	UPROPERTY(VisibleAnywhere, ReplicatedUsing= OnRep_XP)
	int32 XP = 0;
	
	UFUNCTION()
	void OnRep_PlayerLevel(const int32 OldPlayerLevel);
	
	UFUNCTION()
	void OnRep_XP(const int32 OldXP);
};