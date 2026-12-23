// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameplayEffectTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AuraAbilitySystemLibrary.generated.h"

class AAuraHUD;
struct FWidgetControllerParams;
class UAbilitiesMenuController;
enum class ECharacterClass : uint8;
class UOverlayWidgetController;
class UAttributesMenuController;
class UEnemyHealthBarWidgetController;
class UCharacterClassInfo;
class UDataTable;

/** 近战武器命中检测可选的碰撞形状 */
UENUM(BlueprintType)
enum class EWeaponHitShape : uint8
{
	/**
	 * 沿「上一帧位置 → 当前帧位置」这条检测段的直线，无粗细：最精确、最便宜；
	 * 该检测段没有长度（该点两帧没动，例如首次调用）时跳过，球体/胶囊体则仍有体积、照常检测
	 */
	Ray UMETA(DisplayName = "射线 (Ray)"),
	/** 以检测段中点为球心的球，Radius <= 0 时自动取段半长，把整段检测段包进一个球 */
	Sphere UMETA(DisplayName = "球体 (Sphere)"),
	/** 胶囊平躺在刀身上，长轴沿刀身（检测段方向绕刀面法线转 90°），中心是采样点；Radius 为半径，HalfHeight 在段半长之外再延伸 */
	Capsule UMETA(DisplayName = "胶囊体 (Capsule)")
};

/**
 * 近战武器命中检测的参数：一次调用里「怎么检测」全部收在这里。
 *
 * 只放与检测段几何/采样/调试相关的东西；攻击者、起止插槽、输出参数仍由函数直接接收，
 * 因为它们每次调用都不同，而这份配置通常整把武器/整个技能共用。
 *
 * 编辑器里会按 Shape 自动隐藏用不到的字段（EditConditionHides）：
 *  - Ray：只留采样数与调试开关，Radius / HalfHeight 都不显示（射线没有体积）；
 *  - Sphere：显示 Radius，隐藏 HalfHeight（球体直接用 Radius 或段半长包住整段）；
 *  - Capsule：Radius 与 HalfHeight 都显示。
 * 蓝图里把本结构体当变量用同样生效，详情面板遵循同一套 EditCondition。
 */
USTRUCT(BlueprintType)
struct FWeaponHitDetectionParams
{
	GENERATED_BODY()

	/** 检测段的碰撞形状 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection")
	EWeaponHitShape Shape = EWeaponHitShape::Capsule;

	/** 形状半径（cm），Sphere 下 <= 0 表示自动取段半长；其它形状 <= 0 按 1cm；射线不使用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection", meta = (EditCondition = "Shape == EWeaponHitShape::Sphere || Shape == EWeaponHitShape::Capsule", EditConditionHides))
	float Radius = 10.f;

	/** 胶囊体在「段半长」之外再延伸的长度（cm），0 表示不延伸；球体与射线不使用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection", meta = (EditCondition = "Shape == EWeaponHitShape::Capsule", EditConditionHides))
	float HalfHeight = 0.f;

	/** 刀身均分采样数：实际采样点为 SubSteps+1 个（含刀柄与刀尖），内部会夹在 1~32 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection")
	int32 SubSteps = 3;

	/** 是否绘制调试图形（命中绿、未命中红）；仅开发期使用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection|Debug")
	bool bDrawDebug = false;

	/** 调试图形存活时间（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection|Debug", meta = (EditCondition = "bDrawDebug", EditConditionHides))
	float DebugDrawLifeTime = 0.05f;

	/** 球体调试图形的曲面分段数：越大越圆，不影响命中判定 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection|Debug", meta = (EditCondition = "bDrawDebug && Shape == EWeaponHitShape::Sphere", EditConditionHides, ClampMin = "4"))
	int32 SphereSegments = 12;

	/** 上一帧姿态的最长有效期（秒）：超过则视为新的挥砍，从当前姿态重新开始；<= 0 表示不限制 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aura|Attack|HitDetection|Sweep")
	float MaxFrameGapSeconds = 0.25f;
};

/**
 * GAS 相关的全局查询库（C++ 与蓝图共用）
 *
 * 定位：只做「取对象 / 查配置 / 范围查询」，自身无状态、不创建 GE 与技能，因此所有函数都是 static，
 * 除范围查询外均声明为 BlueprintPure —— 在蓝图里是纯节点（没有执行引脚，可在任意表达式位置求值）；
 * GetLiveCharactersWithinRadius 要写输出数组且涉及物理查询，声明为 BlueprintCallable。
 *
 * 覆盖四类查询：
 *  1. UI 层：取本地 0 号玩家的 Overlay / 属性菜单 WidgetController（Widget 的数据源）；
 *  2. 数据层：从 GameMode 上取职业配置表（仅服务器有效）；从 LevelUp DataTable 按 XP 算等级、按等级查升级奖励；
 *  3. 战斗查询层：球形重叠查询半径内存活角色（只读，不应用任何 GE 与技能）；
 *  4. GameplayEffect 上下文读写（闪避 / 暴击 / 元素类型）。
 *
 * 注意：
 *  - 全部是读操作，不要求服务器执行；但 UI 相关函数的返回值只在「有本地玩家」的端存在
 *    （客户端 / 监听服务器 / PIE 的客户端窗口），专用服务器上取不到，
 *    不要把 WidgetController 带进服务器侧的战斗逻辑；
 *  - 查找失败统一返回 nullptr（不崩溃、不抛异常），唯一例外是 PlayerState 为空这一种情况
 *    没有判空，见各函数说明；调用方一律要判空。
 */
UCLASS()
class AURA_API UAuraAbilitySystemLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** 创建控件控制器参数 */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Widget", meta = (WorldContext = "WorldContextObject"))
	static bool MakeWidgetControllerParams(const UObject* WorldContextObject, FWidgetControllerParams& OutWidgetControllerParams, AAuraHUD*& OutHUD);
	
	/** 获取叠加层WidgetController */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Widget", meta = (WorldContext = "WorldContextObject"))
	static UOverlayWidgetController* GetOverlayWidgetController(const UObject* WorldContextObject);

	/** 获取属性菜单WidgetController */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Character", meta = (WorldContext = "WorldContextObject"))
	static UAttributesMenuController* GetAttributesMenuController(const UObject* WorldContextObject);
	
	/** 获取技能菜单WidgetController */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Character", meta = (WorldContext = "WorldContextObject"))
	static UAbilitiesMenuController* GetAbilitiesMenuController(const UObject* WorldContextObject);

	/** 获取敌人血条WidgetController */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Widget", meta = (WorldContext = "WorldContextObject"))
	static UEnemyHealthBarWidgetController* GetEnemyHealthBarController(const UObject* WorldContextObject);
	
	/** 取全局职业配置表（AAuraGameModeBase上配置的DA_CharacterClassInfo） */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Character", meta = (WorldContext = "WorldContextObject"))
	static const UCharacterClassInfo* GetCharacterClassInfo(const UObject* WorldContextObject);

	/**
	 * 根据累计经验，在升级表（行类型 FLevelInfo）中查出当前等级。
	 * 行名须为等级数字（"2"、"3"…）；表为空或 XP < 0 时返回 1。
	 */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Level")
	static int32 FindLevelByXP(const UDataTable* LevelUpTable, int32 XP);

	/**
	 * 查升级表中「到达 Level 这一级」那一行的属性点奖励。
	 * 行名须为等级数字；1 级没有行，表为空或行缺失时返回 0。
	 */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Level")
	static int32 GetAttributePointReward(const UDataTable* LevelUpTable, int32 Level);

	/**
	 * 查升级表中「到达 Level 这一级」那一行的技能点奖励。
	 * 行名须为等级数字；1 级没有行，表为空或行缺失时返回 0。
	 */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|Level")
	static int32 GetSkillPointReward(const UDataTable* LevelUpTable, int32 Level);
	
	/** 获取是否闪避(应用效果上下文) */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|GameplayEffects")
	static bool IsDodge (const FGameplayEffectContextHandle EffectContextHandle);
	
	/** 获取是否暴击(应用效果上下文) */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|GameplayEffects")
	static bool IsCriticalHit (const FGameplayEffectContextHandle EffectContextHandle);
	
	/** 设置是否闪避(应用效果上下文) */
	UFUNCTION(BlueprintCallable, Category = "AuraAbilitySystemLibrary|GameplayEffects")
	static void SetIsDodge(FGameplayEffectContextHandle EffectContextHandle, bool bIsDodge);
	
	/** 设置是否暴击(应用效果上下文) */
	UFUNCTION(BlueprintCallable, Category = "AuraAbilitySystemLibrary|GameplayEffects")
	static void SetIsCriticalHit(FGameplayEffectContextHandle EffectContextHandle, bool bIsCritical);

	/** 获取本次效果是什么元素的标签(应用效果上下文) */
	UFUNCTION(BlueprintPure, Category = "AuraAbilitySystemLibrary|GameplayEffects")
	static FGameplayTag GetDamageType(const FGameplayEffectContextHandle& EffectContextHandle);

	/** 设置本次效果是什么元素的标签(应用效果上下文) */
	UFUNCTION(BlueprintCallable, Category = "AuraAbilitySystemLibrary|GameplayEffects")
	static void SetElementType(FGameplayEffectContextHandle EffectContextHandle, const FGameplayTag& InDamageType);
	
	/** 判断目标是否友好 */
	UFUNCTION(BlueprintCallable, Category = "AuraAbilitySystemLibrary|GameplayMechanics", meta = (WorldContext = "WorldContextObject"))
	static bool IsFriend(AActor* FirstActor, AActor* SecondActor);
	
	UFUNCTION(BlueprintCallable, Category = "AuraAbilitySystemLibrary|GameplayMechanics", meta = (WorldContext = "WorldContextObject"))
	static int32 GetXPRewardByCharacterClassAndLevel(const UObject* WorldContextObject, ECharacterClass CharacterClass, int32 CharacterLevel);
	
	/**
	 * 按武器挥砍轨迹做近战命中检测，碰撞形状与采样参数由 Params 统一配置（见 FWeaponHitDetectionParams）。
	 * 采样方式：
	 *  1. 每帧在刀身上（WeaponEndSocket → WeaponBeginSocket 这条刀身线）按 Params.SubSteps 均分，
	 *     得到 SubSteps+1 个采样点，含刀柄与刀尖；
	 *  2. 每个采样点把「上一帧的世界坐标 → 当前帧的世界坐标」连成一条"检测段"，
	 *     再按 Shape 在这条检测段上做一次检测，一组检测段拼起来正好是整把刀这一帧扫过的空间。
	 *  3. EndSocket 为空（调用方没传，或武器网格上不存在该插槽）时，终点自动与 BeginSocket 保持一致，
	 *     刀身长度归零，整体退化为单点检测（挥拳、单插槽武器）。
	 *  4. 上一次采样离当前超过 Params.MaxFrameGapSeconds（追赶、切武器、换技能等长时间停顿）时，
	 *     旧姿态直接作废，当帧只检测当前姿态，避免连出一条横跨场景的巨型检测段。
	 *
	 * 返回结果：
	 *  - 返回值：本次检测是否新命中了至少一个目标（AlreadyHitActors 里的不算，所以同一次挥砍里反复调用也不会重复返回 true）；
	 *  - OutHitResult：本次检测中「第一个」命中目标的命中结果（按刀柄 → 刀尖的采样顺序），
	 *    可直接用于在撞击点/法线方向生成打击特效、按 PhysMaterial 选音效、写进 GE 的 EffectContext 或 GameplayCue 参数。
	 *    没命中时保持默认值：bBlockingHit == false 且 GetActor() == nullptr。
	 *    不同形状的结果精度不同，调用方需要知道：
	 *      - Ray 给的是引擎 LineTraceMultiByObjectType 的真实结果，BoneName / PhysMaterial 都有效；
	 *      - Sphere / Capsule 底层是 OverlapMultiByObjectType，引擎不提供撞击点，
	 *        这里用「采样中心 → 目标碰撞体最近点」合成：Location == ImpactPoint == 最近点，
	 *        ImpactNormal 由目标指向武器采样点，bBlockingHit 置 true、bStartPenetrating 置 true
	 *        （重叠查询在命中时形状与目标本来就已经相交，没有「接触瞬间」）。
	 *        因此 IsValidBlockingHit() 对这几种形状恒为 false，判断「打没打中」请直接用返回值。
	 */
	UFUNCTION(BlueprintCallable, Category = "AuraAbilitySystemLibrary|GameplayMechanics")
	static bool AttackHitDetection(AActor* Attacker, FName BeginSocket, FName EndSocket, TArray<AActor*>& OutHitActors, FHitResult& OutHitResult, const TArray<AActor*>& AlreadyHitActors, const FWeaponHitDetectionParams& Params);
};
