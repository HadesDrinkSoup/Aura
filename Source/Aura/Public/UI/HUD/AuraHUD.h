// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AuraHUD.generated.h"

class UAbilitiesMenuController;
class UAttributesMenuController;
struct FWidgetControllerParams;
class UOverlayWidgetController;
class UAuraUserWidget;

UCLASS()
class AURA_API AAuraHUD : public AHUD
{
	GENERATED_BODY()
public:
	/** 初始化主 Overlay UI：创建 Widget + WidgetController，绑定并显示 */
	void InitOverlay(const FWidgetControllerParams& WidgetControllerParams);

	/** 初始化属性菜单 Controller 并绑定回调（Widget 由蓝图按钮点击时延迟创建） */
	void InitAttributesMenu(const FWidgetControllerParams& WidgetControllerParams);
	
	void InitAbilitiesMenu(const FWidgetControllerParams& WidgetControllerParams);

	/** 获取 OverlayWidgetController（懒加载，首次调用时创建并缓存） */
	UOverlayWidgetController* GetOverlayWidgetController(const FWidgetControllerParams& WidgetControllerParams);
	UAttributesMenuController* GetAttributesMenuController(const FWidgetControllerParams& WidgetControllerParams);
	UAbilitiesMenuController* GetAbilitiesMenuController(const FWidgetControllerParams& WidgetControllerParams);

private:
	/** 缓存的 OverlayWidget 实例指针 */
	UPROPERTY()
	TObjectPtr<UAuraUserWidget> OverlayWidget;

	/** 缓存的 OverlayWidgetController 实例指针（懒加载） */
	UPROPERTY()
	TObjectPtr<UOverlayWidgetController> OverlayWidgetController;

	/** 蓝图 OverlayWidget 子类（在 BP_AuraHUD 中配置） */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|UI|HUD", meta = (DisplayName = "覆盖层控件类"))
	TSubclassOf<UAuraUserWidget> OverlayWidgetClass;
	
	/** 蓝图 OverlayWidgetController 子类（在 BP_AuraHUD 中配置） */
	UPROPERTY(EditDefaultsOnly, Category = "Aura|UI|HUD", meta = (DisplayName = "覆盖层控制器类"))
	TSubclassOf<UOverlayWidgetController> OverlayWidgetControllerClass;
	
	UPROPERTY()
	TObjectPtr<UAttributesMenuController> AttributesMenuController;
	
	UPROPERTY(EditDefaultsOnly, Category = "Aura|UI|HUD", meta = (DisplayName = "属性菜单控制器类"))
	TSubclassOf<UAttributesMenuController> AttributesMenuControllerClass;
	
	UPROPERTY()
	TObjectPtr<UAbilitiesMenuController> AbilitiesMenuController;
	
	UPROPERTY(EditDefaultsOnly, Category = "Aura|UI|HUD", meta = (DisplayName = "技能菜单控制器类"))
	TSubclassOf<UAbilitiesMenuController> AbilitiesMenuControllerClass;
};
