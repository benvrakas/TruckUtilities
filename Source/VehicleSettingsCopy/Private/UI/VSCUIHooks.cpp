#include "UI/VSCUIHooks.h"
#include "VehicleSettingsCopy.h"
#include "UI/VSCPanel.h"
#include "UI/VSCWidgetUtils.h"
#include "Engine/Engine.h"
#include "Patching/WidgetBlueprintHookManager.h"

namespace
{
	// Panel of the route tab the buttons go into.
	const TCHAR* ParentPanelName = TEXT("CanvasPanel_1");

	// Distance of the buttons from the top right corner of the map.
	constexpr float MapMargin = 10.f;
}

void VSCUIHooks::Register(UObject* Outer, TArray<UWidgetBlueprintHookData*>& OutHooks)
{
#if WITH_EDITOR
	UE_LOG(LogVehicleSettingsCopy, Log, TEXT("Editor build: UI hooks not registered"));
#else
	if (IsRunningDedicatedServer())
	{
		UE_LOG(LogVehicleSettingsCopy, Log, TEXT("Dedicated server: UI hooks not registered"));
		return;
	}
	UWidgetBlueprintHookManager* Manager = GEngine ? GEngine->GetEngineSubsystem<UWidgetBlueprintHookManager>() : nullptr;
	if (!Manager)
	{
		UE_LOG(LogVehicleSettingsCopy, Error, TEXT("SML widget hook manager missing; no UI"));
		return;
	}
	UWidgetBlueprintHookData* Hook = NewObject<UWidgetBlueprintHookData>(Outer);
	Hook->WidgetClass = TSoftClassPtr<UUserWidget>(FSoftObjectPath(VSCWidgetUtils::PathManagerClass));
	Hook->NewWidgetClass = UVSCPanel::StaticClass();
	Hook->NewWidgetName = TEXT("VSC_Panel");
	Hook->ParentWidgetName = ParentPanelName;
	Hook->ParentWidgetType = EWidgetBlueprintHookParentType::Direct;

	UWidgetBlueprintHookSlot_Canvas* Slot = NewObject<UWidgetBlueprintHookSlot_Canvas>(Outer);
	Slot->LayoutData.Anchors = FAnchors(1.f, 0.f, 1.f, 0.f);
	Slot->LayoutData.Alignment = FVector2D(1.f, 0.f);
	Slot->LayoutData.Offsets = FMargin(-MapMargin, MapMargin, 0.f, 0.f);
	Slot->bAutoSize = true;
	Slot->ZOrder = 10;
	Hook->SlotConfiguration = Slot;

	if (!Hook->WidgetClass.LoadSynchronous())
	{
		UE_LOG(LogVehicleSettingsCopy, Error, TEXT("UI hook: vanilla widget %s not found"), VSCWidgetUtils::PathManagerClass);
		return;
	}
	if (!Hook->ResolveParentWidgetOnArchetype())
	{
		UE_LOG(LogVehicleSettingsCopy, Error, TEXT("UI hook: panel %s not found in %s"), ParentPanelName, VSCWidgetUtils::PathManagerClass);
		return;
	}
	Manager->RegisterWidgetBlueprintHook(Hook);
	OutHooks.Add(Hook);
	UE_LOG(LogVehicleSettingsCopy, Log, TEXT("UI hook added to %s in %s"), ParentPanelName, VSCWidgetUtils::PathManagerClass);
#endif
}
