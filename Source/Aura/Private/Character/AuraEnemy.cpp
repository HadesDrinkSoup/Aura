// Study Game Ability System _Hades

#include "Character/AuraEnemy.h"

#include "AuraGamepalyTags.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "Aura/Aura.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "AI/AuraAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interface/PlayerInterface.h"
#include "Player/AuraPlayerController.h"
#include "Player/AuraPlayerState.h"
#include "UI/Widget/AuraUserWidget.h"
#include "UI/WidgetController/AuraWidgetController.h"
#include "UI/WidgetController/EnemyHealthBarWidgetController.h"

// -----------------------------------------------------------------------------
// 构造
// -----------------------------------------------------------------------------

AAuraEnemy::AAuraEnemy()
{
	// 角色胶囊体/网格体对 Visibility 与 Click 的响应已由基类 AAuraCharacterBase 构造函数统一设置
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
	
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	
	// 敌人自带 ASC/AttributeSet（玩家侧归 PlayerState 所有），创建后填入基类的缓存指针
	AbilitySystemComponent = CreateDefaultSubobject<UAuraAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	
	AttributeSet = CreateDefaultSubobject<UAuraAttributeSet>("AttributeSet");
	
	HealthBar = CreateDefaultSubobject<UWidgetComponent>("HealthBar");
	HealthBar->SetupAttachment(GetRootComponent());
}

/**
 * BeginPlay：服务器与客户端都会执行。
 * 直接调用 InitActorInfo，其中 InitAbilityActorInfo(this, this) 会按网络角色
 * 自行决定初始化 Owner/Avatar 的哪一侧，因此无需在这里判断 HasAuthority()。
 */
void AAuraEnemy::BeginPlay()
{
	Super::BeginPlay();
	
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
	
	InitActorInfo();
	
	// 监听是否被攻击命中
	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().Effects_HitReact, EGameplayTagEventType::NewOrRemoved).AddUObject(this,&AAuraEnemy::HitReactTagChanged); 
}

void AAuraEnemy::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (!HasAuthority()) return;
	AIController = Cast<AAuraAIController>(NewController);
	AIController->GetBlackboardComponent()->InitializeBlackboard(*BehaviorTree->GetBlackboardAsset());
	AIController->RunBehaviorTree(BehaviorTree);
	AIController->GetBlackboardComponent()->SetValueAsBool(FName("HitReacting"), bHitReacting);
	AIController->GetBlackboardComponent()->SetValueAsBool(FName("IsRangedAttack"), CharacterClass == ECharacterClass::Elementalist || CharacterClass == ECharacterClass::Ranger);
}

// -----------------------------------------------------------------------------
// IEnemyInterface 实现 —— 基于 Custom Depth + Stencil 的高亮
// -----------------------------------------------------------------------------

/**
 * 敌人在自身身上完成 GAS 初始化：
 *  1. InitAbilityActorInfo(this, this)：Owner 与 Avatar 都是敌人自己；
 *  2. InitDefaultAttributes()：按职业表应用初始属性 GE（非服务器会直接返回）；
 *  3. InitHealthBar()：创建头顶血条控制器。
 * 最后一步依赖前两步——血条要读 ASC/AS，所以顺序不能调整。
 */
void AAuraEnemy::InitActorInfo()
{
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	InitDefaultAttributes();
	// 敌人同样需要授予默认技能：受击反应（GA_HitReact）挂在职业表的 CommonAbilities 上，
	// 不授予的话 PostGameplayEffectExecute 里的 TryActivateAbilitiesByTag 找不到任何可激活技能，
	// 受击蒙太奇不会播放（且 Effects.HitReact 标签也不会被加上，敌人不会停步）。
	// 授予动作内部有 HasAuthority 判断，客户端调用无副作用。
	AddCharacterAbilities();
	InitHealthBar();
}

void AAuraEnemy::InitHealthBar()
{
	if (!HealthBarControllerClass) return;

	UAuraUserWidget* AuraUserWidget = HealthBar ? Cast<UAuraUserWidget>(HealthBar->GetUserWidgetObject()) : nullptr;
	
	if (!AuraUserWidget) return;

	// 每个敌人持有独立的 Controller 实例，Outer 设为 this，生命周期随敌人
	HealthBarController = NewObject<UEnemyHealthBarWidgetController>(this, HealthBarControllerClass);

	// 敌人血条只用到自身的 ASC / AttributeSet；
	// PC / PS 仅用于填充参数结构体（无玩家时允许为空，此 Controller 不会访问它们）
	AAuraPlayerController* PC = GetWorld() ? Cast<AAuraPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
	AAuraPlayerState* PS = PC ? Cast<AAuraPlayerState>(PC->PlayerState) : nullptr;

	HealthBarController->SetWidgetControllerParams(FWidgetControllerParams(PC, PS, AbilitySystemComponent, AttributeSet));

	// 顺序：先设置参数 → 绑定 Widget → 绑定委托回调 → 广播初始值
	AuraUserWidget->SetWidgetController(Cast<UObject>(HealthBarController));
	HealthBarController->BindCallbacksToDependencies();
	HealthBarController->BroadCastInitialValues();

	// 兜底：无论初始值何时就绪，未战斗时血条必须是隐藏的。
	AuraUserWidget->SetVisibility(ESlateVisibility::Hidden);
}

/**
 * 被 AuraPlayerController::UpdateCursorTarget() 在"光标刚移入该敌人"时调用一次。
 * 角色本体与武器分开设置：Weapon 是独立的骨骼网格组件，不跟随 GetMesh 的渲染开关。
 * 模板值（Stencil）只需在开启时写入，关闭时不必重置——后处理材质只在 CustomDepth 开启时采样。
 */
void AAuraEnemy::HighlightActor()
{
	// 开启 Custom Depth 渲染，写入红色模板值，供后处理描边材质读取
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);

	// 武器组件同步高亮，确保与角色主体视觉一致
	Weapon->SetRenderCustomDepth(true);
	Weapon->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
}

/**
 * 光标移出该敌人时调用，与 HighlightActor 成对；
 * 若这里漏关，敌人会一直保持描边（高亮残留）。
 */
void AAuraEnemy::UnHighlightActor()
{
	// 关闭 Custom Depth 渲染即可移除描边 —— 模板值无需重置
	GetMesh()->SetRenderCustomDepth(false);
	Weapon->SetRenderCustomDepth(false);
}

void AAuraEnemy::Death_Implementation()
{
	SetLifeSpan(LifeSpan);
	if (AIController)
	{
		AIController->GetBlackboardComponent()->SetValueAsBool(FName("IsDead"), true);
	}
	Super::Death_Implementation();
}

void AAuraEnemy::RecordDamageContribution_Implementation(APlayerState* InPlayerState, const float Damage)
{
	if (!HasAuthority() || bDamageContributorXPRewarded) return;
	
	if (!IsValid(InPlayerState) || !FMath::IsFinite(Damage) || Damage <= 0.f) return;
	FDamageRecord& DamageRecord = DamageByPlayer.FindOrAdd(InPlayerState);
	DamageRecord.TotalDamage += Damage;
	DamageRecord.LastDamageTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

void AAuraEnemy::RewardDamageContributors_Implementation(const int32 XPReward)
{
	if (!HasAuthority() || bDamageContributorXPRewarded) return;
	bDamageContributorXPRewarded = true;

	if (XPReward <= 0)
	{
		DamageByPlayer.Reset();
		return;
	}
	
	const float NowTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	// 1. 过滤：只保留"在时间窗口内造成过伤害"的玩家
	TArray<APlayerState*> EligiblePlayer;
	EligiblePlayer.Reserve(DamageByPlayer.Num());
	
	for (const TTuple Pair : DamageByPlayer)
	{
		APlayerState* PS = Pair.Key.Get();
		if (!IsValid(PS) && Pair.Value.TotalDamage <= 0.f && NowTime - Pair.Value.LastDamageTime > XPDamageWindowSeconds) continue;
		EligiblePlayer.Add(PS);
	}
	
	const int32 PlayerCount = EligiblePlayer.Num();
	if(PlayerCount > 0)
	{
		//2. 根据人数放大经验总池，再按人数递减分摊 PerPlayer = XPReward * (1 + g*(N-1)) / (1 + d*(N-1))
		const float Growth = 1.f + XPGrowthPerPlayer * (PlayerCount - 1);
		const float Diminish = 1.f + XPDiminishing * (PlayerCount - 1);
		//3. 经验发放
		const int32 PerPlayerXP = XPReward * Growth / Diminish;
		const FGameplayTag XPEventTag = FAuraGameplayTags::Get().Attributes_Meta_IncomingXP;
		for (const APlayerState* PS : EligiblePlayer)
		{
			APawn* PlayerPawn = PS->GetPawn();
			if (!PlayerPawn || !PlayerPawn->Implements<UPlayerInterface>()) continue;
			FGameplayEventData PayloadData;
			PayloadData.EventTag = XPEventTag;
			PayloadData.EventMagnitude = PerPlayerXP;
			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(PlayerPawn, XPEventTag, PayloadData);
		}
	}
	DamageByPlayer.Reset();
}

void AAuraEnemy::HitReactTagChanged(const FGameplayTag CallbackTag, const int32 NewCount)
{
	bHitReacting = NewCount > 0;
	GetCharacterMovement()->MaxWalkSpeed = bHitReacting ? 0.f : BaseWalkSpeed;
	if (AIController && AIController->GetBlackboardComponent())
	{
		AIController->GetBlackboardComponent()->SetValueAsBool(FName("HitReacting"), bHitReacting);
	}
}
