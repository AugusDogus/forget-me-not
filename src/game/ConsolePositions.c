#include "dolphin/types.h"

typedef struct Point {
    f32 x, y;
} Point;

// Each constructor or layout pass copies its own zero point before setting coordinates.
#ifdef __MWERKS__
#pragma section sdata_type ".sdata" ".sbss2"
#endif

const Point shortcutPanelAnchor;
const Point shortcutCategoryAnchor;
const Point shortcutNameAnchor;
const Point shortcutCurrentAnchor;
const Point shortcutPreviousAnchor;
const Point shortcutNextAnchor;
const Point shortcutLeftAnchor;
const Point shortcutRightAnchor;
const Point shortcutOffset;

const Point panelFrameOrigin;
const Point currentFrameOrigin;
const Point previousFrameOrigin;
const Point nextFrameOrigin;
const Point leftFrameOrigin;
const Point rightFrameOrigin;
const Point categoryFrameOrigin;
const Point nameFrameOrigin;

const Point shortcutPanelPosition;
const Point currentItemPosition;
const Point previousItemPosition;
const Point nextItemPosition;
const Point previousArrowPosition;
const Point nextArrowPosition;
const Point categoryNamePosition;
const Point itemNamePosition;
const Point emptyItemPosition;

const Point consoleItemPosition;
const Point consoleItemTarget;
const Point consoleItemRemaining;
const Point labelPosition;
const Point labelOffset;
const Point counterLabelPosition;
const Point splitLabelPosition;
const Point iconElementPosition;
const Point moneyCounterPosition;
const Point numberCounterPosition;
const Point clockLabelPosition;
const Point modelPreviewPosition;
const Point panelPosition;
const Point menuTabPosition;
const Point menuCursorPosition;

const Point centeredPickerLabel;
const Point centeredPickerUp;
const Point centeredPickerDown;
const Point pickerLabel;
const Point pickerUp;
const Point pickerDown;
const Point spinnerPosition;
const Point spinnerUp;
const Point spinnerDown;
const Point listMenuPosition;
const Point listMenuOffset;
const Point iconGaugePosition;

const Point rucksackPreviewPosition;
const Point rucksackItemPosition;
const Point rucksackFrameCenter;
const Point choiceMenuPosition;
