// Study Game Ability System _Hades

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LevelUpInfoRow.generated.h"

/**
 * DataTable 行：升级所需累计经验与奖励。
 *
 * Row Name 必须是等级数字（如 "2"、"3"…），表示「到达该等级」的配置；1 级不需要行。
 * 配合 DT_LevelUpInfo 使用，由 UAuraAbilitySystemLibrary::FindLevelForXP 查询。
 */
USTRUCT(BlueprintType)
struct FLevelUpInformation : public FTableRowBase
{
	GENERATED_BODY()

	/** 达到本行等级所需的累计经验 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LevelUpInfo")
	int32 LevelUpRequirement = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LevelUpInfo")
	int32 AttributePointReward = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LevelUpInfo")
	int32 SkillPointReward = 1;
};
