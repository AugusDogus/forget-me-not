#include "game/Field.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp1/ShopMenu.h"
#else
namespace Register {
struct Menu;
struct Record;
} // namespace Register
#endif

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
#ifdef AWL_HOST
void OpenRegisterDatePicker(ShopMenu*);
#else
void __dl__FPv(void*);
void OpenRegisterDatePicker(Register::Menu*);
#endif
void OpenAnimalOrderChoices(OrderMenu*);
void OpenOrderItemSlotChoices(OrderMenu*);
void OpenFacilityOrderChoices(OrderMenu*);
void OpenAnimalSaleChoices(OrderMenu*);
#ifdef AWL_HOST
void RequestOrderSummary(OrderMenu*);
OrderMenu* SwitchFromOrdersToRegister(OrderMenu*);
void ShowOrderButtonHelp(OrderMenu*);
#else
s32 RequestOrderSummary(OrderMenu*);
void* SwitchFromOrdersToRegister(OrderMenu*);
void* ShowOrderButtonHelp(OrderMenu*);
#endif
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, Destructor, DestructorEntry*);
#ifdef AWL_HOST
void UpdateConsoleItemAnimation(ConsoleItem*);
void UpdateMenuArrowAnimation(IconElement*);
MoneyCounter* SetMoneyCounterValue(MoneyCounter*, s32);
#else
void UpdateConsoleItemAnimation(void*);
void UpdateMenuArrowAnimation(void*);
void SetMoneyCounterValue(void*, s32);
s32 PlaySoundEffect(void*, s32, s32);
#endif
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

#ifdef AWL_HOST
void UpdateShopMenuAnimations(ShopMenu* menu) {
    UpdateMenuArrowAnimation(&menu->left);
    UpdateMenuArrowAnimation(&menu->right);
    UpdateConsoleItemAnimation(&menu->cursor);
}

void RefreshRegisterTotals(ShopMenu* self) {
    if (self->category == Register::Daily) {
        SetMoneyCounterValue(&self->money, self->daily.income);
        SetMoneyCounterValue(&self->price, self->daily.expenses);
        SetMoneyCounterValue(&self->total, self->daily.total);
    } else {
        SetMoneyCounterValue(&self->money, self->summary.income);
        SetMoneyCounterValue(&self->price, self->summary.expenses);
        SetMoneyCounterValue(&self->total, self->summary.total);
    }
}

void ActivateRegisterDateField(ShopMenu* menu) {
    OpenRegisterDatePicker(menu);
}

void RequestRegisterCropShipment(ShopMenu* self) {
    self->CloseTo(4);
    PlaySoundEffect(gSoundManager, 3, NULL);
}

void RequestRegisterDairyShipment(ShopMenu* self) {
    self->CloseTo(5);
    PlaySoundEffect(gSoundManager, 3, NULL);
}

void RequestRegisterOrderMenu(ShopMenu* self) {
    self->CloseTo(6);
    PlaySoundEffect(gSoundManager, 3, NULL);
}
#else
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
#endif

void InitializeShopMenuAgcObjects() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&registerGraphics),
                                    &DestroyConsoleAgc, &lbl_2_bss_1BC);
    RegisterConsoleModuleDestructor(ConstructAgcResource(&registerIconGraphics),
                                    &DestroyConsoleAgc, &lbl_2_bss_1E4);
}

#ifndef AWL_HOST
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
#endif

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
