#include "TURemoteCallObject.h"
#include "TruckUtilities.h"
#include "TUFuel.h"
#include "FGCharacterPlayer.h"
#include "FGInventoryComponent.h"
#include "FGPlayerController.h"
#include "Resources/FGItemDescriptor.h"
#include "UI/FGGameUI.h"
#include "WheeledVehicles/FGWheeledVehicle.h"
#include "WheeledVehicles/FGWheeledVehicleIdentifier.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

#define LOCTEXT_NAMESPACE "TruckUtilities"

namespace
{
	// Most stops a route can have.
	constexpr int32 MaxStops = 200;

}

void UTURemoteCallObject::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UTURemoteCallObject, mForceNetField_UTURemoteCallObject);
}

UTURemoteCallObject* UTURemoteCallObject::GetLocal(const UObject* WorldContext)
{
	AFGPlayerController* Controller = WorldContext ? Cast<AFGPlayerController>(UGameplayStatics::GetPlayerController(WorldContext, 0)) : nullptr;
	if (!Controller)
	{
		UE_LOG(LogTruckUtilities, Warning, TEXT("No local player controller to send the paste through"));
		return nullptr;
	}
	UTURemoteCallObject* RCO = Controller->GetRemoteCallObjectOfClass<UTURemoteCallObject>();
	if (!RCO)
	{
		UE_LOG(LogTruckUtilities, Warning, TEXT("Remote call object not registered on the local player (is the mod installed on the server?)"));
	}
	return RCO;
}

void UTURemoteCallObject::ShowNotification(const AFGPlayerController* Controller, const FText& Message)
{
	if (UFGGameUI* UI = Controller ? Controller->GetGameUI() : nullptr)
	{
		UI->ShowTextNotification(Message);
	}
	else
	{
		UE_LOG(LogTruckUtilities, Warning, TEXT("No game UI to show: %s"), *Message.ToString());
	}
}

bool UTURemoteCallObject::Server_PasteSettings_Validate(AFGWheeledVehicleIdentifier* Identifier, const TArray<FGuid>& Route, TSubclassOf<UFGItemDescriptor> FuelClass)
{
	return Route.Num() <= MaxStops;
}

void UTURemoteCallObject::Server_PasteSettings_Implementation(AFGWheeledVehicleIdentifier* Identifier, const TArray<FGuid>& Route, TSubclassOf<UFGItemDescriptor> FuelClass)
{
	AFGPlayerController* Controller = GetOwnerPlayerController();
	const APlayerState* State = Controller ? Controller->GetPlayerState<APlayerState>() : nullptr;
	const FString PlayerName = State ? State->GetPlayerName() : GetNameSafe(Controller);
	AFGWheeledVehicle* Vehicle = Identifier ? Identifier->GetOwnerVehicle() : nullptr;
	if (!Vehicle)
	{
		UE_LOG(LogTruckUtilities, Warning, TEXT("Paste from %s rejected: %s has no vehicle"), *PlayerName, *GetNameSafe(Identifier));
		Client_Notify(LOCTEXT("NoVehicle", "Paste failed: the vehicle isn't loaded."));
		return;
	}

	Identifier->SetVehicleRoute(Route);
	Identifier->SanitizeVehicleRoute();
	const int32 Kept = Identifier->GetVehicleRoute().Num();
	const FText RouteText = FText::Format(LOCTEXT("RoutePasted", "Pasted {0} of {1} stops."), Kept, Route.Num());

	FText FuelText = LOCTEXT("NoFuelCopied", "No fuel was copied.");
	int32 FuelAdded = 0;
	if (FuelClass)
	{
		AFGCharacterPlayer* Player = Controller ? Cast<AFGCharacterPlayer>(Controller->GetControlledCharacter()) : nullptr;
		UFGInventoryComponent* PlayerInventory = Player ? Player->GetInventory() : nullptr;
		UFGInventoryComponent* FuelInventory = Vehicle->GetFuelInventory();
		if (PlayerInventory && FuelInventory)
		{
			FuelAdded = TUFuel::FillFuelSlot(FuelInventory, PlayerInventory, FuelClass, FuelText);
		}
		else
		{
			FuelText = LOCTEXT("NoInventory", "Fuel not moved: no inventory to take it from.");
		}
		Identifier->SetFuelTypeDescriptor(FuelClass);
	}
	UE_LOG(LogTruckUtilities, Log, TEXT("Paste by %s onto %s: %d of %d stops kept, fuel %s, %d moved. %s"), *PlayerName, *Identifier->GetVehicleName().ToString(),
		Kept, Route.Num(), *GetNameSafe(FuelClass), FuelAdded, *FuelText.ToString());
	Client_Notify(FText::Format(LOCTEXT("PasteResult", "{0} {1}"), RouteText, FuelText));
}

void UTURemoteCallObject::Client_Notify_Implementation(const FText& Message)
{
	ShowNotification(GetOwnerPlayerController(), Message);
}

#undef LOCTEXT_NAMESPACE
