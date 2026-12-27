#pragma once

// C++98 boundary for FileManager and the streaming queues.
namespace awl {
namespace data {
void* convertFile(void* buffer, unsigned size, const char* path, bool block);
void convertInPlace(void* buffer, unsigned size, const char* path);
}
}
