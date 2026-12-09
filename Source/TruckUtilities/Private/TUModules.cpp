#include "TUModules.h"
#include "TUChatCommand.h"
#include "TURemoteCallObject.h"
#include "UI/TUUIHooks.h"

UTUGameInstanceModule::UTUGameInstanceModule()
{
	bRootModule = true;
	RemoteCallObjects.Add(UTURemoteCallObject::StaticClass());
}

void UTUGameInstanceModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
	if (Phase == ELifecyclePhase::POST_INITIALIZATION && mWidgetHooks.Num() == 0)
	{
		TArray<UWidgetBlueprintHookData*> Hooks;
		TUUIHooks::Register(this, Hooks);
		mWidgetHooks.Append(Hooks);
	}
	Super::DispatchLifecycleEvent(Phase);
}

UTUGameWorldModule::UTUGameWorldModule()
{
	bRootModule = true;
	mChatCommands.Add(ATUChatCommand::StaticClass());
}
