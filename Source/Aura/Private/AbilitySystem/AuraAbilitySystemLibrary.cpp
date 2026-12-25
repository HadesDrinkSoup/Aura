// Study Game Ability System _Hades

/**
 * @file AuraAbilitySystemLibrary.cpp
 * @brief 全局查询库实现：职业配置表的取用，以及本地玩家的 UI WidgetController 获取。
 *
 * 要点：
 *  - 这些函数都是「查一下、返回指针」，不改任何状态，因此不需要复制、不需要广播，也没有服务器限制；
 *  - 配置类函数的数据源是 AAuraGameModeBase：职业表挂在 GameMode 的 BP 默认值上。
 *    因此**只在服务器有效**——`UGameplayStatics::GetGameMode` 在客户端返回 nullptr（见各函数注释）；
 *  - UI 类函数的链路是「0 号 PC → HUD → 组装 FWidgetControllerParams → HUD 的懒加载单例」，
 *    只在有本地玩家的端有效，专用服务器上返回 nullptr；
 *    例外是 GetElementHealthBarController：敌人血条 Controller 不挂在 HUD 上，
 *    而是每个敌人自己持有，所以它走「血条 Widget 自己 → 它的 WidgetController」；
 *    只有在别的对象里调用时才退回「0 号 PC → 光标目标敌人 → 敌人身上的实例」；
 *  - 战斗查询类（GetLiveCharactersWithinRadius）是唯一的非 BlueprintPure 函数：
 *    它做一次球形重叠查询并把结果写进输出数组，不改游戏状态，同样没有服务器限制。
 */

#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AbilitySystem/Data/LevelUpInfoRow.h"
#include "Aura/AuraLog.h"
#include "AuraGameplayEffectContext.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "AbilitySystem/Data/CharacterClassInfo.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Game/AuraGameModeBase.h"
#include "Interface/CombatInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Player/AuraPlayerController.h"
#include "Player/AuraPlayerState.h"
#include "UI/HUD/AuraHUD.h"
#include "UI/Widget/AuraUserWidget.h"
#include "UI/WidgetController/EnemyHealthBarWidgetController.h"
#include "UI/WidgetController/AuraWidgetController.h"


bool UAuraAbilitySystemLibrary::MakeWidgetControllerParams(const UObject* WorldContextObject, FWidgetControllerParams& OutWidgetControllerParams, AAuraHUD*& OutHUD)
{
	if (AAuraPlayerController* PC = Cast<AAuraPlayerController>(UGameplayStatics::GetPlayerController(WorldContextObject, 0)))
	{
		OutHUD = Cast<AAuraHUD>(PC->GetHUD());
		// 玩家角色的 ASC/AS 挂在 PlayerState 上（跨死亡保留），Widget 要监听的就是这份数据
		AAuraPlayerState* PS = PC->GetPlayerState<AAuraPlayerState>();
		UAuraAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent();
		UAuraAttributeSet* AS = PS->GetAttributeSet();
		
		OutWidgetControllerParams.AuraPlayerController = PC;
		OutWidgetControllerParams.AuraPlayerState = PS;
		OutWidgetControllerParams.AuraAbilitySystemComponent = ASC;
		OutWidgetControllerParams.AuraAttributeSet = AS;
		return true;
	}
	return false;
}

/**
 * 取本地 0 号玩家主 HUD 的 WidgetController（血球/蓝球/技能图标的数据源）。
 *
 * 逐层"能取到就继续、取不到就 nullptr"：
 *   1. 0 号 PlayerController 且必须是 AAuraPlayerController（HUD 类挂在 PC 上，别的 PC 子类没有 AAuraHUD）；
 *   2. PC->GetHUD() 必须是 AAuraHUD（BP_AuraHUD 派生，持有 Controller 缓存与各 Widget 类）；
 *   3. 用 PlayerState 的 ASC/AS 组装 FWidgetControllerParams，交给 HUD 的懒加载取 Controller。
 *
 * 只在有本地玩家的端有效：专用服务器没有 PlayerController/HUD，必然返回 nullptr；
 * 客户端每个本地玩家各自持有自己的 HUD 与 Controller（由 HUD 缓存），所以这里固定取索引 0。
 * 注意 PS 没有判空：PC 存在但 PlayerState 尚未复制下来（刚连接、关卡切换中）时会解引用空指针，
 * 调用方应确保在 HUD 完成 InitOverlay 之后再调用。
 */
UOverlayWidgetController* UAuraAbilitySystemLibrary::GetOverlayWidgetController(const UObject* WorldContextObject)
{
	FWidgetControllerParams WidgetControllerParams;
	AAuraHUD* HUD = nullptr; 
	if (MakeWidgetControllerParams(WorldContextObject,WidgetControllerParams, HUD))
	{
		return HUD->GetOverlayWidgetController(WidgetControllerParams);
	}
	// 取不到 PC/HUD：非本地玩家端、或还未完成 HUD 初始化
	return nullptr;
}

/**
 * 取本地 0 号玩家的属性菜单 WidgetController。
 * 链路与 GetOverlayWidgetController 完全同构，只是改取 HUD 上的 AttributesMenuController。
 *
 * 该 Controller 在 Overlay 初始化阶段就已由 AAuraHUD::InitAttributesMenu 创建并绑定回调，
 * 因此这里命中的是缓存，正常情况下不会 NewObject；属性菜单的 Widget 本身反而是在按钮点击时才懒创建。
 * 失败分支与注意事项（PC/HUD 类型不符、专用服务器、PS 未就绪）见 GetOverlayWidgetController。
 */
UAttributesMenuController* UAuraAbilitySystemLibrary::GetAttributesMenuController(const UObject* WorldContextObject)
{
	// 与 Overlay 版共用同一套「PC → HUD → PlayerState 的 ASC/AS」查找
	FWidgetControllerParams WidgetControllerParams;
	AAuraHUD* HUD = nullptr; 
	if (MakeWidgetControllerParams(WorldContextObject,WidgetControllerParams, HUD))
	{
		return HUD->GetAttributesMenuController(WidgetControllerParams);
	}
	return nullptr;
}

UAbilitiesMenuController* UAuraAbilitySystemLibrary::GetAbilitiesMenuController(const UObject* WorldContextObject)
{
	FWidgetControllerParams WidgetControllerParams;
	AAuraHUD* HUD = nullptr; 
	if (MakeWidgetControllerParams(WorldContextObject, WidgetControllerParams, HUD))
	{
		// InitOverlay 时已创建并 SetWidgetControllerParams 过，重复调用只是把参数再刷一遍
		return HUD->GetAbilitiesMenuController(WidgetControllerParams);
	}
	// 同 Overlay 版：非本地端或无 Aura HUD 时返回 nullptr
	return nullptr;
}

UEnemyHealthBarWidgetController* UAuraAbilitySystemLibrary::GetEnemyHealthBarController(const UObject* WorldContextObject)
{
	if (const UAuraUserWidget* AuraWidget = Cast<UAuraUserWidget>(WorldContextObject))
	{
		return Cast<UEnemyHealthBarWidgetController>(AuraWidget->WidgetController);
	}
	return nullptr;
}

const UCharacterClassInfo* UAuraAbilitySystemLibrary::GetCharacterClassInfo(const UObject* WorldContextObject)
{
	// 客户端没有 GameMode，GetGameMode 会返回 nullptr，这里必须判空
	const AAuraGameModeBase* AuraGameMode = Cast<AAuraGameModeBase>(UGameplayStatics::GetGameMode(WorldContextObject));
	return AuraGameMode ? AuraGameMode->GetCharacterClassInfo() : nullptr;
}

const UAbilityInfo* UAuraAbilitySystemLibrary::GetAbilityInfo(const UObject* WorldContextObject)
{
	const AAuraGameModeBase* AuraGameMode = Cast<AAuraGameModeBase>(UGameplayStatics::GetGameMode(WorldContextObject));
	return AuraGameMode ? AuraGameMode->GetAbilityInfo() : nullptr;
}

/**
 * 遍历升级表：行名解析为等级数字，XP 达到该行 LevelUpRequirement 则至少是该等级。
 * 取满足条件的最大等级；无有效行或表未配置时保持 1 级。
 */
int32 UAuraAbilitySystemLibrary::FindLevelByXP(const UDataTable* LevelUpTable, const int32 XP)
{
	int32 Level = 1;
	if (!LevelUpTable || XP < 0)
	{
		return Level;
	}

	for (const FName& RowName : LevelUpTable->GetRowNames())
	{
		const FLevelUpInformation* Info = LevelUpTable->FindRow<FLevelUpInformation>(RowName, TEXT("FindLevelByXP"));
		if (!Info)
		{
			continue;
		}

		const int32 RowLevel = FCString::Atoi(*RowName.ToString());
		if (RowLevel >= 2 && XP >= Info->LevelUpRequirement)
		{
			Level = FMath::Max(Level, RowLevel);
		}
	}

	return Level;
}

int32 UAuraAbilitySystemLibrary::GetAttributePointReward(const UDataTable* LevelUpTable, const int32 Level)
{
	if (!LevelUpTable || Level < 2) return 0;
	const FLevelUpInformation* Row = LevelUpTable->FindRow<FLevelUpInformation>(FName(*FString::FromInt(Level)), TEXT("GetAttributePointReward"), false);
	if (!Row)
	{
		UE_LOG(AuraLog, Warning, TEXT("升级表缺少等级 %d 的AttributePointReward行，奖励按 0 处理"), Level);
		return 0;
	}
	return Row->AttributePointReward;
}

int32 UAuraAbilitySystemLibrary::GetSkillPointReward(const UDataTable* LevelUpTable, const int32 Level)
{
	if (!LevelUpTable || Level < 2) return 0;
	const FLevelUpInformation* Row = LevelUpTable->FindRow<FLevelUpInformation>(FName(*FString::FromInt(Level)), TEXT("GetSkillPointReward"), false);
	if (!Row)
	{
		UE_LOG(AuraLog, Warning, TEXT("升级表缺少等级 %d GetSkillPointReward，奖励按 0 处理"), Level);
		return 0;
	}
	return Row->SkillPointReward;
}

bool UAuraAbilitySystemLibrary::IsDodge(const FGameplayEffectContextHandle EffectContextHandle)
{
	if (const FAuraGameplayEffectContext* EffectContext = static_cast<const FAuraGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		return EffectContext->IsDodge();
	}
	return false;
}

bool UAuraAbilitySystemLibrary::IsCriticalHit(const FGameplayEffectContextHandle EffectContextHandle)
{
	if (const FAuraGameplayEffectContext* EffectContext = static_cast<const FAuraGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		return EffectContext->IsCriticalHit();
	}
	return false;
}

void UAuraAbilitySystemLibrary::SetIsDodge(FGameplayEffectContextHandle EffectContextHandle, const bool bIsDodge)
{
	if (FAuraGameplayEffectContext* EffectContext = static_cast<FAuraGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		EffectContext->SetIsDodge(bIsDodge);
	}
}

void UAuraAbilitySystemLibrary::SetIsCriticalHit(FGameplayEffectContextHandle EffectContextHandle, const bool bIsCritical)
{
	if (FAuraGameplayEffectContext* EffectContext = static_cast<FAuraGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		EffectContext->SetIsCriticalHit(bIsCritical);
	}
}

FGameplayTag UAuraAbilitySystemLibrary::GetDamageType(const FGameplayEffectContextHandle& EffectContextHandle)
{
	if (const FAuraGameplayEffectContext* EffectContext = static_cast<const FAuraGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		return EffectContext->GetDamageType();
	}
	return FGameplayTag();
}

void UAuraAbilitySystemLibrary::SetElementType(FGameplayEffectContextHandle EffectContextHandle, const FGameplayTag& InElementType)
{
	if (FAuraGameplayEffectContext* EffectContext = static_cast<FAuraGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		EffectContext->SetDamageType(InElementType);
	}
}

bool UAuraAbilitySystemLibrary::IsFriend(AActor* FirstActor, AActor* SecondActor)
{
	const bool bBothArePlayers = FirstActor->ActorHasTag(FName("Player")) && SecondActor->ActorHasTag(FName("Player"));
	const bool bBothAreEnemies = FirstActor->ActorHasTag(FName("Enemy")) && SecondActor->ActorHasTag(FName("Enemy"));
	const bool bFriends = bBothArePlayers || bBothAreEnemies;
	return bFriends;
}

int32 UAuraAbilitySystemLibrary::GetXPRewardByCharacterClassAndLevel(const UObject* WorldContextObject, const ECharacterClass CharacterClass, const int32 CharacterLevel)
{
	const UCharacterClassInfo* CharacterClassInfo = GetCharacterClassInfo(WorldContextObject);
	if (!CharacterClassInfo)
	{
		return 0;
	}

	const FCharacterClassDefaultInfo* ClassDefaults = CharacterClassInfo->FindCharacterClassInformation(CharacterClass);
	if (!ClassDefaults)
	{
		UE_LOG(AuraLog, Warning, TEXT("职业 %s 未配置在 CharacterClassInfo 中，经验奖励按 0 处理"), *UEnum::GetValueAsString(CharacterClass));
		return 0;
	}

	// FScalableFloat 内部缓存的是曲线裸指针。曲线表在编辑器里重载、删行时，
	// 这份缓存可能不失效，GetValueAtLevel 会直接对悬空指针 Eval，表现为访问违例。
	// 赋值走 operator=，会清掉缓存，再按当前曲线表重新查找。
	const FScalableFloat XPReward = ClassDefaults->XPReward;

	const FString Context(TEXT("GetXPRewardByCharacterClassAndLevel"));
	if (!XPReward.Curve.RowName.IsNone() && XPReward.Curve.CurveTable && !IsValid(XPReward.Curve.CurveTable))
	{
		UE_LOG(AuraLog, Warning, TEXT("职业 %s 的经验奖励曲线表已失效，改用基础值 %f"), *UEnum::GetValueAsString(CharacterClass), XPReward.Value);
		return FMath::TruncToInt(XPReward.Value);
	}

	return XPReward.GetValueAtLevel(CharacterLevel, &Context);
}

namespace
{
    /** 某把武器上一次采样时的刀身姿态；LastSampleTime < 0 表示还没有历史 */
    struct FWeaponSweepHistory
    {
        double LastSampleTime = -1.0;
        FVector BeginLocation = FVector::ZeroVector;
        FVector EndLocation = FVector::ZeroVector;
    };

    /** 跨帧缓存键：一个攻击者的一把武器，由起止插槽名共同标识 */
    struct FWeaponSweepEntry
    {
        TWeakObjectPtr<AActor> Attacker;
        FName BeginSocket;
        FName EndSocket;
        FWeaponSweepHistory History;
    };

    /** 上一帧刀身姿态的进程级缓存，只在游戏线程访问 */
    TArray<FWeaponSweepEntry> WeaponSweepEntries;

    FWeaponSweepHistory& FindOrAddWeaponSweepHistory(AActor* Attacker, const FName BeginSocket, const FName EndSocket)
    {
        WeaponSweepEntries.RemoveAll([](const FWeaponSweepEntry& Entry) { return !Entry.Attacker.IsValid(); });

        for (FWeaponSweepEntry& Entry : WeaponSweepEntries)
        {
            if (Entry.Attacker.Get() == Attacker && Entry.BeginSocket == BeginSocket && Entry.EndSocket == EndSocket)
                return Entry.History;
        }

        FWeaponSweepEntry& NewEntry = WeaponSweepEntries.AddDefaulted_GetRef();
        NewEntry.Attacker = Attacker;
        NewEntry.BeginSocket = BeginSocket;
        NewEntry.EndSocket = EndSocket;
        return NewEntry.History;
    }

    /** 优先返回同时有「起点 + 终点」插槽的网格；找不到再退回只有起点插槽的（挥拳、单插槽武器） */
    USkeletalMeshComponent* FindWeaponMesh(const AActor* Attacker, const FName BeginSocket, const FName EndSocket)
    {
        TArray<USkeletalMeshComponent*> Meshes;
        Attacker->GetComponents<USkeletalMeshComponent>(Meshes);

        USkeletalMeshComponent* SingleSocketMesh = nullptr;
        for (USkeletalMeshComponent* Mesh : Meshes)
        {
            if (!IsValid(Mesh) || !Mesh->DoesSocketExist(BeginSocket)) continue;
            if (Mesh->DoesSocketExist(EndSocket)) return Mesh;
            if (!SingleSocketMesh) SingleSocketMesh = Mesh;
        }
        return SingleSocketMesh;
    }

    /** 单插槽时用包围盒最长轴近似刀身方向（武器是细长形）；无资产返回零向量 */
    FVector FindWeaponAxis(const USkeletalMeshComponent* WeaponMesh)
    {
        const USkeletalMesh* MeshAsset = WeaponMesh ? WeaponMesh->GetSkeletalMeshAsset() : nullptr;
        if (!MeshAsset) return FVector::ZeroVector;

        const FVector Extent = MeshAsset->GetBounds().BoxExtent;
        int32 LongestAxis = 0;
        if (Extent.Y > Extent[LongestAxis]) LongestAxis = 1;
        if (Extent.Z > Extent[LongestAxis]) LongestAxis = 2;

        FVector LocalAxis = FVector::ZeroVector;
        LocalAxis[LongestAxis] = 1.f;
        return WeaponMesh->GetComponentQuat().RotateVector(LocalAxis).GetSafeNormal();
    }

    /** 归一化命中 Actor 为 AvatarActor；无效、自身、非战斗接口、已死亡返回 nullptr */
    AActor* ResolveHitTarget(AActor* HitActor, const AActor* Attacker)
    {
        if (!IsValid(HitActor) || HitActor == Attacker) return nullptr;
        if (!HitActor->Implements<UCombatInterface>() || ICombatInterface::Execute_IsDead(HitActor)) return nullptr;

        AActor* AvatarActor = ICombatInterface::Execute_GetAvatarActor(HitActor);
        return (IsValid(AvatarActor) && AvatarActor != Attacker) ? AvatarActor : nullptr;
    }

    /** 一条检测段的几何：两端、中心、朝向，以及按 Shape 解释出的碰撞形状 */
    struct FSegmentShape
    {
        FVector Start = FVector::ZeroVector;
        FVector End = FVector::ZeroVector;
        FVector Center = FVector::ZeroVector;
        FQuat Rotation = FQuat::Identity;
        bool bHasLength = false;

        FCollisionShape CollisionShape = FCollisionShape::MakeSphere(1.f); // Ray 不使用
        float Radius = 0.f;
        float HalfHeight = 0.f;
    };

    FSegmentShape MakeSegmentShape(const EWeaponHitShape Shape, const FVector& Start, const FVector& End,
        const float Radius, const float HalfHeight, const FVector& CapsuleAxis = FVector::ZeroVector)
    {
        FSegmentShape Segment;
        Segment.Start = Start;
        Segment.End = End;
        Segment.Center = (Start + End) * 0.5f;

        const FVector SegmentVector = End - Start;
        const float SegmentLength = SegmentVector.Size();
        Segment.bHasLength = SegmentLength > KINDA_SMALL_NUMBER;

        if (Shape == EWeaponHitShape::Ray) return Segment;

        if (Segment.bHasLength)
            Segment.Rotation = FRotationMatrix::MakeFromZ(SegmentVector / SegmentLength).ToQuat();

        const float SafeRadius  = FMath::Max(Radius, 1.f);        // 非球体形状：Radius <= 0 按 1cm
        const float ExtraHalf   = FMath::Max(HalfHeight, 0.f);    // 胶囊在段半长之外再延伸
        const float HalfLen     = SegmentLength * 0.5f;

        switch (Shape)
        {
        case EWeaponHitShape::Sphere:
            // Radius <= 0 表示把整条检测段包进一个球；球没有朝向
            Segment.Radius = Radius > 0.f ? Radius : FMath::Max(HalfLen, 1.f);
            Segment.CollisionShape = FCollisionShape::MakeSphere(Segment.Radius);
            Segment.Rotation = FQuat::Identity;
            break;

        case EWeaponHitShape::Capsule:
            Segment.Radius = SafeRadius;
            Segment.HalfHeight = FMath::Max(HalfLen + SafeRadius + ExtraHalf, SafeRadius);
            Segment.CollisionShape = FCollisionShape::MakeCapsule(Segment.Radius, Segment.HalfHeight);
            // 胶囊平躺在刀身上：长轴沿刀身，而不是沿检测段
            if (!CapsuleAxis.IsNearlyZero())
                Segment.Rotation = FRotationMatrix::MakeFromZ(CapsuleAxis.GetSafeNormal()).ToQuat();
            break;

        default:
            // Ray 已在上面提前返回，这里没有其它体积形状
            break;
        }
        return Segment;
    }

    /** 按所选形状绘制一次检测：命中画绿，否则画红 */
    void DrawSegmentShape(const UWorld* World, const FSegmentShape& Segment,
        const FWeaponHitDetectionParams& Params, const bool bHit)
    {
        const FColor Color = bHit ? FColor::Green : FColor::Red;
        const float LifeTime = FMath::Max(Params.DebugDrawLifeTime, 0.f);
        switch (Params.Shape)
        {
        case EWeaponHitShape::Ray:     
        	DrawDebugLine(World, Segment.Start, Segment.End, Color, false, LifeTime, 0, 1.f); 
        	break;
        case EWeaponHitShape::Sphere:
        	DrawDebugSphere(World, Segment.Center, Segment.Radius, FMath::Clamp(Params.SphereSegments, 4, 64), Color, false, LifeTime, 0, 1.f);
            break;
        case EWeaponHitShape::Capsule:
        	DrawDebugCapsule(World, Segment.Center, Segment.HalfHeight, Segment.Radius, Segment.Rotation, Color, false, LifeTime, 0, 1.f);
        	break;
        }
    }

    /**
     * 把一条 Overlap 结果合成为 FHitResult。
     *
     * OverlapMultiByObjectType 只告诉我们「谁被碰到了」，不提供撞击点/法线，而打击特效（Niagara）
     * 恰恰需要 Location + Normal。这里的近似取法：以采样点为目标，找到碰撞体上离它最近的点当撞击点，
     * 法线方向就是「目标表面 → 武器采样点」。
     *  - 优先用目标自己的碰撞几何（胶囊/盒体/球体是解析解，最准）；
     *  - 复杂碰撞（静态/骨骼网格）不支持最近点查询时退回组件包围盒，至少方向是对的。
     */
    FHitResult MakeOverlapHitResult(const FOverlapResult& OverlapResult, const FVector& SampleCenter,
        const FVector& SegmentStart, const FVector& SegmentEnd)
    {
        UPrimitiveComponent* HitComponent = OverlapResult.GetComponent();
        AActor* HitActor = OverlapResult.GetActor();

        FVector ImpactPoint = SampleCenter;
        if (HitComponent)
        {
            float DistanceSquared = -1.f;
            if (!HitComponent->GetSquaredDistanceToCollision(SampleCenter, DistanceSquared, ImpactPoint))
            {
                ImpactPoint = HitComponent->Bounds.GetBox().GetClosestPointTo(SampleCenter);
            }
        }

        FVector ImpactNormal = (SampleCenter - ImpactPoint).GetSafeNormal();
        if (ImpactNormal.IsNearlyZero())
        {
            // 采样点正好落在碰撞体内/表面：改用「目标中心 → 采样点」，保证法线总有方向
            const FVector TargetLocation = HitActor ? HitActor->GetActorLocation() : FVector::ZeroVector;
            ImpactNormal = (SampleCenter - TargetLocation).GetSafeNormal();
            if (ImpactNormal.IsNearlyZero()) ImpactNormal = FVector::UpVector;
        }

        // 引擎的「假命中」构造器只填了 Location/ImpactPoint/Normal/ImpactNormal/Actor/Component，其余字段是零
        FHitResult Hit(HitActor, HitComponent, ImpactPoint, ImpactNormal);
        Hit.Time = 1.f;
        Hit.Distance = FVector::Dist(SegmentStart, ImpactPoint);
        Hit.TraceStart = SegmentStart;
        Hit.TraceEnd = SegmentEnd;
        // bBlockingHit 置 true：对调用方来说这就是「命中了」，蓝图上的 Blocking Hit 引脚与返回值保持一致
        Hit.bBlockingHit = true;
        // 底层是 Overlap：命中时形状与目标已经相交，不存在「接触瞬间」，引擎的语义就是 StartPenetrating
        Hit.bStartPenetrating = true;
        Hit.Item = OverlapResult.ItemIndex;
        return Hit;
    }

    /**
     * 对一条检测段做一次物理查询，命中结果归一化去重后追加到 OutHitActors。
     * 第一次拿到有效命中时把这份 FHitResult 交给调用方（bInOutHasFirstHit 负责「只取第一个」），
     * 后面再命中就不覆盖了，免得同一帧里最后一个采样点的结果把第一个挤掉。
     */
    bool SweepSegment(
        const UWorld* World,
        const FCollisionQueryParams& QueryParams,
        const FCollisionObjectQueryParams& ObjectParams,
        const AActor* Attacker,
        const FWeaponHitDetectionParams& Params,
        const FVector& SegmentStart,
        const FVector& SegmentEnd,
        const FVector& CapsuleAxis,
        TArray<AActor*>& OutHitActors,
        bool& bInOutHasFirstHit,
        FHitResult& OutFirstHit)
    {
        const EWeaponHitShape Shape = Params.Shape;
        const FSegmentShape Segment = MakeSegmentShape(Shape, SegmentStart, SegmentEnd, Params.Radius, Params.HalfHeight, CapsuleAxis);
        // 射线没有体积：该采样点两帧没动时生成不出检测段，直接跳过
        if (Shape == EWeaponHitShape::Ray && !Segment.bHasLength) return false;

        // 统一收集成 FHitResult：射线拿到的是引擎真实结果（含 BoneName / PhysMaterial），
        // 重叠查询则用「采样中心 → 目标碰撞体最近点」合成一份，两种形状对外都能给出撞击点
        TArray<FHitResult> RawHits;
        if (Shape == EWeaponHitShape::Ray)
        {
            World->LineTraceMultiByObjectType(RawHits, Segment.Start, Segment.End, ObjectParams, QueryParams);
        }
        else
        {
            TArray<FOverlapResult> Results;
            World->OverlapMultiByObjectType(Results, Segment.Center, Segment.Rotation, ObjectParams, Segment.CollisionShape, QueryParams);
            for (const FOverlapResult& R : Results)
            {
                RawHits.Add(MakeOverlapHitResult(R, Segment.Center, Segment.Start, Segment.End));
            }
        }

        bool bHit = false;
        for (const FHitResult& RawHit : RawHits)
        {
            if (AActor* Target = ResolveHitTarget(RawHit.GetActor(), Attacker))
            {
                bHit = true;
                // 命中结果的 Actor 统一成 AvatarActor：原始命中目标是接口实现者时，两者可能不是同一个对象
                if (!bInOutHasFirstHit)
                {
                    OutFirstHit = RawHit;
                    OutFirstHit.HitObjectHandle = Target;
                    bInOutHasFirstHit = true;
                }
                OutHitActors.AddUnique(Target);
            }
        }

        if (Params.bDrawDebug)
            DrawSegmentShape(World, Segment, Params, bHit);
        return bHit;
    }
}

bool UAuraAbilitySystemLibrary::AttackHitDetection(
    AActor* Attacker,
    const FName BeginSocket,
    const FName EndSocket,
    TArray<AActor*>& OutHitActors,
    FHitResult& OutHitResult,
    const TArray<AActor*>& AlreadyHitActors,
    const FWeaponHitDetectionParams& Params)
{
    // 两个输出参数都由本函数重置：调用方复用同一组变量时不会读到上一次的结果
    OutHitActors.Reset();
    OutHitResult = FHitResult();
    if (!IsValid(Attacker)) return false;
    const UWorld* World = Attacker->GetWorld();
    if (!World) return false;

    const USkeletalMeshComponent* WeaponMesh = FindWeaponMesh(Attacker, BeginSocket, EndSocket);
    if (!WeaponMesh) return false;

    // 终点插槽缺失（没传 EndSocket，或该武器网格上根本没有这个插槽）时，终点与起点保持一致，
    // 这样刀身长度归零，整把武器的姿态只由 BeginSocket 决定，后面自然退化成点检测
    const FName ResolvedEndSocket = WeaponMesh->DoesSocketExist(EndSocket) ? EndSocket : BeginSocket;

    // 当前姿态：刀身两端。单插槽/挥拳时两端重合，后面会退化成点检测
    const FVector CurrentBegin = WeaponMesh->GetSocketLocation(BeginSocket);
    const FVector CurrentEnd = WeaponMesh->GetSocketLocation(ResolvedEndSocket);

    // 上一帧姿态：第一次调用还没有历史，当帧退化为只检测当前姿态
    const double CurrentTime = World->GetTimeSeconds();
    // 缓存键也用解析后的终点插槽：同一把武器无论调用方传空还是传 BeginSocket，都复用同一份上一帧姿态
    FWeaponSweepHistory& History = FindOrAddWeaponSweepHistory(Attacker, BeginSocket, ResolvedEndSocket);

    // 只有「上一次采样就发生在刚才这几帧内」才算同一次挥砍。
    // 追赶、开新技能、长时间停顿后，旧姿态早已失效：拿它当起点会连出一条横跨半个场景的检测段，
    // 一次就把沿途所有目标全部命中（表现为第一次攻击检测"扫到很远的地方"）。
    const double ElapsedSinceLast = CurrentTime - History.LastSampleTime;
    const bool bGapWithinLimit = Params.MaxFrameGapSeconds <= 0.f || ElapsedSinceLast <= Params.MaxFrameGapSeconds;
    const bool bContinueSwing = History.LastSampleTime >= 0.0 && ElapsedSinceLast >= 0.0 && bGapWithinLimit;
    const FVector PreviousBegin = bContinueSwing ? History.BeginLocation : CurrentBegin;
    const FVector PreviousEnd   = bContinueSwing ? History.EndLocation   : CurrentEnd;

    // 忽略自身以及本次攻击已命中的目标
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(Attacker);
    QueryParams.AddIgnoredActors(AlreadyHitActors);
    // 命中结果里带上物理材质：打不同表面（肉/石头/木头）时，特效与音效可以直接按它分支
    QueryParams.bReturnPhysicalMaterial = true;
    const FCollisionObjectQueryParams ObjectParams(FCollisionObjectQueryParams::InitType::AllDynamicObjects);

    // 沿刀身均分采样：每个采样点检测「上一帧位置 → 当前帧位置」；单插槽时退化为单点
    const FVector BladeVector  = CurrentBegin - CurrentEnd;
    const float   BladeLength  = BladeVector.Size();
    const bool    bBladeMode   = BladeLength > 1.f;
    const int32   SampleCount  = bBladeMode ? FMath::Clamp(Params.SubSteps, 1, 32) : 0;
    const FVector BladeAxis    = bBladeMode ? BladeVector / BladeLength : FindWeaponAxis(WeaponMesh);

    // 本次检测的命中结果：只取第一个真正命中的目标，后面的命中不再覆盖它
    bool bHasFirstHit = false;
    for (int32 i = 0; i <= SampleCount; ++i)
    {
        const float Alpha = SampleCount > 0 ? static_cast<float>(i) / SampleCount : 0.f;
        SweepSegment(
            World, QueryParams, ObjectParams, Attacker, Params,
            FMath::Lerp(PreviousBegin, PreviousEnd, Alpha),
            FMath::Lerp(CurrentBegin,  CurrentEnd,  Alpha),
            BladeAxis, OutHitActors, bHasFirstHit, OutHitResult);
    }

    // 缓存本帧姿态，作为下一次调用的"上一帧"
    History.LastSampleTime = CurrentTime;
    History.BeginLocation  = CurrentBegin;
    History.EndLocation    = CurrentEnd;

    // 返回值只看「本次是否新命中」：AlreadyHitActors 已在查询参数里被忽略，不会产生假阳性
    return bHasFirstHit;
}