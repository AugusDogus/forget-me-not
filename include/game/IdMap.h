#ifndef GAME_ID_MAP_H
#define GAME_ID_MAP_H

#include "dolphin/types.h"

struct IdPair {
    s32 key;
    s32 value;
};

enum IdColumn { KeyColumn, ValueColumn };

template <IdColumn Column> struct IdQuery {
    explicit IdQuery(s32 id) : id(id) {}
    virtual bool Matches(const IdPair* pair) const = 0;
    virtual s32 Read(const IdPair* pair) const = 0;
    s32 id;
};

struct ByKey : IdQuery<KeyColumn> {
    explicit ByKey(s32 key) : IdQuery<KeyColumn>(key) {}
    bool Matches(const IdPair* pair) const;
    s32 Read(const IdPair* pair) const;
};

struct ByValue : IdQuery<ValueColumn> {
    explicit ByValue(s32 value) : IdQuery<ValueColumn>(value) {}
    bool Matches(const IdPair* pair) const;
    s32 Read(const IdPair* pair) const;
};

template <IdColumn Column>
s32 FindId(u32 count, const IdPair* pairs, const IdQuery<Column>* query) {
    const IdPair* pair;
    for (u32 i = 0; i < count; ++i) {
        pair = &pairs[i];
        if (query->Matches(pair)) {
            return query->Read(pair);
        }
    }
    return -1;
}

#endif
