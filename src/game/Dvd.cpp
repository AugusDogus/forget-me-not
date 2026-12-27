#include "game/Dvd.h"
#include "game/Memory.h"
#ifdef AWL_HOST
#include "data/files.h"
#endif

extern "C" char* strchr(const char* text, int c);

// Undo a relative directory change. An absolute path or ".." loses the starting point.
bool LeaveDvdDirectory(const char* path) {
    if (!path) {
        return true;
    }
    if (*path == '/') {
        return false;
    }

    u32 depth = 0;
    for (;;) {
        if (!*path) {
            break;
        }
        if (*path != '.') {
            ++depth;
        } else {
            switch (path[1]) {
            case '/':
                break;
            case '.':
                return false;
            default:
                ++depth;
                break;
            }
        }
        path = strchr(path, '/');
        if (!path) {
            break;
        }
        ++path;
    }
    if (!depth) {
        return true;
    }

    char* parents = new ("Dvd.cpp", 129) char[depth * 3 + 1];
    char* out = parents;
    while (depth--) {
        *out++ = '/';
        *out++ = '.';
        *out++ = '.';
    }
    *out = 0;
    bool changed = DVDChangeDir(parents + 1) != 0;
    delete[] parents;
    return changed;
}

static void SeekCallback(s32 result, DVDFileInfo* info) {
    DvdFile* file = static_cast<DvdFile*>(info->cb.userData);
    DvdCallback* handler = file->OnComplete(result, DVD_SEEK);
    if (handler && handler->Complete(file, result, DVD_SEEK)) {
        delete handler;
    }
}

static void ReadCallback(s32 result, DVDFileInfo* info) {
    DvdFile* file = static_cast<DvdFile*>(info->cb.userData);
    DvdCallback* handler = file->OnComplete(result, DVD_READ);
    if (handler && handler->Complete(file, result, DVD_READ)) {
        delete handler;
    }
}

DvdFile::DvdFile(char* name, s32 prio) {
    Reset(prio);
    Open(name);
    callback = NULL;
}

DvdFile::~DvdFile() {
    Close();
}

bool DvdFile::Open(char* name) {
    if (!Close()) {
        return false;
    }
    Reset(priority);
    if (!name) {
        open = false;
    } else {
        open = DVDOpen(name, &info);
    }
    alignedSize = !open ? 0 : info.length;
    alignedSize = (alignedSize + 31) & ~31;
    return open;
}

bool DvdFile::Close() {
    if (open) {
        return DVDClose(&info) != 0;
    }
    return true;
}

bool DvdFile::IsBusy() {
    switch (DVDGetCommandBlockStatus(&info.cb)) {
    case DVD_STATE_END:
    case DVD_STATE_CANCELED:
        return false;
    case DVD_STATE_FATAL_ERROR:
    case DVD_STATE_BUSY:
    case DVD_STATE_WAITING:
    case DVD_STATE_NO_DISK:
    case DVD_STATE_COVER_OPEN:
    case DVD_STATE_WRONG_DISK:
    case DVD_STATE_MOTOR_STOPPED:
    case DVD_STATE_IGNORED:
    case DVD_STATE_RETRY:
        break;
    default:
        break;
    }
    return true;
}

inline DvdWait::~DvdWait() {}

s32 DvdFile::Read(void* dest, u32 count, s32 position) {
    DvdWait wait;
    callback = &wait;
    ReadAsync(dest, count, position);
    while (!wait.done) {
        CheckDvdErrors(gDvdErrorScreen, true);
    }
    s32 result = 0;
    readOK = result >= 0;
    return result;
}

static void AlignTransfer(void** dest, s32* count, s32* position);

#ifdef AWL_HOST
// Direct archive reads bypass FileManager's conversion of the disc directory.
s32 DvdFile::ReadArchive(void* dest, const char* path) {
    if (!IsOpen() || !DataSize()) return -1;
    s32 result = Read(dest, Size(), 0);
    if (result >= 0) awl::data::convertInPlace(dest, DataSize(), path);
    return result;
}
#endif

bool DvdFile::ReadAsync(void* dest, u32 count, s32 position) {
    readOK = false;
    if (!open) {
        return false;
    }
    buffer = dest;
    length = count;
    offset = position;
    AlignTransfer(&buffer, &length, &offset);
    if (!IsBusy()) {
        return DVDReadAsyncPrio(&info, buffer, length, offset, ReadCallback, priority) != 0;
    }
    DVDCancelAsync(&info.cb, NULL);
    pending = DVD_READ;
    return true;
}

s32 DvdFile::Poll() {
    s32 state = DVDGetCommandBlockStatus(&info.cb);
    switch (state) {
    case DVD_STATE_FATAL_ERROR: OnFatalError(); break;
    case DVD_STATE_END: OnEnd(); break;
    case DVD_STATE_BUSY: OnBusy(); break;
    case DVD_STATE_WAITING: OnWaiting(); break;
    case DVD_STATE_NO_DISK: OnNoDisc(); break;
    case DVD_STATE_COVER_OPEN: OnCoverOpen(); break;
    case DVD_STATE_WRONG_DISK: OnWrongDisc(); break;
    case DVD_STATE_MOTOR_STOPPED: OnMotorStopped(); break;
    case DVD_STATE_IGNORED: OnIgnored(); break;
    case DVD_STATE_CANCELED: OnCanceled(); break;
    case DVD_STATE_RETRY: OnRetry(); break;
    default: OnOther(); break;
    }
    return state;
}

void DvdFile::Reset(s32 prio) {
    open = false;
    readOK = false;
    alignedSize = 0;
    buffer = NULL;
    length = 0;
    offset = 0;
    pending = DVD_IDLE;
    priority = prio;
    info.cb.userData = this;
    info.cb.transferredSize = 0;
}

inline bool DvdFile::SeekAsync(s32 position) {
    if (!open) {
        return false;
    }
    offset = position;
    AlignTransfer(NULL, NULL, &offset);
    if (!IsBusy()) {
        readOK = false;
        return DVDSeekAsyncPrio(&info, offset, SeekCallback, priority) != 0;
    }
    DVDCancelAsync(&info.cb, NULL);
    pending = DVD_SEEK;
    return true;
}

DvdCallback* DvdFile::OnComplete(s32 result, DvdCommand command) {
    DvdCallback* handler = NULL;
    if (command == DVD_READ && result >= 0) {
        readOK = true;
    }
    DvdCommand next = pending;
    pending = DVD_IDLE;
    switch (next) {
    case DVD_SEEK:
        SeekAsync(offset);
        break;
    case DVD_READ:
        ReadAsync(buffer, length, offset);
        break;
    default:
        if (callback) {
            handler = callback;
            callback = NULL;
        }
        break;
    }
    return handler;
}

static void AlignTransfer(void** dest, s32* count, s32* position) {
    if (dest) {
        void* aligned = reinterpret_cast<void*>((reinterpret_cast<unsigned long>(*dest) + 31) & ~31UL);
        if (*dest != aligned) {
            *dest = aligned;
            *count -= 32;
        }
    }
    if (count) {
        s32 aligned;
        s32 value = *count;
        aligned = value & ~31;
        if (value != aligned) {
            *count = aligned;
        }
    }
    if (position) {
        s32 aligned = (*position + 3) & ~3;
        if (*position != aligned) {
            *position = aligned;
        }
    }
}

bool DvdWait::Complete(DvdFile*, s32, DvdCommand) {
    done = true;
    return false;
}

void DvdFile::OnOther() {}
void DvdFile::OnRetry() {}
void DvdFile::OnCanceled() {}
void DvdFile::OnIgnored() {}
void DvdFile::OnMotorStopped() {}
void DvdFile::OnWrongDisc() {}
void DvdFile::OnCoverOpen() {}
void DvdFile::OnNoDisc() {}
void DvdFile::OnWaiting() {}
void DvdFile::OnBusy() {}
void DvdFile::OnEnd() {}
void DvdFile::OnFatalError() {}
void DvdFile::OnCoverClosed() {}
void DvdFile::OnPausing() {}

int DvdCallback::Status() { return 0; }
