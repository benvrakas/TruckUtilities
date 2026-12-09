#pragma once

#include "CoreMinimal.h"

class UFGInventoryComponent;
class UFGItemDescriptor;

namespace VSCFuel
{
	// Moves FuelClass from Player into slot 0 of Fuel, topping up the stack; a different fuel in the slot goes back to
	// Player first. Returns the number of items moved in, and describes what happened in Outcome.
	VEHICLESETTINGSCOPY_API int32 FillFuelSlot(UFGInventoryComponent* Fuel, UFGInventoryComponent* Player, TSubclassOf<UFGItemDescriptor> FuelClass, FText& Outcome);
}
