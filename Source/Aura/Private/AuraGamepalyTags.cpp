// Study Game Ability System _Hades

#include "AuraGamepalyTags.h"
#include "GameplayTagsManager.h"

/**
 * 单例的存储本体（静态成员，写在 .cpp 里避免头文件里出现多处定义）。
 * 进程启动时零初始化，所有 FGameplayTag 为空；只有 InitializeNativeGameplayTags 会写入真实值。
 */
FAuraGameplayTags FAuraGameplayTags::GameplayTags;

void FAuraGameplayTags::InitializeNativeGameplayTags()
{
	/** Pool Attributes — 运行时池值 */

	// 当前生命值：角色是否存活的唯一判定。受伤害减少、受治疗增加。<=0 则死亡
	GameplayTags.Attributes_Pool_Health = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Pool.Health"),FString(TEXT("当前生命值。角色存活判定：>0 存活，<=0 死亡。受伤害扣减，受治疗恢复。上限受 MaxHealth 限制")));

	// 当前法力值：施放技能的消耗资源。不足时技能图标灰化、无法施放
	GameplayTags.Attributes_Pool_Mana = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Pool.Mana"),FString(TEXT("当前法力值。施放技能的资源消耗池，不足时无法施放技能。上限受 MaxMana 限制")));

	// =========================================================================
	// Primary Attributes — 基础属性（玩家投入加点的四个维度）
	// =========================================================================

	// 力量：物理职业主属性。每点力量 → 物理攻击力↑、最大生命值↑、护甲↑。适合战士/坦克投入
	GameplayTags.Attributes_Primary_Strength = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Primary.Strength"),FString(TEXT("力量，提升：物理攻击力、最大生命值、护甲")));

	// 智力：魔法职业主属性。每点智力 → 魔法攻击力↑、最大法力值↑、魔法抗性↑、暴击率↑、冷却缩减↑、法力恢复↑。适合法师投入
	GameplayTags.Attributes_Primary_Intelligence = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Primary.Intelligence"),FString(TEXT("智力，提升：魔法攻击力、最大法力值、魔法抗性、暴击率、冷却缩减、法力恢复")));

	// 敏捷：灵巧职业主属性。每点敏捷 → 物理攻击力↑、暴击率↑、命中率↑、闪避率↑、攻击速度↑、移动速度↑。适合游侠/刺客投入
	GameplayTags.Attributes_Primary_Agility = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Primary.Agility"),FString(TEXT("敏捷，提升：物理攻击力、暴击率、命中率、闪避率、攻击速度、移动速度")));

	// 活力：通用生存属性。每点活力 → 最大生命值↑、最大法力值↑、护甲↑、魔法抗性↑、生命恢复↑。所有职业都需要适量投入
	GameplayTags.Attributes_Primary_Vigor = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Primary.Vigor"),FString(TEXT("活力，提升：最大生命值、最大法力值、护甲、魔法抗性、生命恢复")));


	/** Derived Attributes — 派生属性（战斗公式的实际参数） */

	// 最大生命值：决定角色能承受多少总伤害。生命条的长度。坦克能力的核心
	// 来源：Vigor(主) + Strength + 等级
	GameplayTags.Attributes_Derived_MaxHealth = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.MaxHealth"),FString(TEXT("最大生命值，决定生命条上限，限制 Pool.Health 的最大值。来源：Vigor + Strength + 等级")));

	// 最大法力值：决定角色能连续施放多少个技能。法力条的长度。法师续航的根基
	// 来源：Vigor + Intelligence(主) + 等级
	GameplayTags.Attributes_Derived_MaxMana = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.MaxMana"),FString(TEXT("最大法力值，决定法力条上限，限制 Pool.Mana 的最大值。来源：Vigor + Intelligence + 等级")));

	// 物理攻击力：所有物理伤害技能的伤害计算基数。技能伤害 = 物攻 × 技能倍率 - 敌方护甲
	// 来源：Strength(主) + Agility + 等级
	GameplayTags.Attributes_Derived_PhysicalAttack = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.PhysicalAttack"),FString(TEXT("物理攻击力，物理技能与普攻的伤害计算基数。技能最终伤害 = 物攻 × 倍率 - 护甲减免。来源：Strength + Agility + 等级")));

	// 魔法攻击力：所有魔法伤害技能的伤害计算基数。技能伤害 = 魔攻 × 技能倍率 - 敌方魔抗
	// 来源：Intelligence(主) + 等级
	GameplayTags.Attributes_Derived_MagicalAttack = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.MagicalAttack"),FString(TEXT("魔法攻击力，魔法技能的伤害计算基数。技能最终伤害 = 魔攻 × 倍率 - 魔抗减免。来源：Intelligence + 等级")));

	// 护甲：减免受到的物理伤害。伤害减免% = 护甲 / (护甲 + 常数)。坦克前排站得住的关键
	// 来源：Vigor(主) + Strength + 等级
	GameplayTags.Attributes_Derived_Armor = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.Armor"),FString(TEXT("护甲，按公式转换为物理伤害减免百分比。来源：Vigor + Strength + 等级")));

	// 魔法抗性：减免受到的魔法伤害。伤害减免% = 魔抗 / (魔抗 + 常数)。对抗法师 Boss 的核心防御
	// 来源：Vigor(主) + Intelligence + 等级
	GameplayTags.Attributes_Derived_MagicResistance = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.MagicResistance"),FString(TEXT("魔抗，按公式转换为魔法伤害减免百分比。来源：Vigor + Intelligence + 等级")));

	// 暴击几率：攻击造成暴击（倍率伤害，通常 150%~200%）的概率。提升输出的关键手段
	// 来源：Agility(主) + Intelligence
	GameplayTags.Attributes_Derived_CriticalChance = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.CriticalChance"),FString(TEXT("暴击率，攻击触发暴击伤害（默认1.5~2.0倍）的概率百分比。来源：Agility + Intelligence")));

	// 命中几率：攻击命中目标的概率。敌方闪避率会降低实际命中。确保伤害不落空
	// 来源：Agility(主) + 等级
	GameplayTags.Attributes_Derived_HitChance = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.HitChance"),FString(TEXT("命中率，决定攻击能否命中目标。实际命中 = 命中率 - 敌方闪避率。来源：Agility + 等级")));
	
	// 闪避几率：完全躲避一次攻击的概率。触发时该次伤害归零。敏捷角色的核心生存机制
	// 来源：Agility
	GameplayTags.Attributes_Derived_DodgeChance = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.DodgeChance"),FString(TEXT("闪避率，完全躲避攻击的概率，触发时伤害为0。来源：Agility")));

	// 攻击速度：普通攻击的攻击频率加成。每点提升普攻的每秒攻击次数，直接拉高 DPS
	// 来源：Agility(主) + 等级
	GameplayTags.Attributes_Derived_AttackSpeed = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.AttackSpeed"),FString(TEXT("攻击速度，普攻频率加成，直接提升每秒普攻次数和DPS。来源：Agility + 等级")));

	// 冷却缩减：减少技能冷却时间的百分比。技能冷却 = 原始CD × (1 - 冷却缩减%)。技能流玩法的质变属性
	// 来源：Intelligence
	GameplayTags.Attributes_Derived_CooldownReduction = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.CooldownReduction"),FString(TEXT("冷却缩减，按百分比减少技能冷却时间，提升技能循环频率。技能流质变属性。来源：Intelligence")));

	// 生命恢复：每秒自动恢复的生命值。减少对治疗和血瓶的依赖，提供脱战续航
	// 来源：Vigor(主) + 等级
	GameplayTags.Attributes_Derived_HealthRegen = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.HealthRegen"),FString(TEXT("生命恢复，每秒自动恢复的生命值。提供脱战续航，减少对治疗的依赖。来源：Vigor + 等级")));

	// 法力恢复：每秒自动恢复的法力值。减少对蓝瓶的依赖，让法师在持久战中不会空蓝
	// 来源：Intelligence(主) + 等级
	GameplayTags.Attributes_Derived_ManaRegen = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.ManaRegen"),FString(TEXT("法力恢复，每秒自动恢复的法力值。在持久战中维持法力循环。来源：Intelligence + 等级")));

	// 移动速度：角色在地图上的移动快慢。决定走位、风筝、追击、逃跑的效率。通用战术属性
	// 来源：Agility
	GameplayTags.Attributes_Derived_MoveSpeed = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Derived.MoveSpeed"),FString(TEXT("移动速度，角色移动速率。影响走位/风筝/追击/逃跑效率。来源：Agility")));
	

	/** 灵属，属性克制关系木 → 土 → 雷 → 水 → 火 → 木 */
	// 亲和力同时代表「身份」和「抗性」：它抵抗克制链上它克的那一项，也放大了克制它的那一项。
	// 例：木亲和 → 抵抗土伤害（木克土），但受到火伤害增加（火克木）。
	GameplayTags.Attributes_Affinity_Wood= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Affinity.Wood"),FString(TEXT("木属性亲和力，抵抗土属性攻击，被火属性克制（受火伤害增加）")));
	GameplayTags.Attributes_Affinity_Earth= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Affinity.Earth"),FString(TEXT("土属性亲和力，抵抗雷属性攻击，被木属性克制（受木伤害增加）")));
	GameplayTags.Attributes_Affinity_Lightning= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Affinity.Lightning"),FString(TEXT("雷属性亲和力，抵抗水属性攻击，被土属性克制（受土伤害增加）")));
	GameplayTags.Attributes_Affinity_Water= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Affinity.Water"),FString(TEXT("水属性亲和力，抵抗火属性攻击，被雷属性克制（受雷伤害增加）")));
	GameplayTags.Attributes_Affinity_Fire= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Affinity.Fire"),FString(TEXT("火属性亲和力，抵抗木属性攻击，被水属性克制（受水伤害增加）")));
	
	
	/** 加成类型 */
	
	// 物理伤害
	GameplayTags.Damage_Bonus_Physical = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Damage.Bonus.Physical"),FString(TEXT("物理加成")));
	// 魔法伤害
	GameplayTags.Damage_Bonus_Magical = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Damage.Bonus.Magical"),FString(TEXT("魔法加成")));
	
	/** 伤害类型 */
	GameplayTags.Damage_Element_Wood= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Damage.Element.Wood"),FString(TEXT("木属性伤害，克制土，被火抵抗")));
	GameplayTags.Damage_Element_Earth= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Damage.Element.Earth"),FString(TEXT("土属性伤害，克制雷，被木抵抗")));
	GameplayTags.Damage_Element_Lightning= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Damage.Element.Lightning"),FString(TEXT("雷属性伤害，克制水，被土抵抗")));
	GameplayTags.Damage_Element_Water= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Damage.Element.Water"),FString(TEXT("水属性伤害，克制火，被雷抵抗")));
	GameplayTags.Damage_Element_Fire= UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Damage.Element.Fire"),FString(TEXT("火属性伤害，克制木，被水抵抗")));
	
	// 属性克制表：key = 伤害类型，value = 抵抗它的那项亲和力属性。
	// 克制链 木→土→雷→水→火→木 表示「前者克制后者」，所以「被谁抵抗」要反过来取：
	// 土伤害被木抵抗、雷伤害被土抵抗、水伤害被雷抵抗、火伤害被水抵抗、木伤害被火抵抗。
	// 结算端两项都用这张表：
	//  - value（抵抗者）= 受击者的减伤亲和（火伤害 → 水亲和）；
	//  - key 方向取反（被本元素克制的元素）= 受击者的弱点亲和（火克木 → 木亲和增伤火）。
	// 必须放在 Damage_Element_* 注册之后：在这里它们才是有效 tag，否则 5 个 key 全是空 tag。
	GameplayTags.DamageTypesToResistances.Add(GameplayTags.Damage_Element_Wood, GameplayTags.Attributes_Affinity_Fire);
	GameplayTags.DamageTypesToResistances.Add(GameplayTags.Damage_Element_Earth, GameplayTags.Attributes_Affinity_Wood);
	GameplayTags.DamageTypesToResistances.Add(GameplayTags.Damage_Element_Lightning, GameplayTags.Attributes_Affinity_Earth);
	GameplayTags.DamageTypesToResistances.Add(GameplayTags.Damage_Element_Water, GameplayTags.Attributes_Affinity_Lightning);
	GameplayTags.DamageTypesToResistances.Add(GameplayTags.Damage_Element_Fire, GameplayTags.Attributes_Affinity_Water);
	
	// 元素 → 自身亲和（用于「出手增伤」：打什么元素就吃施法者该元素的亲和）。
	// 注意这里的 value 必须是同一个元素：写成别的元素会让该元素的弱点判定失效、
	// 并让另一项亲和被同时当成抗性和弱点算两遍。
	GameplayTags.ElementAffinityPairs.Add(GameplayTags.Damage_Element_Wood, GameplayTags.Attributes_Affinity_Wood);
	GameplayTags.ElementAffinityPairs.Add(GameplayTags.Damage_Element_Earth, GameplayTags.Attributes_Affinity_Earth);
	GameplayTags.ElementAffinityPairs.Add(GameplayTags.Damage_Element_Lightning, GameplayTags.Attributes_Affinity_Lightning);
	GameplayTags.ElementAffinityPairs.Add(GameplayTags.Damage_Element_Water, GameplayTags.Attributes_Affinity_Water);
	GameplayTags.ElementAffinityPairs.Add(GameplayTags.Damage_Element_Fire, GameplayTags.Attributes_Affinity_Fire);

	/** 元属性 */
	GameplayTags.Attributes_Meta_IncomingXP = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Attributes.Meta.IncomingXP"), FString(TEXT("经验")));
	
	/** 攻击反馈 */
	
	// 攻击命中反馈
	GameplayTags.Effects_HitReact = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Effects.HitReact"),FString(TEXT("命中反馈")));
	// 死亡反馈
	GameplayTags.Effects_Death = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Effects.Death"),FString(TEXT("死亡")));
	
	
	GameplayTags.Abilities_None = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.None"), FString(TEXT("")));
	
	/** 能力标签,常用于AI行为树通过标签激活能力 */
	GameplayTags.Abilities_Attack_Melee = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Attack.Melee"), FString(TEXT("近战攻击")));
	
	GameplayTags.Abilities_Attack_Ranged = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Attack.Ranged"), FString(TEXT("远程攻击")));
	
	GameplayTags.Abilities_Summon = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Summon"), FString(TEXT("召唤")));
	
	GameplayTags.Abilities_Fire_FireBall = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Fire.FireBall"), FString(TEXT("火球")));
	
	GameplayTags.Abilities_Lightning_Electrocute = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Lightning.Electrocute"), FString(TEXT("电击")));
	
	
	GameplayTags.Abilities_HitReact = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.HitReact"), FString(TEXT("命中")));
	
	
	GameplayTags.Abilities_Status_Locked = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Status.Locked"), FString(TEXT("锁定")));
	
	GameplayTags.Abilities_Status_Eligible = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Status.Eligible"), FString(TEXT("可解锁")));
	
	GameplayTags.Abilities_Status_UnLocked = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Status.UnLocked"), FString(TEXT("已解锁")));
	
	GameplayTags.Abilities_Status_Equipped = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Status.Equipped"), FString(TEXT("已装备")));
	
	
	GameplayTags.Abilities_Type_Proactive = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Type.Proactive"), FString(TEXT("主动")));
	
	GameplayTags.Abilities_Type_Passive = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Type.Passive"), FString(TEXT("被动")));
	
	GameplayTags.Abilities_Type_None = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Abilities.Type.None"), FString(TEXT("")));
	
	
	/** 冷却标签 */
	GameplayTags.Cooldown_Fire_FireBall = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Cooldown.Fire.FireBall"), FString(TEXT("火球术冷却")));
	
	
	/** GameplayCue标签 */
	GameplayTags.GameplayCue_MeleeImpact = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("GameplayCue.MeleeImpact"), FString(TEXT("近战命中")));
	
	GameplayTags.GameplayCue_Damage = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("GameplayCue.Damage"), FString(TEXT("伤害")));
	
	
	/** Input Tags — 输入到技能的映射键（不参与 GE，纯"哪个键对应哪个技能"的标识） */
	GameplayTags.InputTag_LMB = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.LMB"), FString(TEXT("鼠标左键输入标签")));
	
	GameplayTags.InputTag_RMB = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.RMB"), FString(TEXT("鼠标右键键输入标签")));
	
	GameplayTags.InputTag_1 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.1"), FString(TEXT("数字1键输入标签")));
	
	GameplayTags.InputTag_2 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.2"), 
		FString(TEXT("数字2键输入标签")));
	
	GameplayTags.InputTag_3 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.3"), FString(TEXT("数字3键输入标签")));
	
	GameplayTags.InputTag_4 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.4"), FString(TEXT("数字4键输入标签")));
	
	GameplayTags.InputTag_Passive_1 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.Passive_1"), FString(TEXT("被动1标签")));
	
	GameplayTags.InputTag_Passive_2 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("InputTag.Passive_2"), FString(TEXT("被动2标签")));
	
	
	GameplayTags.Montage_Attack_1 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Montage.Attack.1"),FString(TEXT("用于攻击1的动画通知")));
	
	GameplayTags.Montage_Attack_2 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Montage.Attack.2"),FString(TEXT("用于攻击2的动画通知")));
	
	GameplayTags.Montage_Attack_3 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Montage.Attack.3"),FString(TEXT("用于攻击3的动画通知")));
	
	GameplayTags.Montage_Attack_4 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Montage.Attack.4"),FString(TEXT("用于攻击4的动画通知")));
	
	GameplayTags.Montage_Attack_5 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Montage.Attack.5"),FString(TEXT("用于攻击5的动画通知")));
	
	GameplayTags.Montage_Attack_6 = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Montage.Attack.6"),FString(TEXT("用于攻击6的动画通知")));
	
	GameplayTags.Montage_Attack_End = UGameplayTagsManager::Get().AddNativeGameplayTag(
		FName("Montage.Attack.End"),FString(TEXT("用于攻击结束动画通知")));
}
