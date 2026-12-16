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

enum class ECharacterClass : uint8;
class UNiagaraSystem;

/**
 * 近战攻击蒙太奇数据。
 * 近战一次挥砍只需要一条刀身轨迹，因此只需要起止插槽，不需要"远程插槽"字段。
 * 角色身上用 MeleeAttackMontagesData 单独成组，与远程攻击互不干扰（不需要再配枚举区分）。
 */
USTRUCT(BlueprintType)
struct FMeleeAttackMontageData
{
	GENERATED_BODY()
	
	/** 攻击动画蒙太奇 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "蒙太奇动画"))
	TObjectPtr<UAnimMontage> Montage = nullptr;
	
	/** 蒙太奇事件标签 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "蒙太奇动画标签"))
	FGameplayTag MontageTag = FGameplayTag();
	
	/** 近战检测起点插槽（刀柄侧） */
	UPROPERTY(EditDefaultsOnly, meta = (DisplayName="近战检测起点插槽"))
	FName BeginSocket;
	
	/** 近战检测终点插槽（刀尖侧） */
	UPROPERTY(EditDefaultsOnly, meta = (DisplayName="近战检测终点插槽"))
	FName EndSocket;
	
	/** 命中音效；远程攻击的音效请在生成的发射物类设置 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName="命中音效"))
	TObjectPtr<USoundBase> ImpactSound = nullptr;
};

/**
 * 远程攻击蒙太奇数据。
 * 一次施法可以在多个插槽各生成一发投射物，因此只保留 SocketNames。
 */
USTRUCT(BlueprintType)
struct FRangedAttackMontageData
{
	GENERATED_BODY()
	
	/** 攻击动画蒙太奇 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "蒙太奇动画"))
	TObjectPtr<UAnimMontage> Montage = nullptr;
	
	/** 蒙太奇事件标签 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (DisplayName = "蒙太奇动画标签"))
	FGameplayTag MontageTag = FGameplayTag();
	
	/** 远程生成插槽：每个插槽各生成一发投射物 */
	UPROPERTY(EditDefaultsOnly, meta = (DisplayName="远程插槽"))
	TArray<FName> SocketNames;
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
	
	/** 获取近战攻击动画蒙太奇（角色只配置了远程攻击时返回空数组） */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TArray<FMeleeAttackMontageData> GetMeleeAttackMontagesData() const;
	
	/** 获取远程攻击动画蒙太奇（角色只配置了近战攻击时返回空数组） */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TArray<FRangedAttackMontageData> GetRangedAttackMontagesData() const;
	
	/** 按蒙太奇标签取近战攻击数据；标签匹配不到时返回默认结构体 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	FMeleeAttackMontageData GetMeleeAttackMontageDataByMontageTag(const FGameplayTag& MontageTag) const;
	
	/** 按蒙太奇标签取"这一次攻击"用到的战斗插槽*/
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TArray<FName> GetCombatSocketsByMontageTag(const FGameplayTag& MontageTag) const;
	
	/** 获取下属数量 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	int32 GetMinionsCount() const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void AddMinionsCount(int32 Num = 1);
	
	/** 获取受击动画蒙太奇 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	UAnimMontage* GetHitReactMontage();
	
	/** 获取受伤时的血液效果 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	UNiagaraSystem* GetBloodEffect() const;
	
	/** 让角色转向指定目标点；在蓝图中实现， */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdateFacingTarget(const FVector& TargetLocation);
	
	/** 是否死亡 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool IsDead() const;
	
	/** 死亡 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void Death();
	
	/** 获取角色类别 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	ECharacterClass GetCharacterClass() const;
};
