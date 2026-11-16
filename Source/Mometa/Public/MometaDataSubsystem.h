#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MometaTypes.h"
#include "MometaDataSubsystem.generated.h"

/**
 * 数据子系统：加载 Content/Raw/Data/*.json（与 UE Demo 同 schema）
 * 运行时把 JSON 解析进内存结构，供战斗/地图/UI 读取。
 * 数据来源：Mometa-Windows-Demo 数据层（9 份 JSON，含填坑包平衡回填）。
 */
UCLASS()
class MOMETA_API UMometaDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** 从目录加载全部 JSON（默认 <工程>/Data/Raw） */
	bool LoadAll(const FString& Directory);

	const TMap<FString, FCardDef>& GetCards() const { return Cards; }
	const TMap<FString, FEnemyDef>& GetEnemies() const { return Enemies; }
	const TMap<FString, FCharacterDef>& GetCharacters() const { return Characters; }
	const FMometaRules& GetRules() const { return Rules; }
	const TArray<FMapDef>& GetMaps() const { return Maps; }
	const TMap<FString, struct FEventDef>& GetEvents() const { return Events; }
	const TMap<FString, struct FPuzzleDef>& GetPuzzles() const { return Puzzles; }

	/** 初始牌库（基础牌 × 数量，rules.initial_base_deck） */
	TArray<FString> BuildBaseDeck() const;

private:
	bool LoadJsonFile(const FString& FileName, TSharedPtr<FJsonObject>& OutObject) const;
	bool LoadJsonArray(const FString& FileName, TArray<TSharedPtr<FJsonValue>>& OutArray) const;
	void ParseCards(const TArray<TSharedPtr<FJsonValue>>& Arr);
	void ParseEnemies(const TArray<TSharedPtr<FJsonValue>>& Arr);
	void ParseCharacters(const TSharedPtr<FJsonObject>& Root);
	void ParseRules(const TSharedPtr<FJsonObject>& Root);
	void ParseMaps(const TArray<TSharedPtr<FJsonValue>>& Arr);
	void ParseEvents(const TSharedPtr<FJsonObject>& Root);
	void ParsePuzzles(const TSharedPtr<FJsonObject>& Root);

	FString DataDir;
	TMap<FString, FCardDef> Cards;
	TMap<FString, FEnemyDef> Enemies;
	TMap<FString, FCharacterDef> Characters;
	TArray<FMapDef> Maps;
	TMap<FString, struct FEventDef> Events;
	TMap<FString, struct FPuzzleDef> Puzzles;
	FMometaRules Rules;
	TMap<FString, int32> BaseDeckCounts;
};
