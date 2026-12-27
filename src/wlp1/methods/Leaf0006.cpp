#include "game/MenuAnchor.h"
#include "game/Field.h"

extern "C" {

void FinishCalendarMessage() {}

s32 DrawAssetsMenu() { return 0; }

void BeginAssetsMenuInput(void* self) { Field<u32>(self, 0x3B5C) = 3; }

s32 DrawCardMenu() { return 0; }

} // extern "C"

void MenuAnchor::SetDepth(f32 value) { depth = value; }

bool MenuWidget::Update(TaskManager*) { return false; }
DrawTask* MenuWidget::GetPass0() { return NULL; }
DrawTask* MenuWidget::GetPass1() { return NULL; }
DrawTask* MenuWidget::GetPass2() { return NULL; }
DrawTask* MenuWidget::GetPass3() { return NULL; }
DrawTask* MenuWidget::GetPass4() { return NULL; }
DrawTask* MenuWidget::GetPass5() { return NULL; }
