#include "MometaDataSubsystem.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void UMometaDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// 默认数据目录：<工程>/Data/Raw
	LoadAll(FPaths::ProjectDir() / TEXT("Data/Raw"));
}

bool UMometaDataSubsystem::LoadJsonFile(const FString& FileName, TSharedPtr<FJsonObject>& OutObject) const
{
	FString Raw;
	if (!FFileHelper::LoadFileToString(Raw, *(DataDir / FileName))) return false;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw);
	return FJsonSerializer::Deserialize(Reader, OutObject) && OutObject.IsValid();
}

bool UMometaDataSubsystem::LoadJsonArray(const FString& FileName, TArray<TSharedPtr<FJsonValue>>& OutArray) const
{
	FString Raw;
	if (!FFileHelper::LoadFileToString(Raw, *(DataDir / FileName))) return false;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw);
	return FJsonSerializer::Deserialize(Reader, OutArray);
}

bool UMometaDataSubsystem::LoadAll(const FString& Directory)
{
	DataDir = Directory;

	// cards.json —— 对象字典
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("cards.json"), Root)) return false;
		TArray<TSharedPtr<FJsonValue>> Tmp;
		for (const auto& Pair : Root->Values)
		{
			FCardDef Def;
			const TSharedPtr<FJsonObject> O = Pair.Value->AsObject();
			Def.Id = O->GetStringField(TEXT("id"));
			Def.Name = O->GetStringField(TEXT("name"));
			Def.CharacterId = O->GetStringField(TEXT("character_id"));
			Def.Arcana = (int32)O->GetNumberField(TEXT("arcana"));
			const FString Type = O->GetStringField(TEXT("type"));
			Def.Type = Type == TEXT("decision") ? ECardType::Decision
				: Type == TEXT("action") ? ECardType::Action
				: Type == TEXT("defense") ? ECardType::Defense : ECardType::Attack;
			const FString DirStr = O->GetStringField(TEXT("direction"));
			Def.Direction = DirStr == TEXT("up") ? ECardDirection::Up
				: DirStr == TEXT("down") ? ECardDirection::Down : ECardDirection::None;
			Def.Description = O->GetStringField(TEXT("description"));
			Def.MDescription = O->GetStringField(TEXT("m_description"));

			auto ParseEffects = [](const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, TArray<FCardEffect>& Out)
			{
				const TArray<TSharedPtr<FJsonValue>>* Arr;
				if (!Obj->TryGetArrayField(Field, Arr)) return;
				for (const auto& V : *Arr)
				{
					const TSharedPtr<FJsonObject> E = V->AsObject();
					FCardEffect Fx;
					const FString Op = E->GetStringField(TEXT("op"));
					Fx.Op = Op == TEXT("defense") ? ECardOp::Defense
						: Op == TEXT("stance") ? ECardOp::Stance
						: Op == TEXT("draw") ? ECardOp::Draw
						: Op == TEXT("heal") ? ECardOp::Heal
						: Op == TEXT("next_roll") ? ECardOp::NextRoll
						: Op == TEXT("next_attack") ? ECardOp::NextAttack
						: Op == TEXT("transform") ? ECardOp::Transform
						: ECardOp::Attack;
					if (E->HasField(TEXT("amount"))) Fx.Amount = (int32)E->GetNumberField(TEXT("amount"));
					const TArray<TSharedPtr<FJsonValue>>* ByMap;
					if (E->TryGetArrayField(TEXT("by_map"), ByMap))
					{
						for (const auto& N : *ByMap) Fx.ByMap.Add((int32)N->AsNumber());
					}
					Out.Add(Fx);
				}
			};
			ParseEffects(O, TEXT("effects"), Def.Effects);
			ParseEffects(O, TEXT("m_effects"), Def.MEffects);
			Cards.Add(Def.Id, Def);
		}
	}

	// enemies.json —— 对象字典
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("enemies.json"), Root)) return false;
		for (const auto& Pair : Root->Values)
		{
			const TSharedPtr<FJsonObject> O = Pair.Value->AsObject();
			FEnemyDef Def;
			Def.Id = O->GetStringField(TEXT("id"));
			Def.Name = O->GetStringField(TEXT("name"));
			Def.HpSolo = (int32)O->GetNumberField(TEXT("hp_solo"));
			Def.HpMulti = (int32)O->GetNumberField(TEXT("hp_multi"));
			Def.Defense = (int32)O->GetNumberField(TEXT("defense"));
			Def.Environment = O->GetStringField(TEXT("environment"));
			const TArray<TSharedPtr<FJsonValue>>* Cycle;
			if (O->TryGetArrayField(TEXT("cycle"), Cycle))
			{
				for (const auto& V : *Cycle)
				{
					const TSharedPtr<FJsonObject> M = V->AsObject();
					FEnemyMove Move;
					Move.Type = M->GetStringField(TEXT("type"));
					if (M->HasField(TEXT("value"))) Move.Value = (int32)M->GetNumberField(TEXT("value"));
					if (M->HasField(TEXT("desc"))) Move.Desc = M->GetStringField(TEXT("desc"));
					Def.Cycle.Add(Move);
				}
			}
			Enemies.Add(Def.Id, Def);
		}
	}

	// characters.json —— 对象字典
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("characters.json"), Root)) return false;
		for (const auto& Pair : Root->Values)
		{
			const TSharedPtr<FJsonObject> O = Pair.Value->AsObject();
			FCharacterDef Def;
			Def.Id = O->GetStringField(TEXT("id"));
			Def.Name = O->GetStringField(TEXT("name"));
			Def.Title = O->GetStringField(TEXT("title"));
			Def.Hp = (int32)O->GetNumberField(TEXT("max_hp"));
			Def.Attack = (int32)O->GetNumberField(TEXT("attack"));
			Def.Defense = (int32)O->GetNumberField(TEXT("defense"));
			Def.Object = O->GetStringField(TEXT("object"));
			Def.Trait = O->GetStringField(TEXT("trait"));
			// 代表色 #RRGGBB
			const FString Hex = O->GetStringField(TEXT("color")).Replace(TEXT("#"), TEXT(""));
			if (Hex.Len() >= 6)
			{
				const FColor C = FColor::FromHex(Hex);
				Def.Color = FLinearColor(C);
			}
			const TArray<TSharedPtr<FJsonValue>>* Arr;
			if (O->TryGetArrayField(TEXT("cards"), Arr))
				for (const auto& V : *Arr) Def.Deck.Add(V->AsString());
			if (O->TryGetArrayField(TEXT("battle_lines"), Arr))
				for (const auto& V : *Arr) Def.BattleLines.Add(V->AsString());
			Characters.Add(Def.Id, Def);
		}
	}

	// rules.json
	{
		TSharedPtr<FJsonObject> O;
		if (!LoadJsonFile(TEXT("rules.json"), O)) return false;
		Rules.SharedTurnSeconds = (int32)O->GetNumberField(TEXT("shared_turn_seconds"));
		Rules.InitialDraw = (int32)O->GetNumberField(TEXT("initial_draw"));
		Rules.HandLimit = (int32)O->GetNumberField(TEXT("hand_limit"));
		Rules.MaxDice = (int32)O->GetNumberField(TEXT("max_dice"));
		Rules.FateMin = (int32)O->GetNumberField(TEXT("fate_min"));
		Rules.FateMax = (int32)O->GetNumberField(TEXT("fate_max"));
		Rules.FateUsesPerRun = (int32)O->GetNumberField(TEXT("fate_uses_per_run"));
		Rules.DodgeFaces = (int32)O->GetNumberField(TEXT("dodge_faces"));
		Rules.EnergyMax = (int32)O->GetNumberField(TEXT("energy_max"));
		Rules.MapsPerRun = (int32)O->GetNumberField(TEXT("maps_per_run"));
		Rules.LayersPerMap = (int32)O->GetNumberField(TEXT("layers_per_map"));
		Rules.PartySize = (int32)O->GetNumberField(TEXT("party_size"));
		Rules.AltarEnergy = (int32)O->GetNumberField(TEXT("altar_energy"));
		Rules.AltarHeal = (int32)O->GetNumberField(TEXT("altar_heal"));
		const TArray<TSharedPtr<FJsonValue>>* Arr;
		if (O->TryGetArrayField(TEXT("dice_faces"), Arr))
			for (const auto& V : *Arr) Rules.DiceFaces.Add((int32)V->AsNumber());
		if (O->TryGetArrayField(TEXT("draw_per_map"), Arr))
			for (const auto& V : *Arr) Rules.DrawPerMap.Add((int32)V->AsNumber());
		if (O->TryGetArrayField(TEXT("stance_per_map"), Arr))
			for (const auto& V : *Arr) Rules.StancePerMap.Add((int32)V->AsNumber());
		// 初始牌库
		const TSharedPtr<FJsonObject>* DeckObj;
		if (O->TryGetObjectField(TEXT("initial_base_deck"), DeckObj))
		{
			for (const auto& P : (*DeckObj)->Values)
			{
				BaseDeckCounts.Add(FString(P.Key), (int32)P.Value->AsNumber());
			}
		}
	}

	// maps.json —— 数组
	{
		TArray<TSharedPtr<FJsonValue>> Arr;
		if (!LoadJsonArray(TEXT("maps.json"), Arr)) return false;
		for (const auto& V : Arr)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			FMapDef Def;
			Def.Id = O->GetStringField(TEXT("id"));
			Def.Name = O->GetStringField(TEXT("name"));
			Def.Index = (int32)O->GetNumberField(TEXT("index"));
			Def.DrawCount = (int32)O->GetNumberField(TEXT("draw_count"));
			const TArray<TSharedPtr<FJsonValue>>* A2;
			if (O->TryGetArrayField(TEXT("t_range"), A2))
				for (const auto& N : *A2) Def.TRange.Add((int32)N->AsNumber());
			if (O->TryGetArrayField(TEXT("boss_pool"), A2))
				for (const auto& N : *A2) Def.BossPool.Add(N->AsString());
			const TSharedPtr<FJsonObject>* W;
			if (O->TryGetObjectField(TEXT("weights"), W))
			{
				auto ToNode = [](const FString& S)->ENodeType
				{
					return S == TEXT("event") ? ENodeType::Event
						: S == TEXT("crisis") ? ENodeType::Crisis
						: S == TEXT("altar") ? ENodeType::Altar
						: S == TEXT("puzzle") ? ENodeType::Puzzle
						: S == TEXT("clue") ? ENodeType::Clue
						: S == TEXT("encounter") ? ENodeType::Encounter
						: ENodeType::Battle;
				};
				for (const auto& P : (*W)->Values)
				{
					Def.Weights.Add(ToNode(FString(P.Key)), (int32)P.Value->AsNumber());
				}
			}
			Maps.Add(Def);
		}
	}

	// events.json —— 对象字典
	{
		TSharedPtr<FJsonObject> Root;
		if (LoadJsonFile(TEXT("events.json"), Root))
		{
			ParseEvents(Root);
		}
	}

	// puzzles.json —— 对象字典
	{
		TSharedPtr<FJsonObject> Root;
		if (LoadJsonFile(TEXT("puzzles.json"), Root))
		{
			ParsePuzzles(Root);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Mometa] 数据加载完成：%d 牌 / %d 敌 / %d 角 / %d 图 / %d 事件 / %d 解谜"),
		Cards.Num(), Enemies.Num(), Characters.Num(), Maps.Num(), Events.Num(), Puzzles.Num());
	return true;
}

void UMometaDataSubsystem::ParseEvents(const TSharedPtr<FJsonObject>& Root)
{
	for (const auto& Pair : Root->Values)
	{
		const TSharedPtr<FJsonObject> O = Pair.Value->AsObject();
		FEventDef Def;
		Def.Id = O->GetStringField(TEXT("id"));
		Def.Name = O->GetStringField(TEXT("name"));
		Def.MapIndex = (int32)O->GetNumberField(TEXT("map_index"));
		Def.Text = O->GetStringField(TEXT("text"));
		if (O->HasField(TEXT("reward_count"))) Def.RewardCount = (int32)O->GetNumberField(TEXT("reward_count"));
		if (O->HasField(TEXT("enemy_id"))) Def.EnemyId = O->GetStringField(TEXT("enemy_id"));
		const TArray<TSharedPtr<FJsonValue>>* Arr;
		if (O->TryGetArrayField(TEXT("choices"), Arr))
		{
			for (const auto& V : *Arr)
			{
				const TSharedPtr<FJsonObject> C = V->AsObject();
				FEventChoice Ch;
				Ch.Id = C->GetStringField(TEXT("id"));
				Ch.Text = C->GetStringField(TEXT("text"));
				Ch.Risk = C->GetStringField(TEXT("risk"));
				const TSharedPtr<FJsonObject>* P;
				if (C->TryGetObjectField(TEXT("probabilities"), P))
				{
					Ch.PReward = (int32)(*P)->GetNumberField(TEXT("reward"));
					Ch.PBattle = (int32)(*P)->GetNumberField(TEXT("battle"));
					Ch.PEmpty = (int32)(*P)->GetNumberField(TEXT("empty"));
				}
				Def.Choices.Add(Ch);
			}
		}
		Events.Add(Def.Id, Def);
	}
}

void UMometaDataSubsystem::ParsePuzzles(const TSharedPtr<FJsonObject>& Root)
{
	for (const auto& Pair : Root->Values)
	{
		const TSharedPtr<FJsonObject> O = Pair.Value->AsObject();
		FPuzzleDef Def;
		Def.Id = O->GetStringField(TEXT("id"));
		Def.Name = O->GetStringField(TEXT("name"));
		Def.Type = O->GetStringField(TEXT("type"));
		Def.Text = O->GetStringField(TEXT("text"));
		if (O->HasField(TEXT("target"))) Def.Target = (int32)O->GetNumberField(TEXT("target"));
		// answer 可能是数字（jugs）也可能是字符串（logic/order）
		double AnswerNum = 0.0;
		if (O->TryGetNumberField(TEXT("answer"), AnswerNum))
		{
			Def.Answer = (int32)AnswerNum;
		}
		else
		{
			Def.AnswerText = O->GetStringField(TEXT("answer"));
		}
		if (O->HasField(TEXT("max_attempts"))) Def.MaxAttempts = (int32)O->GetNumberField(TEXT("max_attempts"));
		if (O->HasField(TEXT("damage"))) Def.Damage = (int32)O->GetNumberField(TEXT("damage"));
		const TArray<TSharedPtr<FJsonValue>>* Arr;
		if (O->TryGetArrayField(TEXT("capacities"), Arr))
			for (const auto& V : *Arr) Def.Capacities.Add((int32)V->AsNumber());
		Puzzles.Add(Def.Id, Def);
	}
}

TArray<FString> UMometaDataSubsystem::BuildBaseDeck() const
{
	TArray<FString> Out;
	for (const auto& Pair : BaseDeckCounts)
	{
		for (int32 i = 0; i < Pair.Value; ++i) Out.Add(Pair.Key);
	}
	return Out;
}
