#include "MometaGameState.h"
#include "Net/UnrealNetwork.h"

AMometaGameState::AMometaGameState()
{
	// 三人 + 怪物：4 个行动槽
}

void AMometaGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMometaGameState, TurnSlot);
	DOREPLIFETIME(AMometaGameState, RoundNumber);
	DOREPLIFETIME(AMometaGameState, CaptainIndex);
	DOREPLIFETIME(AMometaGameState, TeamBorrowLeft);
}

void AMometaGameState::AdvanceTurnSlot()
{
	if (HasAuthority())
	{
		TurnSlot = (TurnSlot + 1) % 4;
		if (TurnSlot == 0)
		{
			RoundNumber++; // 4 个行动槽一轮次
		}
	}
}

void AMometaGameState::OnRep_TurnSlot()
{
	// UI 侧响应刷新（回合归属指示）
}
