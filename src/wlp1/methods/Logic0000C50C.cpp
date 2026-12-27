#include "game/Virtual.h"

#ifdef AWL_HOST
#include "wlp1/StorageWindow.h"

extern "C" {
void ForwardStorageFocus(StorageWindow* self, ConsoleElement* icon, bool selected) {
    self->Focus(icon, selected);
}

void ForwardStoragePreviousPage(StorageWindow* self, StorageButton*) {
    self->PreviousPage();
}

void ForwardStorageNextPage(StorageWindow* self, StorageButton*) {
    self->NextPage();
}

void ForwardStorageInspect(StorageWindow* self, StorageButton*) {
    self->Inspect();
}

void ForwardStorageCancel(StorageWindow* self, StorageButton*) {
    self->CancelSelection();
}

void ForwardStorageConfirm(StorageWindow* self, StorageButton*) {
    self->Confirm();
}

void SwitchStorageTab(StorageWindow* self, StorageButton* button) {
    self->Switch(button->id - 21);
}

void ForwardStorageTabScroll(StorageWindow* self, s32 direction, StorageButton*) {
    self->ChangeTab(direction);
}

void OpenSelectedStoragePage(StorageWindow* self, StorageButton*) {
    self->Next();
}
}
#else
// Resolve the lower slots before CodeWarrior instantiates the full menu interface.
typedef char CheckMenuPrefixSize[sizeof(VirtualSlots<0x10, 0xA0>) == 0x10 + sizeof(void*) ? 1 : -1];

extern "C" {
s32 ForwardStorageFocus(Method0<0x10, 0x108, s32>* self) {
    return self->Invoke();
}

s32 ForwardStoragePreviousPage(Method0<0x10, 0x10C, s32>* self) {
    return self->Invoke();
}

s32 ForwardStorageNextPage(Method0<0x10, 0x110, s32>* self) {
    return self->Invoke();
}

s32 ForwardStorageInspect(Method0<0x10, 0x114, s32>* self) {
    return self->Invoke();
}

s32 ForwardStorageCancel(Method0<0x10, 0x11C, s32>* self) {
    return self->Invoke();
}

s32 ForwardStorageConfirm(Method0<0x10, 0x118, s32>* self) {
    return self->Invoke();
}
}

struct ActorCallbacks : VirtualSlots<0x10, 0x120> {
    virtual void Slot120() = 0;
    virtual void Slot124() = 0;
    virtual void Slot128() = 0;
};

extern "C" void SwitchStorageTab(ActorCallbacks* self) {
    self->Slot120();
}

extern "C" void ForwardStorageTabScroll(ActorCallbacks* self) {
    self->Slot124();
}

extern "C" void OpenSelectedStoragePage(ActorCallbacks* self) {
    self->Slot128();
}
#endif

#ifdef AWL_HOST
#include "wlp1/CardConsole.h"

extern "C" {
extern CardConsole::Menu* activeCardMenu;
void HandleCardMenuDetach(CardConsole::Menu*, s32, s32);
void RecordCardMenuMountResult(CardConsole::Menu*, s32, s32);

void ForwardCardMenuDetach(s32 channel, s32 result) {
    HandleCardMenuDetach(activeCardMenu, channel, result);
}

void ForwardCardMenuMountResult(s32 channel, s32 result) {
    RecordCardMenuMountResult(activeCardMenu, channel, result);
}
}
#else
struct SceneCallbacks : VirtualSlots<0x10, 0x13C> {
    virtual void Slot13C(s32, s32) = 0;
    virtual void Slot140(s32, s32) = 0;
};

extern "C" {
extern SceneCallbacks* activeCardMenu;

void ForwardCardMenuDetach(s32 first, s32 second) {
    activeCardMenu->Slot13C(first, second);
}

void ForwardCardMenuMountResult(s32 first, s32 second) {
    activeCardMenu->Slot140(first, second);
}
}
#endif
