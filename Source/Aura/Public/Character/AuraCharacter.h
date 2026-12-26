// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "Character/AuraCharacterBase.h"
#include "Interface/PlayerInterface.h"
#include "AuraCharacter.generated.h"

class ULevelUpMessageWidgetComponent;
class UNiagaraComponent;
class USoundBase;
class UUserWidget;

UCLASS()
class AURA_API AAuraCharacter : public AAuraCharacterBase, public IPlayerInterface
{
	GENERATED_BODY()
public:
	AAuraCharacter();
	
	/**
	 * 服务器在"控制器接管该 Pawn"时调用（只在服务器执行）。
	 * 顺序不能反：先 Super::PossessedBy（此时 Pawn 才真正拿到 PlayerState），
	 * 再 InitActorInfo（内部会 GetPlayerState），最后授予技能。
	 * 客户端不会进入这里，对应逻辑由 OnRep_PlayerState 承担。
	 */
	virtual void PossessedBy(AController* NewController) override;
	/**
	 * 客户端在 PlayerState 复制到达时调用（只在客户端执行）。
	 * 与 PossessedBy 是"谁先到不确定"的关系，因此同样走 InitActorInfo，
	 * 其内部的幂等标志会过滤掉重复初始化。
	 */
	virtual void OnRep_PlayerState() override;
	/**
	 * 本地玩家 Pawn 重启（重新 Possess）时调用，此时 Controller 已经就绪。
	 * 这是初始化 Overlay UI 的正确时机：OnRep_PlayerState 阶段 Controller 可能尚未复制，
	 * 拿不到 AuraPlayerController / HUD。
	 */
	virtual void PawnClientRestart() override;
	
	/** 玩家等级存放在 PlayerState（跨死亡保留、且会被复制到客户端）；check 用于暴露 PlayerState 类型配错 */
	virtual int32 GetCharacterLevel_Implementation() const override;
	
	/** PlayerInterfaceBegin */
	virtual void AddXP_Implementation(const int32 InXp) override;
	virtual void AddAttributePoints_Implementation(const int32 InAttributePoints) override;
	virtual void AddAbilityPoints_Implementation(const int32 InAbilityPoints) override;
	virtual void AddPlayerLevel_Implementation(const int32 InLevel) override;
	virtual int32 GetXP_Implementation() const override;
	virtual int32 GetAttributePointsReward_Implementation(int32 Level) const override;
	virtual int32 GetAbilityPointsReward_Implementation(int32 Level) const override;
	virtual int32 GetAvailableAttributePoints_Implementation() const override;
	virtual int32 FindPlayerLevelByXP_Implementation(const int32 InXP) const override;
	virtual void LevelUpEffect_Implementation() override;
	/** PlayerInterfaceEnd */

	/**
	 * 在所有机器上本地生成头顶消息。控件组件不会复制，
	 * 所以必须由服务器把等级带进可靠多播，各端各自挂到这具角色头顶。
	 * 等级不能在多播里再读 PlayerState：PlayerLevel 在另一条复制通道上，
	 * 客户端执行多播时往往还是默认值 1。
	 */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastLeveUp(int32 NewLevel);
protected:
	/**
	 * 从 AAuraPlayerState 取得 ASC / AttributeSet，初始化 ActorInfo 并加载默认属性。
	 * 幂等：已初始化或 PlayerState 尚未复制时直接返回，等待下一次回调。
	 */
	virtual void InitActorInfo() override;
	/** 通过 HUD 创建 Overlay（血条、蓝条等）；前提是 Controller、PlayerState、ASC 都已就绪 */
	void InitOverlayWidget() const;

	/** 防止 PossessedBy 和 OnRep_PlayerState 重复初始化 */
	bool bActorInfoInitialized = false;
	
	UPROPERTY(VisibleAnywhere, meta = (DisplayName = "升级特效"))
	TObjectPtr<UNiagaraComponent> LevelUpEffect;

	/**
	 * 与伤害飘字的 FloatingTextWidgetClass 相同：填组件蓝图时，Widget Class、动画和销毁都放在那个蓝图里。
	 * 不填则直接生成 ULevelUpMessageWidgetComponent，并用下面的「升级消息」作为控件类。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Character|LevelUp", meta = (DisplayName = "升级消息组件类"))
	TSubclassOf<ULevelUpMessageWidgetComponent> LevelUpMessageClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "Aura|Character|LevelUp", meta = (DisplayName = "升级音效"))
	TObjectPtr<USoundBase> LeveUpSound;
};
