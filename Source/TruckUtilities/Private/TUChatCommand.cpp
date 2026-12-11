#include "TUChatCommand.h"
#include "TruckUtilities.h"
#include "TUFuel.h"
#include "Command/CommandSender.h"
#include "EngineUtils.h"
#include "FGCharacterPlayer.h"
#include "FGInventoryComponent.h"
#include "FGPlayerController.h"
#include "Resources/FGItemDescriptor.h"
#include "WheeledVehicles/FGWheeledVehicle.h"

namespace
{
	// Returns the item class in Inventory whose name best matches Query (exact, then prefix, then contained), or nullptr.
	TSubclassOf<UFGItemDescriptor> FindItemByName(const UFGInventoryComponent* Inventory, const FString& Query, TArray<FString>& OutAmbiguous)
	{
		TMap<TSubclassOf<UFGItemDescriptor>, FString> Names;
		for (int32 Index = 0; Index < Inventory->GetSizeLinear(); ++Index)
		{
			FInventoryStack Stack;
			if (Inventory->GetStackFromIndex(Index, Stack) && Stack.HasItems())
			{
				Names.Add(Stack.Item.GetItemClass(), UFGItemDescriptor::GetItemName(Stack.Item.GetItemClass()).ToString());
			}
		}
		for (int32 Rank = 0; Rank < 3; ++Rank)
		{
			TArray<TSubclassOf<UFGItemDescriptor>> Matches;
			for (const TPair<TSubclassOf<UFGItemDescriptor>, FString>& Pair : Names)
			{
				const bool bMatch = Rank == 0 ? Pair.Value.Equals(Query, ESearchCase::IgnoreCase)
					: Rank == 1 ? Pair.Value.StartsWith(Query, ESearchCase::IgnoreCase) : Pair.Value.Contains(Query, ESearchCase::IgnoreCase);
				if (bMatch)
				{
					Matches.Add(Pair.Key);
				}
			}
			if (Matches.Num() == 1)
			{
				return Matches[0];
			}
			if (Matches.Num() > 1)
			{
				for (const TSubclassOf<UFGItemDescriptor>& Match : Matches)
				{
					OutAmbiguous.Add(Names[Match]);
				}
				return nullptr;
			}
		}
		return nullptr;
	}
}

ATUChatCommand::ATUChatCommand()
{
	CommandName = TEXT("trk");
	MinNumberOfArguments = 2;
	bOnlyUsableByPlayer = true;
	Usage = NSLOCTEXT("TruckUtilities", "RefuelUsage", "/trk refuel <fuel name>   (fills every truck, tractor and explorer's fuel slot from your inventory; e.g. /trk refuel Coal)");
}

EExecutionStatus ATUChatCommand::ExecuteCommand_Implementation(UCommandSender* Sender, const TArray<FString>& Arguments, const FString& Label)
{
	if (!Arguments[0].Equals(TEXT("refuel"), ESearchCase::IgnoreCase))
	{
		Sender->SendChatMessage(FString::Printf(TEXT("Unknown /trk command \"%s\". Usage: %s"), *Arguments[0], *Usage.ToString()), FLinearColor::Red);
		return EExecutionStatus::BAD_ARGUMENTS;
	}
	AFGPlayerController* Controller = Sender ? Sender->GetPlayer() : nullptr;
	const AFGCharacterPlayer* Player = Controller ? Cast<AFGCharacterPlayer>(Controller->GetControlledCharacter()) : nullptr;
	UFGInventoryComponent* Inventory = Player ? Player->GetInventory() : nullptr;
	UWorld* World = GetWorld();
	if (!Inventory || !World)
	{
		Sender->SendChatMessage(TEXT("Refuel: no player inventory to take fuel from."), FLinearColor::Red);
		return EExecutionStatus::UNCOMPLETED;
	}
	const FString Query = FString::Join(TArray<FString>(Arguments.GetData() + 1, Arguments.Num() - 1), TEXT(" "));
	TArray<FString> Ambiguous;
	const TSubclassOf<UFGItemDescriptor> FuelClass = FindItemByName(Inventory, Query, Ambiguous);
	if (!FuelClass)
	{
		Sender->SendChatMessage(Ambiguous.Num() > 0
			? FString::Printf(TEXT("Refuel: \"%s\" matches several items in your inventory: %s."), *Query, *FString::Join(Ambiguous, TEXT(", ")))
			: FString::Printf(TEXT("Refuel: you have no item called \"%s\"."), *Query), FLinearColor::Red);
		return EExecutionStatus::UNCOMPLETED;
	}

	int32 Refuelled = 0, AlreadyFull = 0, Refused = 0, Items = 0, Total = 0;
	bool bOutOfFuel = false;
	for (TActorIterator<AFGWheeledVehicle> It(World); It; ++It)
	{
		UFGInventoryComponent* Fuel = It->GetFuelInventory();
		if (!Fuel)
		{
			continue;
		}
		++Total;
		if (!Fuel->IsItemAllowed(FuelClass, 0))
		{
			++Refused;
			continue;
		}
		if (Inventory->GetNumItems(FuelClass) <= 0)
		{
			bOutOfFuel = true;
			continue;
		}
		FText Outcome;
		const int32 Added = TUFuel::FillFuelSlot(Fuel, Inventory, FuelClass, Outcome);
		Added > 0 ? ++Refuelled : ++AlreadyFull;
		Items += Added;
	}
	const FString Name = UFGItemDescriptor::GetItemName(FuelClass).ToString();
	UE_LOG(LogTruckUtilities, Log, TEXT("/trk refuel %s: %d vehicles, %d refuelled with %d items, %d already full, %d can't use it, out of fuel %d"),
		*Name, Total, Refuelled, Items, AlreadyFull, Refused, bOutOfFuel);
	Sender->SendChatMessage(FString::Printf(TEXT("Refuel with %s: %d of %d vehicles refuelled (%d items used), %d already full%s%s."), *Name, Refuelled, Total, Items, AlreadyFull,
		Refused > 0 ? *FString::Printf(TEXT(", %d can't use it"), Refused) : TEXT(""),
		bOutOfFuel ? TEXT(", you ran out of it before the rest"): TEXT("")));
	return EExecutionStatus::COMPLETED;
}
