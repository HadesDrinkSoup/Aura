// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_BlueprintBase.h"
#include "GameplayTagContainer.h"
#include "BTService_SyncAttackState.generated.h"

class AAIController;
class UAbilitySystemComponent;
/**
 * 
 */
UCLASS()
class AURA_API UBTService_SyncAttackState : public UBTService_BlueprintBase
{
	GENERATED_BODY()
public:
	UBTService_SyncAttackState();

protected:
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	/** 写 IsRangedAttack（Bool 键） */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector IsRangedAttackSelector;

	/** 写 CurrentAbilityTag（Name 键），仅用于调试/展示 */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector CurrentAbilityTagSelector;

	UPROPERTY(EditAnywhere, Category = "Attack")
	FGameplayTag MeleeAttackTag;

	UPROPERTY(EditAnywhere, Category = "Attack")
	FGameplayTag RangedAttackTag;

private:
	void SyncAttackState(UBehaviorTreeComponent& OwnerComp) const;
	static UAbilitySystemComponent* ResolveASC(const AAIController* InController);
	
};
