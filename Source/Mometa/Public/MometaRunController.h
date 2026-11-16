#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "MometaTypes.h"
#include "RunSystem.h"
#include "BattleSystem.h"
#include "TarotSystem.h"
#include "DiceLending.h"
#include "MometaRunController.generated.h"

class UMometaDataSubsystem;

/**
 * 局内流程控制器：地图 → 门扉 → 节点 →（战斗/事件/解谜/时坛/线索/奇遇）→ 奖励 → 下一扇门
 * 把 RunSystem（节点）与 BattleSystem（战斗）串成闭环；持有 TarotSystem / DiceLending。
 */
UCLASS()
class MOMETA_API UMometaRunController : public UObject
{
	GENERATED_BODY()

public:
	/** 开一局：选角色、建牌库、进第一图第一层 */
	bool StartRun(const FString& CharacterId, int32 Seed);

	// ---- 门扉与节点 ----
	/** 当前层的 3 个候选门扉 */
	TArray<FMometaRunSystem::FNodeCandidate> GetDoors() const;
	/** 选门进入；返回该节点要处理的内容（事件 id / 解谜 id / 敌人 id 等） */
	struct FNodeEntry
	{
		ENodeType Type = ENodeType::Battle;
		FString EventId;
		FString PuzzleId;
		TArray<FString> EnemyIds;
		FString Label;
	};
	FNodeEntry EnterDoor(int32 DoorIndex);

	// ---- 各节点结算（调用方按 Type 分发） ----
	FMometaRunSystem::EEventOutcome ResolveEvent(const FString& EventId, int32 ChoiceIndex);
	FMometaRunSystem::FPuzzleSession BeginPuzzle(const FString& PuzzleId) const;
	bool PuzzleJugOp(FMometaRunSystem::FPuzzleSession& S, const FString& Op, int32 A, int32 B);
	bool PuzzleSubmit(FMometaRunSystem::FPuzzleSession& S, int32 Answer);
	FMometaRunSystem::FAltarResult ResolveAltar(FMometaRunSystem::EAltarPick Pick);
	TArray<FString> RollReward(const TArray<FString>& PoolOverride = {}) const;
	void TakeRewardCard(const FString& CardId);	// INDEX 式：空串=放弃
	int32 ResolveClue();

	// ---- 战斗 ----
	FMometaBattleSystem::FBattleInit MakeBattle(const TArray<FString>& EnemyIds) const;
	FMometaBattleSystem& Battle() { return BattleSys; }
	void OnBattleEnded(bool bPlayerWin);

	// ---- 状态 ----
	const FMometaRunSystem::FRunState& GetState() const { return RunState; }
	FMometaTarotSystem& Tarot() { return TarotSys; }
	FMometaDiceLending& Lending() { return LendSys; }
	int32 GetPlayerHp() const { return BattleSys.GetPlayerHp(); }
	bool IsRunOver() const;

	// M 形态特性等级（填坑包：M=提升特性等级）
	int32 GetTraitLevel() const { return 1 + TarotSys.GetTraitLevelBonus(); }

private:
	UPROPERTY() TObjectPtr<UMometaDataSubsystem> Data;
	FMometaRunSystem RunSys;
	FMometaBattleSystem BattleSys;
	FMometaTarotSystem TarotSys;
	FMometaDiceLending LendSys;
	FMometaRunSystem::FRunState RunState;
	FString CharId;
	mutable int32 SeedCounter = 0;
	int32 NextSeed() const { return ++SeedCounter * 7919 + 13; }
};
