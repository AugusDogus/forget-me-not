#include "game/Module.h"

extern "C" void CreateConsoleScene();

#ifdef AWL_HOST
// REL .ctors order from wlp1/splits.txt. The compiler initializes the
// direction vectors when the library opens. Screen resources belong to the
// module callbacks and are released in reverse order by DestroyModuleGlobals.
extern "C" {
void InitializeDigsiteMenuAgc();
void InitializeSeedInMenuAgc();
void InitializeCropOutMenuAgc();
void InitializeCookingMenuAgc();
void InitializeBreedingMenuAgc();
void InitializeRefrigeratorMenuAgc();
void InitializeFoodStorageMenuAgc();
void InitializeStoreShelfMenuAgc();
void InitializeDairyShipmentMenuAgc();
void InitializeCropShipmentMenuAgc();
void InitializeNameEntryMenuAgc();
void InitializeShopMenuAgcObjects();
void InitializePriceSlotIconAgc();
void ConstructOrderMenuAgc();
void InitializeSeedShelfAgc();
void InitializeToolShelfAgc();
void InitializeStallMenuGraphics();
void InitializeAlarmMenuAgc();
void InitializeCalendarAgc();
void InitializeRecordsScreenAgc();
void InitializeAssetsMenuAgc();
void InitializeCardMenuAtlas();
void InitializeTitleAtlas();
void InitializeLogoAtlas();
void InitializeDreamWakeTime();

ModuleCallback _ctors[] = {
    InitializeDigsiteMenuAgc, InitializeSeedInMenuAgc, InitializeCropOutMenuAgc,
    InitializeCookingMenuAgc, InitializeBreedingMenuAgc, InitializeRefrigeratorMenuAgc,
    InitializeFoodStorageMenuAgc, InitializeStoreShelfMenuAgc, InitializeDairyShipmentMenuAgc,
    InitializeCropShipmentMenuAgc, InitializeNameEntryMenuAgc, InitializeShopMenuAgcObjects,
    InitializePriceSlotIconAgc, ConstructOrderMenuAgc, InitializeSeedShelfAgc,
    InitializeToolShelfAgc, InitializeStallMenuGraphics, InitializeAlarmMenuAgc,
    InitializeCalendarAgc, InitializeRecordsScreenAgc, InitializeAssetsMenuAgc,
    InitializeCardMenuAtlas, InitializeTitleAtlas, InitializeLogoAtlas, InitializeDreamWakeTime, 0,
};
}
#endif

extern "C" void _prolog() {
    for (ModuleCallback* entry = _ctors; *entry; ++entry) {
        (*entry)();
    }
    CreateConsoleScene();
}

extern "C" void _epilog() {
    for (ModuleCallback* entry = _dtors; *entry; ++entry) {
        (*entry)();
    }
}

extern "C" void _unresolved() {}
