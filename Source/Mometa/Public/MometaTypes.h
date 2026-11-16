#pragma once

#include "CoreMinimal.h"
#include "MometaTypes.generated.h"

// ====== 基础枚举（与 Demo 数据 schema 对齐） ======

/** 卡牌三类：战斗 / 决策 / 行动 */
UENUM(BlueprintType)
enum class ECardType : uint8
{
	Attack		UMETA(DisplayName = "战斗·攻"),
	Defense		UMETA(DisplayName = "战斗·守"),
	Decision	UMETA(DisplayName = "决策"),
	Action		UMETA(DisplayName = "行动")
};

/** 上/下/无标记 —— 能量积攒判定用（填坑包七·能量与标记） */
UENUM(BlueprintType)
enum class ECardDirection : uint8
{
	Up		UMETA(DisplayName = "上"),
	Down	UMETA(DisplayName = "下"),
	None	UMETA(DisplayName = "无")
};

/** effects 算子（Demo 数据 14 类，先实现战斗主干需要的） */
UENUM(BlueprintType)
enum class ECardOp : uint8
{
	Attack,
	Defense,
	Stance,
	NextRoll,
	Draw,
	Heal,
	Condition,
	NextAttack,
	HealBuff,
	NextDefense,
	Transform,
	Evidence,
	EmberTransfer,
	EmberDelay
};

/** 七类节点 */
UENUM(BlueprintType)
enum class ENodeType : uint8
{
	Battle,		// 战斗
	Event,		// 事件
	Crisis,		// 危机（精英）
	Altar,		// 时坛
	Puzzle,		// 秘境
	Clue,		// 线索
	Encounter	// 奇遇
};

// ====== 数据结构（对应 Content/Raw/Data/*.json） ======

/** 单条效果算子 */
USTRUCT(BlueprintType)
struct FCardEffect
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) ECardOp Op = ECardOp::Attack;
	UPROPERTY(BlueprintReadOnly) int32 Amount = 0;
	/** stance 等按地图分档的数值（一/二/三图，如 ±1/±3/±8） */
	UPROPERTY(BlueprintReadOnly) TArray<int32> ByMap;
	/** 条件类算子的参数文本 */
	UPROPERTY(BlueprintReadOnly) FString Param;
};

/** 卡牌定义 */
USTRUCT(BlueprintType)
struct FCardDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) FString CharacterId;
	UPROPERTY(BlueprintReadOnly) int32 Arcana = 0;		// 塔罗编号 0-21
	UPROPERTY(BlueprintReadOnly) ECardType Type = ECardType::Attack;
	UPROPERTY(BlueprintReadOnly) ECardDirection Direction = ECardDirection::None;
	UPROPERTY(BlueprintReadOnly) FString Description;
	UPROPERTY(BlueprintReadOnly) FString MDescription;
	UPROPERTY(BlueprintReadOnly) TArray<FCardEffect> Effects;
	UPROPERTY(BlueprintReadOnly) TArray<FCardEffect> MEffects;
};

/** 敌人行动（循环中的一步） */
USTRUCT(BlueprintType)
struct FEnemyMove
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Type;		// attack / guard / buff ...
	UPROPERTY(BlueprintReadOnly) int32 Value = 0;
	UPROPERTY(BlueprintReadOnly) FString Desc;
};

/** 敌人定义 */
USTRUCT(BlueprintType)
struct FEnemyDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) int32 HpSolo = 30;
	UPROPERTY(BlueprintReadOnly) int32 HpMulti = 60;
	UPROPERTY(BlueprintReadOnly) int32 Defense = 0;
	UPROPERTY(BlueprintReadOnly) TArray<FEnemyMove> Cycle;
	UPROPERTY(BlueprintReadOnly) FString Environment;
};

/** 角色定义 */
USTRUCT(BlueprintType)
struct FCharacterDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) FString Title;
	UPROPERTY(BlueprintReadOnly) FLinearColor Color = FLinearColor::White;
	UPROPERTY(BlueprintReadOnly) int32 Hp = 36;
	UPROPERTY(BlueprintReadOnly) int32 Attack = 3;
	UPROPERTY(BlueprintReadOnly) int32 Defense = 0;
	UPROPERTY(BlueprintReadOnly) FString Object;		// 意念物
	UPROPERTY(BlueprintReadOnly) FString Trait;			// 特性描述
	UPROPERTY(BlueprintReadOnly) TArray<FString> Deck;	// 专属牌 id
	UPROPERTY(BlueprintReadOnly) TArray<FString> BattleLines;
};

/** 规则参数（rules.json） */
USTRUCT(BlueprintType)
struct FMometaRules
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int32 SharedTurnSeconds = 90;	// 出牌时限（填坑包：T×9 上限）
	UPROPERTY(BlueprintReadOnly) int32 InitialDraw = 5;
	UPROPERTY(BlueprintReadOnly) int32 HandLimit = 8;
	UPROPERTY(BlueprintReadOnly) TArray<int32> DiceFaces;			// 4/6/8/12
	UPROPERTY(BlueprintReadOnly) int32 MaxDice = 3;
	UPROPERTY(BlueprintReadOnly) int32 FateMin = 1;
	UPROPERTY(BlueprintReadOnly) int32 FateMax = 36;
	UPROPERTY(BlueprintReadOnly) int32 FateUsesPerRun = 1;
	UPROPERTY(BlueprintReadOnly) int32 DodgeFaces = 12;
	UPROPERTY(BlueprintReadOnly) int32 EnergyMax = 100;
	UPROPERTY(BlueprintReadOnly) int32 MapsPerRun = 3;
	UPROPERTY(BlueprintReadOnly) int32 LayersPerMap = 12;
	UPROPERTY(BlueprintReadOnly) int32 PartySize = 3;
	UPROPERTY(BlueprintReadOnly) TArray<int32> DrawPerMap;			// 2/3/1
	UPROPERTY(BlueprintReadOnly) TArray<int32> StancePerMap;		// 1/3/5（max stance 档位数）
	UPROPERTY(BlueprintReadOnly) int32 AltarEnergy = 30;
	UPROPERTY(BlueprintReadOnly) int32 AltarHeal = 6;
};

/** 地图定义 */
USTRUCT(BlueprintType)
struct FMapDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) int32 Index = 0;
	UPROPERTY(BlueprintReadOnly) TArray<int32> TRange;			// T 值域
	UPROPERTY(BlueprintReadOnly) int32 DrawCount = 2;
	UPROPERTY(BlueprintReadOnly) TMap<ENodeType, int32> Weights;	// 七类节点权重
	UPROPERTY(BlueprintReadOnly) TArray<FString> BossPool;
};

/** 事件选项 */
USTRUCT(BlueprintType)
struct FEventChoice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString Text;
	UPROPERTY(BlueprintReadOnly) FString Risk;			// 甲/乙/丙
	UPROPERTY(BlueprintReadOnly) int32 PReward = 0;		// 概率：奖励
	UPROPERTY(BlueprintReadOnly) int32 PBattle = 0;
	UPROPERTY(BlueprintReadOnly) int32 PEmpty = 0;
};

/** 事件定义（events.json） */
USTRUCT(BlueprintType)
struct FEventDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) int32 MapIndex = 0;
	UPROPERTY(BlueprintReadOnly) FString Text;
	UPROPERTY(BlueprintReadOnly) TArray<FEventChoice> Choices;
	UPROPERTY(BlueprintReadOnly) int32 RewardCount = 1;
	UPROPERTY(BlueprintReadOnly) FString EnemyId;
};

/** 解谜定义（puzzles.json：jugs / logic / order 三型） */
USTRUCT(BlueprintType)
struct FPuzzleDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Id;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) FString Type;
	UPROPERTY(BlueprintReadOnly) FString Text;
	UPROPERTY(BlueprintReadOnly) TArray<int32> Capacities;	// jugs
	UPROPERTY(BlueprintReadOnly) int32 Target = 0;
	UPROPERTY(BlueprintReadOnly) int32 Answer = 0;			// jugs（数值答案）
	UPROPERTY(BlueprintReadOnly) FString AnswerText;		// logic/order（字母/序列答案）
	UPROPERTY(BlueprintReadOnly) int32 MaxAttempts = 2;
	UPROPERTY(BlueprintReadOnly) int32 Damage = 3;			// 失败伤害
};

// ====== 战斗内状态 ======

/** 单张在场牌（实例） */
USTRUCT()
struct FCardInstance
{
	GENERATED_BODY()

	FString DefId;
	bool bTorn = false;			// 撕牌：本场战斗已撕毁
	bool bFromBase = false;		// 是否基础牌
};

/** 三角牌序上一张牌类型（填坑包四：仅紧邻前一张，不跨回合） */
UENUM()
enum class ELastCardKind : uint8
{
	None,
	Combat,
	Decision,
	Action
};
