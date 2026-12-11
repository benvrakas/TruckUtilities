#pragma once

#include "CoreMinimal.h"
#include "Module/GameInstanceModule.h"
#include "Module/GameWorldModule.h"
#include "TUModules.generated.h"

class UWidgetBlueprintHookData;

// Truck Utilities's root game instance module; registers the remote call object and adds the UI.
UCLASS()
class TRUCKUTILITIES_API UTUGameInstanceModule : public UGameInstanceModule
{
	GENERATED_BODY()

public:
	UTUGameInstanceModule();

	virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UWidgetBlueprintHookData>> mWidgetHooks;
};

// Truck Utilities's root game world module; registers the /trk refuel chat command.
UCLASS()
class TRUCKUTILITIES_API UTUGameWorldModule : public UGameWorldModule
{
	GENERATED_BODY()

public:
	UTUGameWorldModule();
};
