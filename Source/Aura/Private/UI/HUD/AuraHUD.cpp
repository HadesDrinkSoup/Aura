// Study Game Ability System _Hades

#include "UI/HUD/AuraHUD.h"
#include "UI/Widget/AuraUserWidget.h"
#include "UI/WidgetController/AttributesMenuController.h"
#include "UI/WidgetController/OverlayWidgetController.h"
#include "UI/WidgetController/AbilitiesMenuController.h"

void AAuraHUD::InitOverlay(const FWidgetControllerParams& WidgetControllerParams)
{
	// 确保蓝图已配置 Widget 类和 Controller 类，否则崩溃并给出明确错误信息
	checkf(OverlayWidgetClass, TEXT("OverlayWidgetClass未初始化，请在Bp_AuraHUD设置"));
	checkf(OverlayWidgetControllerClass, TEXT("OverlayWidgetControllerClass未初始化，请在Bp_AuraHUD设置"));

	// 防重复：Overlay 只初始化一次
	if (OverlayWidget && OverlayWidget->IsInViewport()) return;

	// 1. 创建 Overlay Widget 实例
	UAuraUserWidget* Overlay = CreateWidget<UAuraUserWidget>(GetWorld(), OverlayWidgetClass);

	// 2. 获取（或创建）WidgetController，传入 GAS 四大核心依赖
	UOverlayWidgetController* WidgetControllerOverlay = GetOverlayWidgetController(WidgetControllerParams);

	// 3. 先入视口：让子控件 PreConstruct/ClearGlobe 先跑完。
	//    若先 SetWidgetController/广播图标再 AddToViewport，后续 PreConstruct 会把图标清掉。
	Overlay->AddToViewport();
	OverlayWidget = Overlay;

	// 4. 再绑定 Controller（SkillGlobe 在 WidgetControllerSet 里 Bind AbilityInfo 并 BroadcastAbilityInfo）
	Overlay->SetWidgetController(WidgetControllerOverlay);

	// 5. 绑定 ASC 回调；若启动技能已授予，这里会再广播一次 AbilityInfo
	WidgetControllerOverlay->BindCallbacksToDependencies();

	// 6. 广播血/蓝等初始属性
	WidgetControllerOverlay->BroadCastInitialValues();

	// 7. 提前绑定菜单回调（Widget由蓝图按钮点击时创建）
	InitAttributesMenu(WidgetControllerParams);
	InitAbilitiesMenu(WidgetControllerParams);
}

void AAuraHUD::InitAttributesMenu(const FWidgetControllerParams& WidgetControllerParams)
{
	AttributesMenuController = GetAttributesMenuController(WidgetControllerParams);
	AttributesMenuController->BindCallbacksToDependencies();
}

void AAuraHUD::InitAbilitiesMenu(const FWidgetControllerParams& WidgetControllerParams)
{
	AbilitiesMenuController = GetAbilitiesMenuController(WidgetControllerParams);
	AbilitiesMenuController->BindCallbacksToDependencies();
}

UOverlayWidgetController* AAuraHUD::GetOverlayWidgetController(const FWidgetControllerParams& WidgetControllerParams)
{
	// 懒加载单例：已存在则直接返回缓存
	if (OverlayWidgetController) return OverlayWidgetController;

	// 首次调用时创建，Outer 设为 this（HUD），生命周期由 HUD 管理
	OverlayWidgetController = NewObject<UOverlayWidgetController>(this, OverlayWidgetControllerClass);
	OverlayWidgetController->SetWidgetControllerParams(WidgetControllerParams);
	return OverlayWidgetController;
}

UAttributesMenuController* AAuraHUD::GetAttributesMenuController(const FWidgetControllerParams& WidgetControllerParams)
{
	// 懒加载单例：已存在则直接返回缓存
	if (AttributesMenuController) return AttributesMenuController;

	// 首次调用时创建，Outer 设为 this（HUD），生命周期由 HUD 管理
	AttributesMenuController = NewObject<UAttributesMenuController>(this, AttributesMenuControllerClass);
	AttributesMenuController->SetWidgetControllerParams(WidgetControllerParams);
	return AttributesMenuController;
}

UAbilitiesMenuController* AAuraHUD::GetAbilitiesMenuController(const FWidgetControllerParams& WidgetControllerParams)
{
	if (AbilitiesMenuController) return AbilitiesMenuController;
	AbilitiesMenuController = NewObject<UAbilitiesMenuController>(this, AbilitiesMenuControllerClass);
	AbilitiesMenuController->SetWidgetControllerParams(WidgetControllerParams);
	return AbilitiesMenuController;
}
