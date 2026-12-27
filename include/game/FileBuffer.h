#ifndef GAME_FILE_BUFFER_H
#define GAME_FILE_BUFFER_H

#include "game/FileManager.h"

// Async loads set ready on completion. Only buffers obtained by the file manager
// are released here.
struct FileBuffer {
    FileBuffer() : buffer(0), ready(0), useBlock(0) {}
    ~FileBuffer() { Release(); }
    void Load(const char* path) { buffer = gFiles->Load(path); }
    void Reset() {
        buffer = 0;
        ready = 0;
        useBlock = 0;
    }
    void Release() {
        if (buffer) {
            gFiles->Release(buffer);
            buffer = 0;
        }
    }

    void* buffer;
    volatile u8 ready;
    volatile u8 decoded;
    u8 useBlock;
    u8 field07;
};

#endif
