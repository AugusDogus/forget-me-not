#include "game/RucksackPages.h"

namespace RucksackPages {
extern "C" {
void BuildCookingCategoryOptions(Cooking*);
void PositionCookingCategoryCursor(Cooking*);
}

Cooking::Cooking() : step(0), index(0), category(6) {
    BuildSlots();
    BuildCookingCategoryOptions(this);
    PositionCookingCategoryCursor(this);
    UpdateItems();
    UpdatePageArrows();
}
} // namespace RucksackPages
