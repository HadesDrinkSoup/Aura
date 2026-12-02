// Study Game Ability System _Hades


#include "AbilitySystem/Abilities/AuraSummonAbility.h"

/**
 * 计算所有召唤物的生成位置：扇形按角度均分射线 + 每条射线上随机取半径。
 */
TArray<FVector> UAuraSummonAbility::GetSpawnLocations() const
{
	TArray<FVector> SpawnLocations;
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar || NumMinions <= 0)
	{
		return SpawnLocations;
	}

	// 预分配容量，避免循环中多次扩容。
	SpawnLocations.Reserve(NumMinions);
	
	const FVector Origin = Avatar->GetActorLocation();
	const FVector Forward = Avatar->GetActorForwardVector();
	const FVector Right = Avatar->GetActorRightVector();
	
	const float AngleRad = FMath::DegreesToRadians(FMath::Clamp(Angle, 0.f, 180.f));
	
	const float RadiusMin = FMath::Max(0.f, FMath::Min(InnerRadius, OuterRadius));
	const float RadiusMax = FMath::Max(RadiusMin, FMath::Max(InnerRadius, OuterRadius));
	
	const float RayStepRad = (2.f * AngleRad) / static_cast<float>(NumMinions);
	
	for (int32 i = 0; i < NumMinions; ++i)
	{
		const float RayAngleRad = -AngleRad + RayStepRad * (static_cast<float>(i) + 0.5f);
		
		const FVector RayDirection = Forward * FMath::Cos(RayAngleRad) + Right * FMath::Sin(RayAngleRad);
		
		const float RandomRadius = FMath::FRandRange(RadiusMin, RadiusMax);
		FVector SpawnLocation = Origin + RayDirection * RandomRadius;

		FHitResult HitResult;
		GetWorld()->LineTraceSingleByChannel(HitResult, SpawnLocation + FVector(0.f, 0.f, 1000.f), SpawnLocation + FVector(0.f, 0.f, -2000.f),ECC_Visibility);
		if (HitResult.bBlockingHit)
		{
			SpawnLocation = HitResult.ImpactPoint;
		}
		SpawnLocations.Add(SpawnLocation);
	}

	return SpawnLocations;
}
