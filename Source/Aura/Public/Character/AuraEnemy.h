// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "Character/AuraCharacterBase.h"
#include "Interface/EnemyInterface.h"
#include "AuraEnemy.generated.h"

class UBehaviorTree;
class AAuraAIController;
class UEnemyHealthBarWidgetController;
class UWidgetComponent;
class APlayerState;

// 每个贡献者的伤害记录：用于时效性过滤
struct FDamageRecord
{
	float TotalDamage = 0.f;
	float LastDamageTime = 0.f; // GetTimeSeconds() 时间戳
};

UCLASS()
class AURA_API AAuraEnemy : public AAuraCharacterBase, public IEnemyInterface
{
	GENERATED_BODY()
public:
	AAuraEnemy();

	/** BeginPlay 中只做 ActorInfo 初始化；服务器与客户端都会进入，InitAbilityActorInfo 自身区分职责 */
	virtual void BeginPlay() override;
	
	virtual void PossessedBy(AController* NewController) override;
	
	/** 开启 CustomDepth 渲染，设置 Stencil 值为 CUSTOM_DEPTH_RED 以触发红色描边后处理 */
	virtual void HighlightActor() override;

	/** 关闭 CustomDepth 渲染，移除描边效果 */
	virtual void UnHighlightActor() override;
	
	virtual void SetCombatTaget_Implementation(AActor* InCombatActor) override {CombatTarget = InCombatActor;}
	
	virtual AActor* GetCombatTaget_Implementation() const override {return CombatTarget;}
	
	/** 敌人等级直接取编辑器里配置的 Level（不依赖 PlayerState） */
	virtual int32 GetCharacterLevel_Implementation() const override {return Level;}
	
	virtual void Death_Implementation() override;

	virtual void RecordDamageContribution_Implementation(APlayerState* InPlayerState, float Damage) override;

	virtual void RewardDamageContributors_Implementation(int32 XPReward) override;
	
	void HitReactTagChanged(const FGameplayTag CallbackTag, int32 NewCount);
	
	UPROPERTY(BlueprintReadOnly, Category = "Aura|Enemy|Combat")
	bool bHitReacting = false;
	
protected:
	/**
	 * 敌人侧的 GAS 初始化：ASC 与 AttributeSet 都在本对象上，
	 * 因此 OwnerActor 与 AvatarActor 都是 this；随后加载默认属性并创建血条。
	 * 没有幂等标志：只由 BeginPlay 调用一次。
	 */
	virtual void InitActorInfo() override;
	
	/** 创建并初始化敌人血条的 WidgetController（每个敌人生成一个独立实例） */
	virtual void InitHealthBar();
	
	/** 敌人等级：参与 GE 等级与 MMC 等级系数，不同敌人直接在 BP 里改 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aura|Enemy|Defaults", meta = (DisplayName = "敌人等级"))
	int32 Level = 1;
	
	/** 基础移动速度 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Enemy|Defaults", meta = (DisplayName = "基础行走速度"))
	float BaseWalkSpeed = 250.f;
	
	/** 死亡后的存在时间 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Enemy|Defaults", meta = (DisplayName = "死亡后存活时间"))
	float LifeSpan = 5.f;
	
	/** 有效伤害时间窗口：最后一次造成伤害超过该秒数，结算时不计入 */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Enemy|XP", meta = (ClampMin = "0.0", DisplayName = "有效伤害时间"))
	float XPDamageWindowSeconds = 20.f;

	/** 人数放大系数 g：每多一名贡献者，总经验池增加的比例（"先翻倍"） */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Enemy|XP", meta = (ClampMin = "0.0", DisplayName = "经验放大系数"))
	float XPGrowthPerPlayer = 0.5f;

	/** 人数递减系数 d：每多一名贡献者，每人分得的衰减（"再递减"）
	 *  必须 d > g 才能得到"每人随人数递减"的曲线 */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Enemy|XP", meta = (ClampMin = "0.0", DisplayName = "经验递减系数"))
	float XPDiminishing = 1.f;
	
	/** 头顶血条的 WidgetComponent；构造时挂到根组件上，由蓝图指定 WidgetClass 与显示参数 */
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UWidgetComponent> HealthBar;
	
	/** 血条控制器类（TSubclassOf 是"类"不是实例，运行时需 NewObject 才能拿到对象） */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Enemy|Defaults", meta = (DisplayName = "血条控制器类"))
	TSubclassOf<UEnemyHealthBarWidgetController> HealthBarControllerClass;
	
	/** 本敌人血条的 WidgetController 实例（缓存引用防止被 GC 回收） */
	UPROPERTY()
	TObjectPtr<UEnemyHealthBarWidgetController> HealthBarController;
	
	UPROPERTY(BlueprintReadWrite, Category = "Aura|Combat", meta=(DisplayName = "战斗目标"))
	TObjectPtr<AActor> CombatTarget;
	
	UPROPERTY()
	TObjectPtr<AAuraAIController> AIController;
	
	UPROPERTY(EditDefaultsOnly, Category="Aura|AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	/** 按 PlayerState 累计对本敌人造成的有效伤害；用 PlayerState 以便重生后仍认同一玩家 */
	TMap<TWeakObjectPtr<APlayerState>, FDamageRecord> DamageByPlayer;

	/** 防止对同一敌人造成两次周期性伤害或重复回调 */
	bool bDamageContributorXPRewarded = false;
};
