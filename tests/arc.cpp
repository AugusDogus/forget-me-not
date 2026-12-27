#include <cassert>
#include <cstddef>
#include <cstring>
#include "dolphin/arc.h"
#include "game/Debug.h"

u8 __lower_map[256];
static int reports;

extern "C" void GameDebugReport(const char* file, int line, const char* message, ...) {
    assert(std::strcmp(file, "arc.c") == 0 && line == 62);
    assert(std::strcmp(message, "ARCInitHandle: bad archive format") == 0);
    ++reports;
}

struct Archive {
    ARCHeader header;
    ARCEntry entries[5];
    char names[32];
    char data[8];
};

int main() {
    for (int i = 0; i < 256; ++i) {
        __lower_map[i] = i >= 'A' && i <= 'Z' ? i + 32 : i;
    }

    Archive archive = {
        {0x55aa382d, offsetof(Archive, entries), offsetof(Archive, data) - offsetof(Archive, entries),
         offsetof(Archive, data), {}},
        {{0x01000000, 0, 5}, {0x01000001, 0, 4}, {0x01000006, 1, 4},
         {10, offsetof(Archive, data), 3}, {10, offsetof(Archive, data) + 3, 4}},
        "\0Farm\0Cow\0feed\0", "abc1234"
    };
    ARCHandle handle;
    ARCFileInfo file;
    assert(ARCInitHandle(&archive, &handle));
    assert(reports == 0 && handle.entryNum == 5 && handle.fileStart == archive.data);
    assert(handle.FSTStringStart == archive.names && handle.FSTLength == archive.header.fstSize);
    assert(ARCConvertPathToEntrynum(&handle, "/farm/COW/Feed") == 3);
    assert(ARCConvertPathToEntrynum(&handle, "feed") == 4);
    assert(ARCConvertPathToEntrynum(&handle, "feed/") == -1);
    assert(ARCConvertPathToEntrynum(&handle, "feedmore") == -1);
    assert(ARCConvertPathToEntrynum(&handle, "fee") == -1);
    handle.currDir = 2;
    assert(ARCConvertPathToEntrynum(&handle, "") == 2);
    assert(ARCConvertPathToEntrynum(&handle, ".") == 2);
    assert(ARCConvertPathToEntrynum(&handle, "..") == 1);
    assert(ARCConvertPathToEntrynum(&handle, "./../cow/feed") == 3);
    assert(ARCConvertPathToEntrynum(&handle, "/feed") == 4 && handle.currDir == 2);
    assert(!ARCFastOpen(&handle, -1, &file));
    assert(!ARCFastOpen(&handle, 1, &file));
    assert(!ARCFastOpen(&handle, 5, &file));
    assert(ARCFastOpen(&handle, 4, &file));
    assert(ARCGetLength(&file) == 4 && ARCGetStartAddrInMem(&file) == archive.data + 3);
    assert(ARCClose(&file));

    // The game's report function returns, so ARC continues even on bad magic.
    archive.header.magic = 0;
    assert(ARCInitHandle(&archive, &handle) && reports == 1);
}
