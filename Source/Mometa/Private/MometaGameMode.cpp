#include "MometaGameMode.h"
#include "MometaDataSubsystem.h"
#include "MometaWidgets.h"
#include "Kismet/GameplayStatics.h"

void AMometaGameMode::BeginPlay()
{
	Super::BeginPlay();

	UMometaDataSubsystem* Data = GetGameInstance()->GetSubsystem<UMometaDataSubsystem>();
	if (!Data || Data->GetCards().Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("[Mometa] 数据未加载，无法开始"));
		return;
	}

	// 纵切：直接起一场战斗 + 挂 UI
	StartTestBattle(TEXT("wen_sheng"), TEXT("flood_01"), 0);

	BattleUI = CreateWidget<UMometaBattleWidget>(GetWorld()->GetFirstPlayerController(), UMometaBattleWidget::StaticClass());
	UE_LOG(LogTemp, Log, TEXT("[Mometa] BattleUI=%p"), BattleUI.Get());
	if (BattleUI)
	{
		BattleUI->AddToViewport(10);
		UE_LOG(LogTemp, Log, TEXT("[Mometa] AddToViewport done, inViewport=%d"), (int32)BattleUI->IsInViewport());
		if (UMometaHandWidget* Hand = BattleUI->GetHand())
		{
			Hand->OnCardPicked.AddDynamic(this, &AMometaGameMode::OnCardPicked);
			Hand->OnEndTurn.AddDynamic(this, &AMometaGameMode::OnEndTurn);
		}
		RefreshUI();
	}
}

FMometaBattleSystem::FBattleInit AMometaGameMode::BuildBattleInit(const FString& CharacterId, const FString& EnemyId, int32 MapIndex) const
{
	FMometaBattleSystem::FBattleInit Init;
	const UMometaDataSubsystem* Data = GetGameInstance()->GetSubsystem<UMometaDataSubsystem>();

	if (const FCharacterDef* C = Data->GetCharacters().Find(CharacterId))
	{
		Init.PlayerHp = C->Hp;
		Init.PlayerAttackAttr = C->Attack;
		Init.PlayerDefenseAttr = C->Defense;
	}
	if (const FEnemyDef* E = Data->GetEnemies().Find(EnemyId))
	{
		Init.EnemyHp = E->HpSolo;
		Init.EnemyDefense = E->Defense;
		Init.EnemyCycle = E->Cycle;
	}
	Init.MapIndex = MapIndex;
	if (Data->GetMaps().IsValidIndex(MapIndex))
	{
		const FMapDef& M = Data->GetMaps()[MapIndex];
		Init.TRange = M.TRange.Num() ? FMath::Clamp(M.TRange[0], 3, 10) : 4;
	}
	Init.Seed = FMath::Rand();
	return Init;
}

void AMometaGameMode::StartTestBattle(const FString& CharacterId, const FString& EnemyId, int32 MapIndex)
{
	const UMometaDataSubsystem* Data = GetGameInstance()->GetSubsystem<UMometaDataSubsystem>();
	if (!Data) return;

	Battle.Init(BuildBattleInit(CharacterId, EnemyId, MapIndex));
	CurrentMapIndex = MapIndex;

	// 构建牌库：基础牌 + 角色专属前 2 张（starter_cards）
	TArray<FString> BaseDeck = Data->BuildBaseDeck();
	TArray<FString> CharDeck;
	if (const FCharacterDef* C = Data->GetCharacters().Find(CharacterId))
	{
		CharDeck = C->Deck.Num() >= 2 ? TArray<FString>({ C->Deck[0], C->Deck[1] }) : C->Deck;
	}
	Battle.Cards().InitRun(BaseDeck, CharDeck, Data->GetCards(), FMath::Rand());
	Battle.StartBattle(5);

	const FMometaBattleSystem::FBattleInit Init = BuildBattleInit(CharacterId, EnemyId, MapIndex);
	MaxPlayerHp = Init.PlayerHp;
	MaxEnemyHp = Init.EnemyHp;

	UE_LOG(LogTemp, Log, TEXT("[Mometa] 战斗开始 %s vs %s | 玩家HP %d 敌HP %d 手牌 %d"),
		*CharacterId, *EnemyId, Battle.GetPlayerHp(), Battle.GetEnemyHp(), Battle.Cards().GetHand().Num());
}

void AMometaGameMode::OnCardPicked(int32 HandIndex)
{
	FString Error;
	if (!Battle.TryPlayCard(HandIndex, Error))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Mometa] 出牌失败：%s"), *Error);
		if (BattleUI) BattleUI->SetInfo(Error);
		return;
	}
	RefreshUI();
}

void AMometaGameMode::OnEndTurn()
{
	if (Battle.IsBattleOver()) return;

	// 敌方回合：意图 → 攻防投骰 → 反应窗口（纵切先自动跳过回避）→ 落伤害 → 回到玩家回合
	const FEnemyMove Move = Battle.PeekEnemyMove();
	Battle.BeginEnemyAttack(false, 0);
	const FMometaBattleSystem::EDodgeResult Dodge = Battle.ResolveDodge(false);
	const int32 Dmg = Battle.ApplyEnemyDamage(Dodge);

	if (!Battle.IsBattleOver())
	{
		const UMometaDataSubsystem* Data = GetGameInstance()->GetSubsystem<UMometaDataSubsystem>();
		const int32 Draw = Data && Data->GetRules().DrawPerMap.IsValidIndex(CurrentMapIndex)
			? Data->GetRules().DrawPerMap[CurrentMapIndex] : 2;
		Battle.BeginPlayerTurn(Draw);
	}
	RefreshUI();
	if (BattleUI)
	{
		BattleUI->SetInfo(FString::Printf(TEXT("敌方[%s]→我方受伤 %d%s"),
			*Move.Type, Dmg, Battle.IsBattleOver() ? (Battle.IsPlayerWin() ? TEXT(" · 胜利") : TEXT(" · 失败")) : TEXT("")));
	}
}

void AMometaGameMode::RefreshUI()
{
	if (!BattleUI) return;
	UMometaDataSubsystem* Data = GetGameInstance()->GetSubsystem<UMometaDataSubsystem>();
	const int32 Energy = 0; // 能量接 TarotSystem 后回填
	const int32 EnergyMax = Data ? Data->GetRules().EnergyMax : 100;
	const int32 T = Battle.GetPlaysLeft();
	BattleUI->SetPlayer(Battle.GetPlayerHp(), MaxPlayerHp, Energy, EnergyMax, T);

	const FEnemyMove Move = Battle.PeekEnemyMove();
	BattleUI->SetEnemy(TEXT("敌人"), Battle.GetEnemyHp(), MaxEnemyHp, Move.Desc.IsEmpty() ? Move.Type : Move.Desc);

	if (UMometaHandWidget* Hand = BattleUI->GetHand())
	{
		TArray<FString> Names;
		for (const FCardInstance& C : Battle.Cards().GetHand())
		{
			Names.Add(C.DefId);
		}
		Hand->SetHand(Names);
		Hand->SetPileCounts(Battle.Cards().GetDrawCount(), Battle.Cards().GetDiscardCount(), Battle.Cards().GetTornCount());
	}
}
