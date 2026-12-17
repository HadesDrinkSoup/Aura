// Study Game Ability System _Hades

/**
 * @file AuraGameplayAbility.cpp
 * @brief 技能基类 UAuraGameplayAbility 的翻译单元。
 *
 * 要点：
 *  - 本文件只实现一个查询函数 SetAbilityLevel：把「技能等级」解析成「施法者角色等级」，
 *    不重写 ActivateAbility / EndAbility / CanActivateAbility 等虚函数，激活时序仍由子类与蓝图负责。
 *  - 能力逻辑的实际分布：
 *      · C++ 子类 UAuraProjectileSpell（见同目录 AuraProjectileSpell.cpp）；
 *      · 蓝图子类 GA_FireBall 等（Content/Blueprint/AbilitySystem/Abilities/，由 UHT 反射出的
 *        蓝图节点调用 C++ 侧接口，例如 UAuraProjectileSpell::SpawnProjectile）。
 *  - 输入 Tag 的含义、由谁写入 AbilitySpec、由谁派发，均见头文件里 AbilityInputTag 的说明。
 */

#include "AbilitySystem/Abilities/AuraGameplayAbility.h"

#include "GameFramework/Actor.h"
