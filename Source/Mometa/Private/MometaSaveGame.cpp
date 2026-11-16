#include "MometaSaveGame.h"
#include "Kismet/GameplayStatics.h"

const FString UMometaSaveGame::SlotName = TEXT("MometaRun");

UMometaSaveGame* UMometaSaveGame::LoadOrCreate()
{
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		if (UMometaSaveGame* Loaded = Cast<UMometaSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
		{
			return Loaded;
		}
	}
	return NewObject<UMometaSaveGame>();
}

bool UMometaSaveGame::SaveToSlot() const
{
	return UGameplayStatics::SaveGameToSlot(const_cast<UMometaSaveGame*>(this), SlotName, 0);
}
