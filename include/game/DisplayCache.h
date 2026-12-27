#ifndef GAME_DISPLAY_CACHE_H
#define GAME_DISPLAY_CACHE_H

#include "dolphin/types.h"

struct DisplayCacheNode {
    DisplayCacheNode* prev;
    DisplayCacheNode* next;
    void (*release)(void* data);
    char* name;
    void* data;
    u16 refs;
};

struct DisplayCacheList {
    u32 offset;
    DisplayCacheNode* head;
    DisplayCacheNode* tail;
};

struct DisplayCache {
    u8 purge;
    DisplayCacheList nodes;
};

extern DisplayCache displayCache;
extern bool displayCacheEnabled;
extern int displayCacheMode;

void DisableDisplayCache();
void SetDisplayCacheMode(int mode);
void* LoadDisplayFile(const char* name);
void ReleaseDisplayFile(void* data);

void CopyDisplayName(char* dest, const char* name);
int CompareDisplayNames(const char* a, const char* b);
char* FindDisplayChar(char* name, char c);

void* DisplayAlloc(u32 bytes, const char* label);
void DisplayFree(void* data);

void* AllocateDisplayScratch(u32 bytes);
void FreeDisplayScratch(void* data);

struct DisplayArena {
    u8* cursor;
    void Init(void* buffer);
    void* Allocate(u32 bytes);
    void* End() const;
};

#endif
