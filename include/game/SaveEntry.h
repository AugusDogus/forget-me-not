#ifndef GAME_SAVE_ENTRY_H
#define GAME_SAVE_ENTRY_H

struct SaveEntry {
    virtual ~SaveEntry() {}

    virtual void Serialize(void*) = 0;
};

#endif
