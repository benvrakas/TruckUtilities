#include "TruckUtilities.h"

DEFINE_LOG_CATEGORY(LogTruckUtilities);

void FTruckUtilitiesModule::StartupModule()
{
	UE_LOG(LogTruckUtilities, Log, TEXT("Truck Utilities module starting"));
}

void FTruckUtilitiesModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FTruckUtilitiesModule, TruckUtilities)
