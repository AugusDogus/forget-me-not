#ifndef GAME_DVD_H
#define GAME_DVD_H

#include "dolphin/dvd.h"

class DvdFile;

enum DvdCommand {
    DVD_IDLE,
    DVD_SEEK,
    DVD_READ
};

struct DvdCallback {
    virtual bool Complete(DvdFile*, s32 result, DvdCommand command) = 0;
    virtual ~DvdCallback() {}
    virtual int Status();
};

struct DvdWait : DvdCallback {
    DvdWait() : done(false) {}
    virtual bool Complete(DvdFile*, s32 result, DvdCommand command);
    virtual ~DvdWait();
    bool done;
};

class DvdFile {
private:
    DVDFileInfo info;
    void* buffer;
    s32 length;
    s32 offset;
    DvdCommand pending;
    s32 priority;
    u32 alignedSize;
    bool open;
    bool readOK;
    DvdCallback* callback;

public:
    DvdFile(char* name, s32 priority);
    u32 Size() const { return alignedSize; }
#ifdef AWL_HOST
    // DVD transfers are cache-line padded. Disc-format offsets use the file length.
    u32 DataSize() const { return info.length; }
    bool IsOpen() const { return open; }
    s32 ReadArchive(void* dest, const char* path);
#endif
    void SetCallback(DvdCallback* value) { callback = value; }
    bool Open(char* name);
    bool Close();
    bool IsBusy();
    s32 Read(void* buffer, u32 length, s32 offset);
    bool ReadAsync(void* buffer, u32 length, s32 offset);
    bool SeekAsync(s32 offset);
    void Reset(s32 priority);

    virtual DvdCallback* OnComplete(s32 result, DvdCommand command);
    virtual void OnFatalError();
    virtual void OnEnd();
    virtual void OnBusy();
    virtual void OnWaiting();
    virtual void OnCoverClosed();
    virtual void OnNoDisc();
    virtual void OnCoverOpen();
    virtual void OnWrongDisc();
    virtual void OnMotorStopped();
    virtual void OnPausing();
    virtual void OnIgnored();
    virtual void OnCanceled();
    virtual void OnRetry();
    virtual void OnOther();
    virtual ~DvdFile();
    virtual s32 Poll();

};

bool LeaveDvdDirectory(const char* path);

struct DvdErrorScreen;
extern DvdErrorScreen* gDvdErrorScreen;
extern "C" void CheckDvdErrors(DvdErrorScreen*, bool update);

#endif
