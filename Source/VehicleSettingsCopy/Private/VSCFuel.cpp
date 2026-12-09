#include "VSCFuel.h"
#include "FGInventoryComponent.h"
#include "Resources/FGItemDescriptor.h"

#define LOCTEXT_NAMESPACE "VehicleSettingsCopy"

// Moves FuelClass from Player into slot 0 of Fuel, topping up the stack; a different fuel in the slot goes back to
// Player first. Returns the number of items moved in, and describes what happened in Outcome.
int32 VSCFuel::FillFuelSlot(UFGInventoryComponent* Fuel, UFGInventoryComponent* Player, TSubclassOf<UFGItemDescriptor> FuelClass, FText& Outcome)
{
	const FText Name = UFGItemDescriptor::GetItemName(FuelClass);
	if (!Fuel->IsItemAllowed(FuelClass, 0))
	{
		Outcome = FText::Format(LOCTEXT("FuelNotAllowed", "{0} can't be used as fuel by this vehicle."), Name);
		return 0;
	}
	FInventoryStack Current;
	Fuel->GetStackFromIndex(0, Current);
	const bool bHasCurrent = Current.HasItems();
	const bool bSame = bHasCurrent && Current.Item.GetItemClass() == FuelClass;
	const int32 Available = Player->GetNumItems(FuelClass);
	if (Available <= 0)
	{
		Outcome = bSame ? FText::Format(LOCTEXT("FuelNoneLeft", "You have no more {0}; the fuel slot is unchanged."), Name)
			: FText::Format(LOCTEXT("FuelNone", "You have no {0}; the fuel slot is unchanged."), Name);
		return 0;
	}
	if (bHasCurrent && !bSame)
	{
		if (!Player->HasEnoughSpaceForStack(Current))
		{
			Outcome = LOCTEXT("FuelNoRoom", "No room in your inventory for the fuel already in the slot; fuel unchanged.");
			return 0;
		}
		Player->AddStack(Current, true);
		Fuel->RemoveFromIndex(0, Current.NumItems);
		Current = FInventoryStack();
	}
	const int32 Room = FMath::Max(0, UFGItemDescriptor::GetStackSize(FuelClass) - (bSame ? Current.NumItems : 0));
	const int32 Take = FMath::Min(Room, Available);
	int32 Added = 0;
	if (Take > 0)
	{
		Player->Remove(FuelClass, Take);
		Added = Fuel->AddStackToIndex(0, FInventoryStack(Take, FuelClass), true);
		if (Added < Take)
		{
			Player->AddStack(FInventoryStack(Take - Added, FuelClass), true);
		}
	}
	Outcome = Added > 0 ? FText::Format(LOCTEXT("FuelFilled", "{0} x {1} moved into the fuel slot."), Added, Name)
		: FText::Format(LOCTEXT("FuelFull", "The fuel slot is already full of {0}."), Name);
	return Added;
}

#undef LOCTEXT_NAMESPACE
