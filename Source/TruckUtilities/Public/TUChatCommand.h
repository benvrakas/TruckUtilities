#pragma once

#include "CoreMinimal.h"
#include "Command/ChatCommandInstance.h"
#include "TUChatCommand.generated.h"

// /trk refuel <fuel>: fills the fuel slot of every truck, tractor and explorer in the world with the named fuel, taking it from the player's inventory.
UCLASS()
class TRUCKUTILITIES_API ATUChatCommand : public AChatCommandInstance
{
	GENERATED_BODY()

public:
	ATUChatCommand();

	virtual EExecutionStatus ExecuteCommand_Implementation(UCommandSender* Sender, const TArray<FString>& Arguments, const FString& Label) override;
};
