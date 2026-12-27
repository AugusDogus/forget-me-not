#pragma once

#include "game/Dialogue.h"

namespace awl {
namespace data {
// The dialogue archive supplies a validated CLZ member in native header order.
void decodeDialogue(DialogueTopic (&topics)[kDialogueTopicCount], const void* packed);
}
}
