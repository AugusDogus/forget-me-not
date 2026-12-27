#include "game/Field.h"

namespace Register {
struct Menu;
struct Record;
} // namespace Register

namespace OrderChoices {
struct OrderMenu;
struct OrderButton;
} // namespace OrderChoices

using namespace OrderChoices;

struct Agc;
struct AgcGroup;
struct AgcAnimation;
struct AgcHeader;
struct TexturePalette;
struct FileManager;
struct DestructorEntry;
typedef void (*Destructor)(void*, s32);

extern "C" {
void __dl__FPv(void*);
void OpenRegisterDatePicker(Register::Menu*);
void OpenAnimalOrderChoices(OrderMenu*);
void OpenOrderItemSlotChoices(OrderMenu*);
void OpenFacilityOrderChoices(OrderMenu*);
void OpenAnimalSaleChoices(OrderMenu*);
s32 RequestOrderSummary(OrderMenu*);
void* SwitchFromOrdersToRegister(OrderMenu*);
void* ShowOrderButtonHelp(OrderMenu*);
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, Destructor, DestructorEntry*);
void UpdateConsoleItemAnimation(void*);
void UpdateMenuArrowAnimation(void*);
void SetMoneyCounterValue(void*, s32);
s32 PlaySoundEffect(void*, s32, s32);
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
void ConstructAgcGroup(AgcGroup*, AgcAnimation&, u32);
AgcHeader* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern DestructorEntry lbl_2_bss_1BC;
extern Agc registerGraphics;
extern DestructorEntry lbl_2_bss_1E4;
extern Agc registerIconGraphics;
extern AgcHeader* commonIconHeader;
extern TexturePalette* commonIconTextures;
extern DestructorEntry lbl_2_bss_210;
extern Agc commonIconGraphics;
extern FileManager* gFilesAlias;
extern void* gSoundManager;

void UpdateShopMenuAnimations(u8* menu) {
    UpdateMenuArrowAnimation(menu + 0xF44);
    UpdateMenuArrowAnimation(menu + 0x10D4);
    UpdateConsoleItemAnimation(menu + 0x1A50);
}

void RefreshRegisterTotals(u8* self) {
    if (Field<s32>(self, 0x7994) == 0) {
        SetMoneyCounterValue(self + 0x1660, Field<s32>(self, 0x7658));
        SetMoneyCounterValue(self + 0x17B0, Field<s32>(self, 0x765C));
        SetMoneyCounterValue(self + 0x1900, Field<s32>(self, 0x7660));
        return;
    }
    SetMoneyCounterValue(self + 0x1660, Field<s32>(self, 0x7968));
    SetMoneyCounterValue(self + 0x17B0, Field<s32>(self, 0x796C));
    SetMoneyCounterValue(self + 0x1900, Field<s32>(self, 0x7970));
}

void ActivateRegisterDateField(Register::Menu* menu) {
    OpenRegisterDatePicker(menu);
}

s32 RequestRegisterCropShipment(Register::Menu* self) {
    Field<s32>(self, 0x79B4) = 4;
    Field<s32>(self, 0x79BC) = 0;
    Field<s32>(self, 0x7984) = 4;
    return PlaySoundEffect(gSoundManager, 3, 0);
}

s32 RequestRegisterDairyShipment(Register::Menu* self) {
    Field<s32>(self, 0x79B4) = 5;
    Field<s32>(self, 0x79BC) = 0;
    Field<s32>(self, 0x7984) = 4;
    return PlaySoundEffect(gSoundManager, 3, 0);
}

s32 RequestRegisterOrderMenu(Register::Menu* self) {
    Field<s32>(self, 0x79B4) = 6;
    Field<s32>(self, 0x79BC) = 0;
    Field<s32>(self, 0x7984) = 4;
    return PlaySoundEffect(gSoundManager, 3, 0);
}

void InitializeShopMenuAgcObjects() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&registerGraphics),
                                    &DestroyConsoleAgc, &lbl_2_bss_1BC);
    RegisterConsoleModuleDestructor(ConstructAgcResource(&registerIconGraphics),
                                    &DestroyConsoleAgc, &lbl_2_bss_1E4);
}

Register::Record* DestroyRegisterRecord(Register::Record* record, s16 deleteFlag) {
    if (record) {
        u8* name = Field<u8*>(record, 4);
        if (name) {
            delete[] name;
            Field<u8*>(record, 4) = NULL;
        }
        if (deleteFlag > 0) {
            __dl__FPv(record);
        }
    }
    return record;
}

void GetConsoleAgcAnimationGroup(AgcGroup* group, AgcAnimation& animation, u32 index) {
    ConstructAgcGroup(group, animation, index);
}

void LoadPriceSlotIconResources() {
    if (!commonIconHeader) {
        commonIconHeader = LoadManagedFile(gFilesAlias, "commonicon_ro.agc");
        LoadDisplayTexturePalette(&commonIconTextures, "commonicon_ro.tpl");
        SetAgcResources(&commonIconGraphics, commonIconHeader, commonIconTextures);
    }
}

void InitializePriceSlotIconAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&commonIconGraphics),
                                    &DestroyConsoleAgc, &lbl_2_bss_210);
}

void OnAnimalOrderButton(OrderMenu* menu, OrderButton*) {
    OpenAnimalOrderChoices(menu);
}

void OnItemOrderButton(OrderMenu* menu, OrderButton*) {
    OpenOrderItemSlotChoices(menu);
}

void OnUpgradeOrderButton(OrderMenu* menu, OrderButton*) {
    OpenFacilityOrderChoices(menu);
}

void OnAnimalSaleButton(OrderMenu* menu, OrderButton*) {
    OpenAnimalSaleChoices(menu);
}

void OnOrderSummaryButton(OrderMenu* menu, OrderButton*) {
    RequestOrderSummary(menu);
}

void OnOrderReturnToRegister(OrderMenu* menu, OrderButton*) {
    SwitchFromOrdersToRegister(menu);
}

void OnOrderHelpButton(OrderMenu* menu, OrderButton*) {
    ShowOrderButtonHelp(menu);
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_1C020 = InitializeShopMenuAgcObjects;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_1FC78 = InitializePriceSlotIconAgc;
