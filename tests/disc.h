#ifndef TEST_DISC_H
#define TEST_DISC_H

#include "dolphin/types.h"

void addFile(const char* path, const void* data, u32 size);
void runQueue();
void runDecoder();
void checkFileSystem();

#endif
