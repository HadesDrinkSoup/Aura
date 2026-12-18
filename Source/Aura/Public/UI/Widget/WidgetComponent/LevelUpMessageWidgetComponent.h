// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "LevelUpMessageWidgetComponent.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "升级消息组件"))
class AURA_API ULevelUpMessageWidgetComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	/** 组件已经挂到角色头顶之后调用。蓝图里播动画，结束时 DestroyComponent */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void ShowLevelUpMessage(int32 PlayerLevel);
};
