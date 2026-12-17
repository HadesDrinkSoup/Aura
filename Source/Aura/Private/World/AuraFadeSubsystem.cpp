// Study Game Ability System _Hades

#include "World/AuraFadeSubsystem.h"

#include "Aura/AuraLog.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

const FName UAuraFadeSubsystem::FadeDistanceParameterName = TEXT("DistanceFromCamera");

UAuraFadeSubsystem* UAuraFadeSubsystem::Get(const UWorld* World)
{
	return World ? World->GetSubsystem<UAuraFadeSubsystem>() : nullptr;
}

bool UAuraFadeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// 只需要 Game 与 PIE 世界：编辑器里的预览/蓝图世界没有玩家，也不需要点击判定
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAuraFadeSubsystem::Deinitialize()
{
	FadeDistances.Reset();
	LastRefreshTime = -FLT_MAX;
	LastLoggedCount = -1;

	Super::Deinitialize();
}

void UAuraFadeSubsystem::RefreshCandidates() const
{
	const UWorld* World = GetWorld();
	if (!World) return;

	// 低频刷新即可：关卡几何是静态的，间隔到了才重新扫描，避免每帧遍历全场 Actor
	const float Now = World->GetTimeSeconds();
	if (Now - LastRefreshTime < RefreshInterval) return;
	LastRefreshTime = Now;

	FadeDistances.Reset();

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		const AActor* Actor = *It;
		if (!IsValid(Actor)) continue;

		TArray<UPrimitiveComponent*> Components;
		Actor->GetComponents(Components);

		for (UPrimitiveComponent* Component : Components)
		{
			if (!IsValid(Component)) continue;

			// 逐个材质找淡出距离参数：同一组件挂多份材质时取最近（最小）的那个，
			// 保证"有任何一块变透明"就算淡出，点击可以穿过去
			float BestDistance = -1.f;
			for (int32 MaterialIndex = 0; MaterialIndex < Component->GetNumMaterials(); ++MaterialIndex)
			{
				const UMaterialInterface* Material = Component->GetMaterial(MaterialIndex);
				if (!IsValid(Material)) continue;

				float Distance = -1.f;
				const FMemoryImageMaterialParameterInfo ParameterInfo(FadeDistanceParameterName);
				if (Material->GetScalarParameterValue(ParameterInfo, Distance) && Distance > 0.f)
				{
					BestDistance = (BestDistance < 0.f) ? Distance : FMath::Min(BestDistance, Distance);
				}
				// 参数没暴露到实例上（例如只存在于材质函数内部）时的兜底：
				// 默认不启用，避免把其它 Masked 材质（植被、特效）误判成淡出物
				else if (bTreatMaskedAsFadeable && Material->GetBlendMode() == BLEND_Masked)
				{
					BestDistance = (BestDistance < 0.f) ? FallbackFadeDistance : FMath::Min(BestDistance, FallbackFadeDistance);
				}
			}

			if (BestDistance > 0.f)
			{
				// 距离缩放 + 余量在这里一次算好，查询时只做一次距离比较
				FadeDistances.Add(Component, BestDistance * DistanceScale + ExtraMargin);
			}
		}
	}

	// 只在数量变化时打一条日志（换图/动态加载墙时才会变），正常游玩不会刷屏
	if (FadeDistances.Num() != LastLoggedCount)
	{
		LastLoggedCount = FadeDistances.Num();
		UE_LOG(AuraLog, Log, TEXT("[AuraFade] 淡出物 %d 个（材质参数 %s，缩放 %.2f，余量 %.1f）"),
			FadeDistances.Num(), *FadeDistanceParameterName.ToString(), DistanceScale, ExtraMargin);
	}
}

float UAuraFadeSubsystem::GetFadeDistance(const UPrimitiveComponent* Component) const
{
	if (!bEnabled || !IsValid(Component)) return -1.f;

	RefreshCandidates();

	const float* Distance = FadeDistances.Find(Component);
	return Distance ? *Distance : -1.f;
}

bool UAuraFadeSubsystem::IsFadedAt(const UPrimitiveComponent* Component, const FVector& WorldPoint, const FVector& ViewLocation) const
{
	const float FadeDistance = GetFadeDistance(Component);
	if (FadeDistance < 0.f) return false;

	// 与材质里的规则一致：像素到相机的距离小于淡出距离时，该像素已经在溶解（透明）。
	// 这里用命中点而不是组件中心/包围盒，所以半面墙淡出时，只有真正透明的那一段能点穿。
	return FVector::Dist(WorldPoint, ViewLocation) < FadeDistance;
}
