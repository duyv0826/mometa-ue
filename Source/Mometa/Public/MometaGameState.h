#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MometaGameState.generated.h"

/**
 * 联机游戏状态（复制骨架）——填坑包九·流程与权限：
 *  - 三人回合序（轮次=4 个行动槽的完整循环）
 *  - 队长制：门扉/事件由队长决定（每张图开始轮流出队长）
 *  - 信息公开：血量/能量/已点亮符/回避骰状态/保留点数；私有：手牌/骰子明细
 *  - 全队借点次数 3 次/场
 * 网络会话（匹配/房间）接 OnlineSubsystem NULL（局域网）/ Steam 后续接入。
 */
UCLASS()
class MOMETA_API AMometaGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AMometaGameState();

	/** 当前行动槽：0=怪物 1/2/3=玩家（轮次内循环） */
	UPROPERTY(ReplicatedUsing = OnRep_TurnSlot, BlueprintReadOnly)
	int32 TurnSlot = 0;

	/** 当前轮次号（独立计数） */
	UPROPERTY(Replicated, BlueprintReadOnly)
	int32 RoundNumber = 0;

	/** 当前队长玩家索引（0-2，轮流出任） */
	UPROPERTY(Replicated, BlueprintReadOnly)
	int32 CaptainIndex = 0;

	/** 全队共享借点剩余次数（公开信息） */
	UPROPERTY(Replicated, BlueprintReadOnly)
	int32 TeamBorrowLeft = 3;

	/** 服务器推进到下一个行动槽 */
	void AdvanceTurnSlot();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION() void OnRep_TurnSlot();
};
