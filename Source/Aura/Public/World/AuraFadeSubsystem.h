// Study Game Ability System _Hades

/**
 * @file AuraFadeSubsystem.h
 * @brief "遮挡淡化"的统一状态层 —— 判定某个物体此刻是否处于淡出（可透视）状态。
 *
 * 背景：
 * 墙体/Beacon 的淡出完全由材质完成（MF_Occluding 按"到相机距离"逐像素做遮罩，
 * 距离参数是材质上的 DistanceFromCamera）。材质之外没有任何地方知道"这面墙现在是透明的"，
 * 于是光标高亮/技能瞄准只能靠"相机→角色连线"去猜，挡住光标、但不在那条线上的墙就会被漏掉。
 *
 * 本子系统把判定集中到一处：从组件的材质上读出 DistanceFromCamera，
 * 再用同一个距离规则（相机到命中点的距离）判断"这个像素/这个组件此刻是不是透明的"。
 * 渲染仍由材质逐像素计算（更细腻），但"能不能点穿"只由这里回答，不再各自猜。
 * 换淡出材质/改距离时，材质参数就是唯一配置源，不需要再同步第二份常量。
 */

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AuraFadeSubsystem.generated.h"

class UPrimitiveComponent;

/**
 * 世界子系统 —— 缓存"哪些组件带淡出材质、其淡出距离是多少"，并提供按世界点判断是否淡出的查询。
 * 只在 Game / PIE 世界创建；查询方是本地客户端的 PlayerController 与能力任务。
 */
UCLASS(Config = Game)
class AURA_API UAuraFadeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** 取当前世界的淡出子系统（编辑器预览世界等没有该子系统时返回 nullptr） */
	static UAuraFadeSubsystem* Get(const UWorld* World);
	
	virtual void Deinitialize() override;

	/**
	 * 组件"开始淡出"的距离（来自材质参数 DistanceFromCamera，乘以 DistanceScale 并加 ExtraMargin）。
	 * @return 负值表示该组件不是淡出物（或子系统被关闭）
	 */
	float GetFadeDistance(const UPrimitiveComponent* Component) const;

	/**
	 * 世界中的某个点（通常是光标射线的命中点）此刻是否处于淡出状态。
	 * 判定规则：相机到该点的距离小于该组件的淡出距离 —— 与材质逐像素的距离规则保持一致。
	 * @param Component      命中点所在的组件；不是淡出物时直接返回 false
	 * @param WorldPoint     命中点（材质在该像素处是否透明，取决于它到相机的距离）
	 * @param ViewLocation   用于判定的视点位置（传玩家相机位置）
	 */
	bool IsFadedAt(const UPrimitiveComponent* Component, const FVector& WorldPoint, const FVector& ViewLocation) const;

protected:
	/** 只在 Game / PIE 世界创建（编辑器预览世界不需要点击判定） */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
private:
	/** 低频（RefreshInterval）重新扫描世界，刷新"组件 → 淡出距离"缓存；扫描内容是静态关卡几何，几乎不变 */
	void RefreshCandidates() const;

	/** 组件材质上"淡出距离"参数的参数名（MF_Occluding 内名为 DistanceFromCamera） */
	static const FName FadeDistanceParameterName;

	/** 缓存的组件 → 淡出距离（弱引用，不延长组件生命周期） */
	mutable TMap<TWeakObjectPtr<const UPrimitiveComponent>, float> FadeDistances;

	/** 上次扫描的世界时间（秒） */
	mutable float LastRefreshTime = -FLT_MAX;

	/** 上一次扫描出的淡出物数量，仅用于变化时打一条日志，避免每帧刷屏 */
	mutable int32 LastLoggedCount = -1;

	/** 总开关：关掉后 IsFadedAt 恒为 false（点击就不会穿透淡出的墙） */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Aura|Fade", meta = (DisplayName = "启用遮挡淡化判定"))
	bool bEnabled = true;

	/** 重新扫描世界的间隔（秒）。关卡几何是静态的，1 秒一次足够，且能覆盖运行时生成的墙 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Aura|Fade", meta = (DisplayName = "扫描间隔"))
	float RefreshInterval = 1.0f;

	/** 对材质 DistanceFromCamera 的缩放，用来微调"多远开始算淡出"，默认 1 表示与材质完全一致 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Aura|Fade", meta = (DisplayName = "淡出距离缩放"))
	float DistanceScale = 1.0f;

	/** 额外余量（厘米）：让贴着淡出边界的像素也算作"可穿透"，避免点击在边缘处时好时坏 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Aura|Fade", meta = (DisplayName = "淡出距离余量"))
	float ExtraMargin = 0.0f;

	/** 材质上找不到 DistanceFromCamera 参数时（例如参数没暴露到实例）使用的兜底距离 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Aura|Fade", meta = (DisplayName = "兜底淡出距离"))
	float FallbackFadeDistance = 700.0f;

	/**
	 * 是否把"没有 DistanceFromCamera 参数的 Masked 材质"也当作淡出物（用兜底距离）。
	 * 默认关闭：宁可漏判也不要误判，开启后所有 Masked 材质都会让点击穿透，需确认没有其它 Masked 物件。
	 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Aura|Fade", meta = (DisplayName = "Masked 材质一律视为淡出物"))
	bool bTreatMaskedAsFadeable = false;
};
