#include "dolphin/types.h"

// Link names encode each character as a one-based index into this table.
extern const u16 linkNameCharacterCodes[97];
extern const u32 linkCharacterCount = sizeof(linkNameCharacterCodes) / sizeof(linkNameCharacterCodes[0]);
