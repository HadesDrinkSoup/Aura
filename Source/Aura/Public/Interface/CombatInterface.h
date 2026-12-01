// Study Game Ability System _Hades
//
// 战斗接口：为"对象可以被战斗系统统一处理"提供一份契约。
// 凡参与战斗结算的对象（玩家角色、敌人等）都实现本接口，技能、MMC、UI 等模块
// 只需 Cast<ICombatInterface> 即可拿到等级与武器位置，而不必依赖 AuraCharacter /
// AuraEnemy 这些具体类型，从而避免上层代码与具体职业耦合。

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "CombatInterface.generated.h"

class UNiagaraSystem;

UENUM(BlueprintType)
enum class EAttackType : uint8 {
	Ranged UMETA(DisplayName = "远程"),
	Melee UMETA(DisplayName = "近战"),
};

USTRUCT(BlueprintType)
struct FAttackMontageData
{
	GENERATED_BODY()
	
	/** 攻击动画蒙太奇 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "蒙太奇动画"))
	TObjectPtr<UAnimMontage> Montage = nullptr;
	
	/** 蒙太奇事件标签 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "蒙太奇动画标签"))
	FGameplayTag MontageTag = FGameplayTag();
	
	/** 攻击方式 */
	UPROPERTY(EditDefaultsOnly, meta = (DisplayName = "攻击方式"))
	EAttackType AttackType = EAttackType::Melee;
	
	/** 远程 */
	UPROPERTY(EditDefaultsOnly, meta = (DisplayName="远程插槽", EditCondition = "AttackType == EAttackType::Ranged", EditConditionHides))
	TArray<FName> SocketNames;
	
	/** 近战 */
	UPROPERTY(EditDefaultsOnly, meta = (DisplayName="近战检测起点插槽", EditCondition = "AttackType == EAttackType::Melee", EditConditionHides))
	FName BeginSocket;
	UPROPERTY(EditDefaultsOnly, meta = (DisplayName="近战检测终点插槽", EditCondition = "AttackType == EAttackType::Melee", EditConditionHides))
	FName EndSocket;
	
	/** 主要用于近战攻击，远程攻击音效请在生成的发射物类设置 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName="命中音效", EditCondition = "AttackType == EAttackType::Melee", EditConditionHides))
	TObjectPtr<USoundBase> ImpactSound = nullptr;
};

UINTERFACE(MinimalAPI, BlueprintType)
class UCombatInterface : public UInterface
{
	GENERATED_BODY()
};


class AURA_API ICombatInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	int32 GetCharacterLevel() const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	AActor* GetAvatarActor();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TArray<FAttackMontageData> GetAttackMontagesData() const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	FAttackMontageData GetAttackMontageDataByMontageTag(const FGameplayTag& MontageTag) const;
	
	/**
	 * 按蒙太奇标签取"这一次攻击"用到的战斗插槽：
	 *  - 近战返回 {BeginSocket, EndSocket}，交给 AttackHitDetection 扫刀身；
	 *  - 远程返回 SocketNames，每个插槽生成一发投射物；
	 *  - 标签在 AttackMontagesData 里匹配不到时返回空数组，由调用方决定怎么降级。
	 * 注意：必须带标签，不能按数组下标取——同一角色可以有多套攻击（例如食尸鬼左右手各一段）。
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TArray<FName> GetCombatSocketsByMontageTag(const FGameplayTag& MontageTag) const;
	
	/** 让角色转向指定目标点；在蓝图中实现， */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdateFacingTarget(const FVector& TargetLocation);
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	UAnimMontage* GetHitReactMontage();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	UNiagaraSystem* GetBloodEffect() const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool IsDead() const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void Death();
};
