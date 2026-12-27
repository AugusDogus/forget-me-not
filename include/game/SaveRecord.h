#ifndef GAME_SAVE_RECORD_H
#define GAME_SAVE_RECORD_H

struct SaveRecord {
    virtual ~SaveRecord() {}
    virtual void Transfer(void*) = 0;
};

#endif
