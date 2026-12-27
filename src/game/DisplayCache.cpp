#include "game/DisplayCache.h"
#include "game/FileManager.h"
#include "game/Memory.h"

// The display cache uses the SDK's intrusive DSList. See THIRD_PARTY.md.
extern "C" {
void DSInsertListObject(DisplayCacheList* list, DisplayCacheNode* before, DisplayCacheNode* node);
void DSRemoveListObject(DisplayCacheList* list, DisplayCacheNode* node);
}

DisplayCache displayCache;
bool displayCacheEnabled;
int displayCacheMode;
static char nodeLabel[] = "AllocCacheNode";

void DisableDisplayCache() {
    displayCacheEnabled = false;
}

static inline void CopyName(char* dest, const char* name) {
    while (*name) {
        *dest++ = *name++;
    }
    *dest = 0;
}

void CopyDisplayName(char* dest, const char* name) {
    CopyName(dest, name);
}

static inline u8 Lower(u8 value) {
    if (value >= 'A' && value <= 'Z') {
        value += 'a' - 'A';
    }
    return value;
}

static inline int CompareNames(const char* a, const char* b) {
    while (*a || *b) {
        u8 x = Lower(*a);
        u8 y = Lower(*b);
        if (x < y) {
            return -1;
        }
        if (x > y) {
            return 1;
        }
        ++a;
        ++b;
    }
    return 0;
}

int CompareDisplayNames(const char* a, const char* b) {
    return CompareNames(a, b);
}

char* FindDisplayChar(char* name, char c) {
    while (*name) {
        if (*name == c) {
            return name;
        }
        ++name;
    }
    return 0;
}

// A nonzero mode bypasses the cache for both loading and release.
static inline bool CacheActive() {
    return displayCacheEnabled && displayCacheMode == 0;
}

static inline DisplayCacheNode* FindByName(const char* name) {
    DisplayCacheNode* node = displayCache.nodes.head;
    if (name) {
        while (node) {
            if (CompareNames(name, node->name) == 0) {
                return node;
            }
            node = node->next;
        }
    }
    return 0;
}

static inline DisplayCacheNode* FindByData(void* data) {
    DisplayCacheNode* node = displayCache.nodes.head;
    if (data) {
        while (node) {
            if (data == node->data) {
                return node;
            }
            node = node->next;
        }
    }
    return 0;
}

static inline void* Lookup(const char* name) {
    if (CacheActive()) {
        DisplayCacheNode* node = FindByName(name);
        if (node) {
            ++node->refs;
            return node->data;
        }
        return 0;
    }
    return 0;
}

static inline u32 NameLength(const char* name) {
    u32 length = 0;
    while (*name) {
        ++name;
        ++length;
    }
    return length;
}

static inline bool AllocateNode(DisplayCacheNode*& node, const char* name) {
    node = static_cast<DisplayCacheNode*>(DisplayAlloc(sizeof(DisplayCacheNode), nodeLabel));
    if (!node) {
        return false;
    }
    node->name = static_cast<char*>(DisplayAlloc(NameLength(name) + 1, nodeLabel));
    if (!node->name) {
        return false;
    }
    return true;
}

static inline void AddNode(const char* name, void* data) {
    if (CacheActive()) {
        DisplayCacheNode* node;
        if (AllocateNode(node, name)) {
            CopyName(node->name, name);
            node->data = data;
            node->release = 0;
            node->refs = 1;
            DSInsertListObject(&displayCache.nodes, 0, node);
        }
    }
}

void* ReadDisplayFile(const char* name);
void* OpenDisplayFile(const char* name);

void* LoadDisplayFile(const char* name) {
    void* data = Lookup(name);
    if (!data) {
        data = ReadDisplayFile(name);
        AddNode(name, data);
    }
    return data;
}

void* ReadDisplayFile(const char* name) {
    return OpenDisplayFile(name);
}

void* OpenDisplayFile(const char* name) {
    return gFiles->Load(name);
}

static inline void FreeNode(DisplayCacheNode* node) {
    if (node) {
        if (node->release) {
            node->release(node->data);
        }
        DisplayFree(node->name);
        DisplayFree(node);
    }
}

static inline bool ReleaseNode(void* data) {
    DisplayCacheNode* node = FindByData(data);
    if (!node) {
        return false;
    }
    if (node->refs) {
        --node->refs;
    }
    if (node->refs == 0) {
        DSRemoveListObject(&displayCache.nodes, node);
        FreeNode(node);
        return true;
    }
    return false;
}

static inline bool DropReference(void* data) {
    if (CacheActive()) {
        return ReleaseNode(data);
    }
    return true;
}

void ReleaseDisplayFile(void* data) {
    if (DropReference(data)) {
        gFiles->Release(data);
    }
}

void SetDisplayCacheMode(int mode) {
    displayCacheMode = mode;
}

void* DisplayAlloc(u32 bytes, const char* label) {
    return new (label, 0) u8[bytes];
}

void DisplayFree(void* data) {
    delete[] static_cast<u8*>(data);
}

void DisplayArena::Init(void* buffer) {
    cursor = static_cast<u8*>(buffer);
}

void* DisplayArena::Allocate(u32 bytes) {
    u8* next = cursor;
    cursor += bytes;
    return next;
}
