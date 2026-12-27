#include "game/Dialogue.h"
#include "game/Task.h"
#include "game/ResourceArchive.h"

#ifdef AWL_HOST
#include "game/ItemMenu.h"
typedef PagedMenu ItemMenu;
#else
struct ItemMenu {
    u8 state[0x23C];
    ItemMenu();
    ~ItemMenu();
};
#endif

struct DialogueMenuDraw : DrawTask {
    virtual s32 Draw(u32);
};

u8 dialogueState[0x14];
DialogueTopic dialogueTopics[kDialogueTopicCount];
u32 dialoguePrices[3];
static ItemMenu dialogueMenu;
static DialogueMenuDraw dialogueDraw;

#ifdef AWL_HOST
extern "C" DrawTask* AwlDialogueMenuDraw() {
    return &dialogueDraw;
}
#endif

extern "C" bool OpenEventResourceDirectory(ResourceDirectory* directory, void* data);

struct DirectoryHandle {
    ResourceDirectory directory;
    explicit DirectoryHandle(void* data);
};

DirectoryHandle::DirectoryHandle(void* data) {
    OpenEventResourceDirectory(&directory, data);
}
