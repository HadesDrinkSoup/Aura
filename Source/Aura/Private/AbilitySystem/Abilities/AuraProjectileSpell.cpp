// Study Game Ability System _Hades

#include "AbilitySystem/Abilities/AuraProjectileSpell.h"

#include "Actor/AuraProjectile.h"
#include "Interface/CombatInterface.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "Aura/Aura.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"

void UAuraProjectileSpell::SpawnProjectile(const FVector& ProjectileTargetLocation, const bool bOverridePitch, const float Pitch)
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	
	if (!AvatarActor || !AvatarActor->HasAuthority()) return;

	if (!ProjectileClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: ProjectileClass 未设置，无法生成投射物"), *GetName());
		return;
	}
	
	if (!AvatarActor->Implements<UCombatInterface>())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 施法者未实现 ICombatInterface，无法获取技能插槽位置"), *GetName());
		return;
	}
	
	TArray<FName> CombatSockets;
	const TArray<FRangedAttackMontageData> RangedAttackMontages = ICombatInterface::Execute_GetRangedAttackMontagesData(AvatarActor);
	if (RangedAttackMontages.Num() > 0)
	{
		CombatSockets = RangedAttackMontages[0].SocketNames;
	}
	TArray<USkeletalMeshComponent*> Meshes;
	AvatarActor->GetComponents<USkeletalMeshComponent>(Meshes);

	// 角色到瞄准点之间若隔着实体，就把落点收回到阻挡物表面。
	// 理由：淡出的墙只是"视觉透明"（材质按相机距离溶解），碰撞依然是实心的；
	// 光标射线跳过淡出物后，瞄准点会落在墙后，直接按该点发射就会穿墙。
	// 这里用"角色位置 → 瞄准点"的 Click 射线做最终裁决，与玩家看到的"站在墙这边"一致。
	const FVector AvatarLocation = AvatarActor->GetActorLocation();
	FVector TargetLocation = ProjectileTargetLocation;
	FHitResult AimBlockingHit;
	FCollisionQueryParams AimParams(SCENE_QUERY_STAT(AuraProjectileAimLineOfSight), false);
	AimParams.AddIgnoredActor(AvatarActor);
	if (const AActor* OwningActor = GetOwningActorFromActorInfo())
	{
		AimParams.AddIgnoredActor(OwningActor);
	}
	const bool bAimBlocked = GetWorld()->LineTraceSingleByChannel(
		AimBlockingHit, AvatarLocation, ProjectileTargetLocation, ECC_Click, AimParams);
	if (bAimBlocked)
	{
		TargetLocation = AimBlockingHit.ImpactPoint;
	}

	if (bAimBlocked && FVector::DistSquared(AvatarLocation, TargetLocation) < 1.f)
	{
		// 退化情况：阻挡面正好贴在角色身上，方向无从计算，退回角色正前方
		TargetLocation = AvatarLocation + AvatarActor->GetActorForwardVector() * 100.f;
	}

	// 贴墙开火时武器插槽可能已经越过阻挡面（甚至落在墙后），必须把出生点收回来，
	// 否则投射物一开始就在墙的另一侧，看起来就是"穿墙"。
	const FVector AimDirection = (TargetLocation - AvatarLocation).GetSafeNormal();
	const float BlockerDistance = bAimBlocked ? FVector::Dist(AvatarLocation, TargetLocation) : 0.f;

	for (const FName& Socket : CombatSockets)
	{
		FVector SpawnLocation = FVector::ZeroVector;
		for (const USkeletalMeshComponent* Mesh : Meshes)
		{
			if (IsValid(Mesh) && Mesh->DoesSocketExist(Socket))
			{
				SpawnLocation = Mesh->GetSocketLocation(Socket);
				break;
			}
		}

		if (bAimBlocked)
		{
			const float MuzzleAdvance = FVector::DotProduct(SpawnLocation - AvatarLocation, AimDirection);
			if (MuzzleAdvance > BlockerDistance - 40.f)
			{
				SpawnLocation = AvatarLocation + AimDirection * FMath::Max(10.f, BlockerDistance - 100.f);
			}
		}
		
		FRotator SpawnRotation = (TargetLocation - SpawnLocation).Rotation();
		if (bOverridePitch)
		{
			SpawnRotation.Pitch = Pitch;
		}
		
		FTransform SpawnTransform;
		SpawnTransform.SetLocation(SpawnLocation);
		SpawnTransform.SetRotation(SpawnRotation.Quaternion());
		
		// 用 Deferred 生成而不是普通 SpawnActor：投射物在 BeginPlay 里就绑定了 Overlap 回调，
		// 一旦命中就要 Apply DamageEffectSpecHandle；延迟生成让我们能在 BeginPlay 之前把该句柄写好，
		// 避免"刚生成就撞到东西、句柄还是空"的窗口期。
		// Owner 传 GetOwningActorFromActorInfo()（玩家技能下是 AAuraPlayerState，不是角色本体）。
		// 刻意不忽略施法者角色：攻击允许命中自己（例如范围伤害/自伤），是否结算由技能与 GE 决定；
		// Instigator 形参按惯例传 Pawn（玩家技能下为 nullptr）。
		// AlwaysSpawn：出生点与角色碰撞体重叠，默认的碰撞处理会拒绝生成或把位置挪开。
		AAuraProjectile* Projectile = GetWorld()->SpawnActorDeferred<AAuraProjectile>(
			ProjectileClass, 
			SpawnTransform, 
			GetOwningActorFromActorInfo(), 
			Cast<APawn>(GetOwningActorFromActorInfo()),
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		if (!IsValid(Projectile)) return;

		// 获取施法者的能力组件
		const UAbilitySystemComponent* SourceASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetAvatarActorFromActorInfo());
		FGameplayEffectContextHandle EffectContextHandle = SourceASC->MakeEffectContext();
		EffectContextHandle.SetAbility(this);
		EffectContextHandle.AddSourceObject(Projectile);
		TArray<TWeakObjectPtr<AActor>> Actors;
		Actors.Add(Projectile);
		EffectContextHandle.AddActors(Actors);
		FHitResult HitResult;
		HitResult.Location = TargetLocation;
		EffectContextHandle.AddHitResult(HitResult);

		// 把"这一击是什么伤害"写进效果上下文，随 Spec 一起走：投射物真正命中时能力可能已经结束，
		if (ElementType.IsValid())
		{
			UAuraAbilitySystemLibrary::SetElementType(EffectContextHandle, ElementType);
		}
		
		const int32 AbilityLevel = GetCharacterLevel();

		// 创建伤害效果的 Spec
		const FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffectClass, AbilityLevel, EffectContextHandle);
		// 根据伤害加成类型添加不同的浮点值
		for (TTuple<FGameplayTag, FScalableFloat>& Pair : BonusTypes)
		{
			const float ScaledDamage = Pair.Value.GetValueAtLevel(AbilityLevel);
			// 向一个已经创建的 FGameplayEffectSpec（效果规格）中“写入”一个与 GameplayTag 绑定的浮点数值
			UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(SpecHandle, Pair.Key, ScaledDamage);
			
		}

		Projectile->DamageEffectSpecHandle = SpecHandle;
		
		// FinishSpawning 才真正把 Actor 放进世界并跑 BeginPlay；上面赋的 SpecHandle 已经就位。
		Projectile->FinishSpawning(SpawnTransform);
	}
}