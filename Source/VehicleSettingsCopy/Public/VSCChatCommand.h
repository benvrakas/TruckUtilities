#pragma once

#include "CoreMinimal.h"
#include "Command/ChatCommandInstance.h"
#include "VSCChatCommand.generated.h"

// /refuel <fuel>: fills the fuel slot of every truck, tractor and explorer in the world with the named fuel, taking it from the player's inventory.
UCLASS()
class VEHICLESETTINGSCOPY_API AVSCChatCommand : public AChatCommandInstance
{
	GENERATED_BODY()

public:
	AVSCChatCommand();

	virtual EExecutionStatus ExecuteCommand_Implementation(UCommandSender* Sender, const TArray<FString>& Arguments, const FString& Label) override;
};
