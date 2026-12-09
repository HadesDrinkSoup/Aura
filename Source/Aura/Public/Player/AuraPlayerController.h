// Study Game Ability System _Hades

/**
 * @file AuraPlayerController.h
 * @brief 玩家控制器声明 —— 处理鼠标光标高亮追踪与 WASD 移动输入。
 *
 * 职责：
 * - PlayerTick 中每帧调用 UpdateCursorTarget()，通过碰撞检测追踪光标下方的敌人，自动调用高亮/取消高亮接口。
 * - 使用 Enhanced Input 系统将 MoveAction 绑定到 Move()，实现基于控制器朝向的世界空间移动。
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AuraPlayerController.generated.h"

class UFloatingTextWidgetComponent;
class UAuraAbilitySystemComponent;
class UAuraFadeSubsystem;
struct FGameplayTag;
class UAuraInputConfig;
class IEnemyInterface;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * 光标射线的结果。
 * 用返回值而不是额外出参表达状态，是因为调用方需要区分四种情况，
 * 而"有没有打中东西"不能从命中结果反推（全部淡出时最终一轮射线可能 0 命中）。
 */
enum class EAuraCursorTraceResult : uint8
{
	/** 光标反投影失败（窗口失焦、鼠标不在视口内）：本帧应整体忽略，不要清空高亮/目标 */
	Invalid,
	/** 射线上没有任何 Click 命中：光标指向天空或没有碰撞的区域 */
	Nothing,
	/** 有命中，但全部处于淡出状态，墙后也没有别的东西 */
	FadedOnly,
	/** 找到第一个未淡出的命中，OutValidHit 有效 */
	Hit
};

/**
 * 玩家控制器 —— Enhanced Input 驱动的 WASD/摇杆移动 + 光标敌方高亮
 * 网络：bReplicates = true，可被复制到远程客户端
 * 输入：Enhanced Input → MoveAction → Move()
 * 高亮：每帧 UpdateCursorTarget() 投射射线，在 IEnemyInterface 上调用 HighlightActor / UnHighlightActor
 */
UCLASS()
class AURA_API AAuraPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AAuraPlayerController();

	/** 每帧驱动 UpdateCursorTarget 以更新光标下方目标的高亮状态 */
	virtual void PlayerTick(float DeltaTime) override;

	/** 伤害飘字 —— 只在本地客户端执行：由本地客户端上的 GC_Damage 直接调用，在目标角色身上创建浮动数字 */
	UFUNCTION(BlueprintCallable, Category = "Aura|PlayerController")
	void ShowFloatingText(float InDamage, AActor* TargetActor, const bool bIsDodge, const bool bIsCriticalHit) const;

	/**
	 * 沿光标射线检测目标，跳过"此刻已经淡出（透明）"的物体。
	 * 淡出判定集中在 UAuraFadeSubsystem（按"命中点到相机的距离"与材质参数比较），
	 * 光标高亮（UpdateCursorTarget）与技能瞄准（TargetDataUnderMouse）共用这一套规则，
	 * 保证"能点到的"与"能瞄准到的"完全一致。
	 * @param OutValidHit 第一个未淡出的命中。返回 Invalid / Nothing / FadedOnly 时 bBlockingHit=false，
	 *                    但 Location 可能已被填成"光标射线与角色所在水平面"的交点（技能瞄准的兜底落点）
	 */
	EAuraCursorTraceResult TraceCursorUnderMouse(FHitResult& OutValidHit) const;
	
protected:
	
	/** 配置鼠标光标、输入模式（Game & UI）、注册 AuraContext 映射上下文 */
	virtual void BeginPlay() override;

	/** 将 MoveAction 绑定到 Enhanced Input Component 的 Triggered 阶段 */
	virtual void SetupInputComponent() override;
	
private:
	/**
	 * 移动回调 —— 由 Enhanced Input 在 Triggered 阶段持续调用
	 * @param Value 包含二维输入向量（左右 = X，前后 = Y）
	 */
	void Move(const FInputActionValue &Value);

	/**
	 * 从光标位置投射 Click 射线，检测下方 Actor 是否实现了 IEnemyInterface，
	 * 并据此切换高亮状态。详见 .cpp 中的 4 种情况表。
	 * 鼠标与相机都没变化时会跳过重算（见 ShouldRefreshCursorTarget），
	 * 但每隔 CursorRefreshInterval 秒仍兜底重算一次，避免敌人走进光标后高亮卡住。
	 * @param DeltaSeconds 本帧时间，用于累计节流间隔
	 */
	void UpdateCursorTarget(float DeltaSeconds);

	/**
	 * 判断本帧是否需要重算光标目标：
	 * 鼠标位置或相机位置/旋转发生变化，或距离上次重算超过 CursorRefreshInterval 时返回 true。
	 * 纯输入驱动的节流：镜头和光标都静止时，一帧的光标射线可以被安全跳过。
	 */
	bool ShouldRefreshCursorTarget(float DeltaSeconds);

	/**
	 * 能力输入回调（由 BindAbilityActions 绑定，携带对应 GameplayTag）。
	 * 三者在配置中的每个输入动作上分别绑定到 Started / Completed / Triggered 事件。
	 */
	void AbilityInputTagPressed(FGameplayTag InputTag);   // 按下（Started）
	void AbilityInputTagReleased(FGameplayTag InputTag);  // 松开（Completed）
	void AbilityInputTagHeld(FGameplayTag InputTag);      // 按住（Triggered）
	
	UAuraAbilitySystemComponent* GetASC();
	
protected:
	/** Enhanced Input 映射上下文（含 MoveAction 等输入操作） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Player|Input", meta = (DisplayName = "输入映射上下文"))
	TObjectPtr<UInputMappingContext> AuraContext;

	/** WASD / 摇杆移动输入操作 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aura|Player|Input", meta = (DisplayName = "移动输入动作"))
	TObjectPtr<UInputAction> MoveAction;
	
	/** 输入配置数据资产：定义「输入动作 ↔ GameplayTag」映射，供 BindAbilityActions 批量绑定能力输入 */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Player|Input", meta = (DisplayName = "输入配置"))
	TObjectPtr<UAuraInputConfig> AuraInputConfig;
	
	UPROPERTY()
	TObjectPtr<UAuraAbilitySystemComponent> AuraAbilitySystemComponent;
	
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Player|UI", meta = (DisplayName = "浮动文字控件类"))
	TSubclassOf<UFloatingTextWidgetComponent> FloatingTextWidgetClass;

private:
	
	//IEnemyInterface 是原生 C++ 接口类，所以必须用原始指针 IEnemyInterface*
	/** 上一帧光标下方的 IEnemyInterface Actor（用于高亮状态切换对比） */
	IEnemyInterface* LastActor = nullptr;

	/** 当前帧光标下方的 IEnemyInterface Actor */
	IEnemyInterface* CurrentActor = nullptr;

	/**
	 * 缓存的淡出判定子系统，避免 TraceCursorUnderMouse（每帧调用）里再做一次 Get() 查表。
	 * 用弱指针：PIE 换图/世界重建后旧子系统被销毁时自动失效，不会悬空。
	 */
	TWeakObjectPtr<UAuraFadeSubsystem> CachedFadeSubsystem;

	/**
	 * 鼠标与相机都没变化时，两次重算之间的最短间隔（秒）。
	 * <= 0 表示关闭节流、每帧重算（排查问题用）；
	 * 默认 0.25s：静止时省掉绝大多数光标射线，同时保证敌人走进光标后高亮最多延迟 0.25s 刷新。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Player|Cursor", meta = (ClampMin = "0.0", DisplayName = "光标重算最短间隔"))
	float CursorRefreshInterval = 0.25f;

	/** 上一次重算时光标的屏幕坐标（用于判断“鼠标没动”） */
	FVector2D LastMousePosition = FVector2D::ZeroVector;

	/** 上一次重算时的相机位置/旋转（用于判断“相机没动”） */
	FVector LastCameraLocation = FVector::ZeroVector;
	FRotator LastCameraRotation = FRotator::ZeroRotator;

	/** 距离上一次真正重算过去了多少秒 */
	float TimeSinceCursorRefresh = 0.f;

	/** 是否已经记录过基准快照：首帧必须完整算一次 */
	bool bHasCursorSnapshot = false;
}; 