#ifndef GAME_FILE_UPDATER_H
#define GAME_FILE_UPDATER_H

#include "game/Task.h"

struct FileUpdater;
extern "C" FileUpdater* gFileUpdater;

struct FileUpdater : Task, Singleton<FileUpdater, &gFileUpdater> {
    FileUpdater();
    ~FileUpdater();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    void Start();
    void Finish();

    enum { Idle = 3 };

    bool done;
    s32 current;
    bool updated[2];
};

#ifdef AWL_HOST
extern "C" bool IsFileUpdateDone(const FileUpdater*);
extern "C" void SelectFileUpdate(FileUpdater*, s32 value);
#endif

#endif
