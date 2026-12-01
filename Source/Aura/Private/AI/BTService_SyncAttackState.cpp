// Study Game Ability System _Hades


#include "AI/BTService_SyncAttackState.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTService_SyncAttackState::UBTService_SyncAttackState()
{
	NodeName = TEXT("Sync Attack State");
	bNotifyBecomeRelevant = true;
	bNotifyTick = true;

	// 轮询频率：技能切换的感知延迟上限就是 Interval
	Interval = 0.2f;
	RandomDeviation = 0.05f;
}

void UBTService_SyncAttackState::OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::OnBecomeRelevant(OwnerComp, NodeMemory);
	// 挂上就同步一次，避免第一帧拿到默认值 false
	SyncAttackState(OwnerComp);
}

void UBTService_SyncAttackState::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	SyncAttackState(OwnerComp);
}

void UBTService_SyncAttackState::SyncAttackState(UBehaviorTreeComponent& OwnerComp) const
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (!Pawn)
	{
		return; // 死亡/未 Possess 时保留旧值，由 IsDead 装饰器兜底
	}

	const UAbilitySystemComponent* ASC = ResolveASC(Controller);
	if (!ASC)
	{
		return;
	}

	const bool bMeleeActive  = MeleeAttackTag.IsValid() && ASC->HasMatchingGameplayTag(MeleeAttackTag);
	const bool bRangedActive = RangedAttackTag.IsValid() && ASC->HasMatchingGameplayTag(RangedAttackTag);

	// 两个同时存在时的优先级：贴脸优先近战；想反过来就改这一行
	const bool bIsRanged = bRangedActive && !bMeleeActive;

	if (UBlackboardComponent* BlackboardComponent = OwnerComp.GetBlackboardComponent())
	{
		BlackboardComponent->SetValueAsBool(IsRangedAttackSelector.SelectedKeyName, bIsRanged);

		if (bMeleeActive)
		{
			BlackboardComponent->SetValueAsName(CurrentAbilityTagSelector.SelectedKeyName, MeleeAttackTag.GetTagName());
		}
		else if (bRangedActive)
		{
			BlackboardComponent->SetValueAsName(CurrentAbilityTagSelector.SelectedKeyName, RangedAttackTag.GetTagName());
		}
		else
		{
			BlackboardComponent->ClearValue(CurrentAbilityTagSelector.SelectedKeyName);
		}
	}
}

UAbilitySystemComponent* UBTService_SyncAttackState::ResolveASC(const AAIController* InController)
{
	if (!InController)
	{
		return nullptr;
	}
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InController->GetPawn());
}