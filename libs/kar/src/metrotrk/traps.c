#include <dolphin/types.h>

/* MetroTRK handles these traps with the command in r3, then resumes at blr
 * with the result in r3. Keep the argument registers intact on entry. */
asm u32 TRKAccessFile(u32 command, u32 handle, u32* length, u8* data)
{
    nofralloc
    twi 31, r0, 0
    blr
}

asm u32 TRKOpenFile(u32 command, const char* path, u32 mode, u32* handle)
{
    nofralloc
    twi 31, r0, 0
    blr
}

asm u32 TRKCloseFile(u32 command, u32 handle)
{
    nofralloc
    twi 31, r0, 0
    blr
}

asm u32 TRKPositionFile(u32 command, u32 handle, u32* position, u8 mode)
{
    nofralloc
    twi 31, r0, 0
    blr
}
