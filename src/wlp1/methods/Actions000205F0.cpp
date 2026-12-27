#include "game/Texture.h"
#ifdef AWL_HOST
#include "wlp1/OrderScreen.h"
#include "wlp1/ToolShelf.h"
#endif

struct Agc;
struct AgcHeader;
struct DestructorEntry;
struct FileManager;

namespace SeedShelfMenu {
#ifdef AWL_HOST
using ::SeedShelf;
using ::ShelfSlot;
#else
struct SeedShelf;
struct ShelfSlot;
#endif
}

extern "C" {
void LoadPriceSlotIconResources();
void InitializeOrderSlotOrigins(Agc*);
void PromptSeedShelfAction(SeedShelfMenu::SeedShelf*, SeedShelfMenu::ShelfSlot*);
void DestroyConsoleAgc(void*, s32);
void* RegisterConsoleModuleDestructor(void*, void (*)(void*, s32), DestructorEntry*);
void OnMenuGraphicsLoaded();
#ifdef AWL_HOST
void UpdateConsoleItemAnimation(ConsoleItem*);
#else
void UpdateConsoleItemAnimation(void*);
#endif
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
void* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern AgcHeader* orderHeader;
extern TexturePalette* orderTextures;
extern DestructorEntry lbl_2_bss_238;
extern Agc orderGraphics;
extern FileManager* gFilesAlias;

void LoadOrderMenuResources() {
    if (orderHeader == NULL) {
        orderHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "order2.agc"));
        LoadDisplayTexturePalette(&orderTextures, "order2.tpl");
        SetAgcResources(&orderGraphics, orderHeader, orderTextures);
        LoadPriceSlotIconResources();
        OnMenuGraphicsLoaded();
        InitializeOrderSlotOrigins(&orderGraphics);
    }
}
}

#include "wlp1/OrderScreen.h"

namespace OrderChoices {
extern "C" {
u8 GetOrderMenuResult(OrderMenu* self, OrderTransition* result) {
    if (result != NULL) {
        *result = self->next;
    }
    return self->finished;
}

void UpdateOrderMenuCursor(OrderMenu* self) {
    UpdateConsoleItemAnimation(&self->cursor);
}

void AcceptSupplyOrderQuantity(OrderMenu* self) {
    self->amount = GetNumberPickerValue(&self->quantity);
    AdvanceOrderMenuStep(self);
}

void CancelSupplyOrderQuantity(OrderMenu* self) {
    PopOrderMenuStep(self);
}

OrderMenu* SwitchFromOrdersToRegister(OrderMenu* self) {
    self->next.scene = 6;
    self->next.mode = 3;
    self->next.timer = 0;
    self->mode = 4;
    return self;
}

void ShowCowsWithBreedingFees(OrderMenu* self, OrderStep* page) {
    ShowBreedingAnimalList(self, page, true, false);
}

void ShowCowsForPairedBreeding(OrderMenu* self, OrderStep* page) {
    ShowBreedingAnimalList(self, page, true, true);
}

void ShowBreedingPartnerBulls(OrderMenu* self, OrderStep* page) {
    ShowBreedingAnimalList(self, page, false, true);
}

void ShowChickenSaleList(OrderMenu* self, OrderStep* page) {
    ShowPoultrySaleList(self, page, 0);
}

void ShowDuckSaleList(OrderMenu* self, OrderStep* page) {
    ShowPoultrySaleList(self, page, 3);
}
}
} // namespace OrderChoices

extern "C" {
void ConstructOrderMenuAgc() {
    RegisterConsoleModuleDestructor(ConstructAgcResource(&orderGraphics), &DestroyConsoleAgc, &lbl_2_bss_238);
}

void SelectSeed(SeedShelfMenu::SeedShelf* self, SeedShelfMenu::ShelfSlot* slot) {
    PromptSeedShelfAction(self, slot);
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_2_27AB8 = ConstructOrderMenuAgc;
