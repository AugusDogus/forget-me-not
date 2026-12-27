#include "game/FileManager.h"

struct MessagePath {
    const char* packed;
    const char* filename;
};

struct MessageTableHeader {
    u32 fields[2];
    u32 offsets[];
};

struct MessageTable {
    MessageTable() : header(NULL) {}

    virtual ~MessageTable() {}

    const MessageTableHeader* header;
};

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SavedNames NameList;
#else
struct NameReader {
    NameReader();

    virtual ~NameReader() {}

    u32 count;
    const u32* arguments;
    const u8* Step(const u8*);
};

struct NameLength : NameReader {
    NameLength() : length(0) {}

    virtual ~NameLength() {}

    u32 length;
};

struct NameList {
    u8 fields[8];
    u8 names[58][15];
};

struct NameSave {
    u8 fields[0x11D00];
    NameList names;
    u8 fieldsAfter[0x27E54 - 0x11D00 - sizeof(NameList)];
    s32 spouse;
};
#endif

struct MessageBank;
extern "C" {
extern const MessagePath messageBankPaths[];
extern MessageBank* gMessageBank;
#ifndef AWL_HOST
extern NameSave* gSaveGame;
#endif
}

struct MessageBank {
    enum Id {
        ItemDescription = 59,
        ItemDescription01,
        ItemDescription02,
        ItemDescription03,
        Line = 63,
        People = 64,
        Strings = 65,
        Structure = 66,
        FarmCrop = 69
    };

    u8 buffer[0x11E80];

    const MessageTableHeader* Load(u8 bank) {
        const MessagePath& path = messageBankPaths[bank];
        if (!path.packed) {
            return static_cast<const MessageTableHeader*>(gFiles->Load(path.filename));
        }
        gFiles->Read(path.packed, buffer);
        return reinterpret_cast<const MessageTableHeader*>(buffer);
    }

    const MessageTableHeader* Select(u8 bank, u32& index) {
        // The item description bank starts a new file every 335 records.
        if (bank == ItemDescription) {
            if (index > 1004) {
                bank = ItemDescription03;
                index -= 1005;
            } else if (index > 669) {
                bank = ItemDescription02;
                index -= 670;
            } else if (index > 334) {
                bank = ItemDescription01;
                index -= 335;
            }
        }
        return Load(bank);
    }

    static void Find(const MessageTableHeader* data, u32 index, const u8*& result) {
        MessageTable table;
        table.header = data;
        result = reinterpret_cast<const u8*>(table.header) + table.header->offsets[index];
    }

    const u8* Get(u8 bank, u32 index) {
        const MessageTableHeader* header = Select(bank, index);
        const u8* result;
        Find(header, index, result);
        return result;
    }

    void Get(u8 bank, u32 index, const u8*& result) {
        const MessageTableHeader* header = Select(bank, index);
        Find(header, index, result);
    }

    void GetDirect(u8 bank, u32 index, const u8*& result) {
        const MessageTableHeader* header = Load(bank);
        Find(header, index, result);
    }
};

#ifdef AWL_HOST
extern "C" u32 CountMessageBytes(const u8*);
#endif
static inline u32 ReadLength(const u8*& token) {
#ifdef AWL_HOST
    // Use the original byte-counting visitor and its complete Message vtable.
    u32 length = CountMessageBytes(token);
    token = NULL;
    return length;
#else
    NameLength reader;
    while (token) {
        token = reader.Step(token);
    }
    return reader.length;
#endif
}

static inline u32 NameSize(const u8* token) {
    return ReadLength(token);
}

static inline const u8* SavedName(u32 slot, const u8* fallback) {
    const NameList* names = &gSaveGame->names;
    const u8* name = names->names[slot];
    return NameSize(name) > 1 ? name : fallback;
}

static inline void DefaultPersonName(u32 id, const u8*& fallback) {
    gMessageBank->Get(MessageBank::People, id, fallback);
}

static inline void DefaultString(u32 id, const u8*& fallback) {
    u8 code = MessageBank::Strings;
    gMessageBank->GetDirect(code, id, fallback);
}

#ifdef __MWERKS__
// Keep the bank selection in the inlined lookups, even for known bank IDs.
#pragma push
#pragma opt_propagation off
#endif

extern "C" const u8* GetFarmCropName(u32 id) {
    const u8* fallback;
    {
        u32 index = id;
        const MessageTableHeader* header = gMessageBank->Select(MessageBank::FarmCrop, index);
        MessageTable table;
        table.header = header;
        fallback = reinterpret_cast<const u8*>(table.header) + table.header->offsets[index];
    }
    switch (id) {
    case 19:
        return SavedName(4, fallback);
    case 20:
        return SavedName(5, fallback);
    case 21:
        return SavedName(6, fallback);
    case 22:
        return SavedName(7, fallback);
    case 23:
        return SavedName(8, fallback);
    case 50:
        return SavedName(9, fallback);
    case 51:
        return SavedName(10, fallback);
    case 52:
        return SavedName(11, fallback);
    case 53:
        return SavedName(12, fallback);
    case 24:
        return SavedName(13, fallback);
    case 25:
        return SavedName(14, fallback);
    case 26:
        return SavedName(15, fallback);
    case 27:
        return SavedName(16, fallback);
    case 54:
        return SavedName(17, fallback);
    case 55:
        return SavedName(18, fallback);
    case 56:
        return SavedName(19, fallback);
    case 57:
        return SavedName(20, fallback);
    case 28:
        return SavedName(21, fallback);
    case 29:
        return SavedName(22, fallback);
    case 30:
        return SavedName(23, fallback);
    case 31:
        return SavedName(24, fallback);
    case 58:
        return SavedName(25, fallback);
    case 59:
        return SavedName(26, fallback);
    case 60:
        return SavedName(27, fallback);
    case 76:
        return SavedName(28, fallback);
    case 77:
        return SavedName(29, fallback);
    case 78:
        return SavedName(30, fallback);
    case 79:
        return SavedName(31, fallback);
    case 80:
        return SavedName(32, fallback);
    case 81:
        return SavedName(33, fallback);
    case 82:
        return SavedName(34, fallback);
    case 83:
        return SavedName(35, fallback);
    case 84:
        return SavedName(36, fallback);
    default:
        return fallback;
    }
}

extern "C" const u8* GetPersonName(s32 id) {
    switch (id) {
    case 73:
        id = gSaveGame->spouse;
        break;
    }
    const u8* fallback;
    {
        u32 index = id;
        const MessageTableHeader* header = gMessageBank->Select(MessageBank::People, index);
        MessageTable table;
        table.header = header;
        fallback = reinterpret_cast<const u8*>(table.header) + table.header->offsets[index];
    }
    switch (id) {
    case 0:
        return SavedName(0, fallback);
    case 1:
        return SavedName(2, fallback);
    default:
        return fallback;
    }
}

extern "C" const u8* GetDialogueSpeakerName(s32 id) {
    const u8* token;
    switch (id) {
    case 0: {
        const u8* fallback;
        DefaultPersonName(id, fallback);
        const NameList* names = &gSaveGame->names;
        const u8* name = names->names[0];
        token = name;
        return ReadLength(token) > 1 ? name : fallback;
    }
    case 1: {
        const u8* fallback;
        DefaultPersonName(id, fallback);
        const NameList* names = &gSaveGame->names;
        const u8* name = names->names[2];
        token = name;
        return ReadLength(token) > 1 ? name : fallback;
    }
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38: {
        MessageBank* bank = gMessageBank;
        return bank->Get(MessageBank::People, id);
    }
    case 49:
        return gSaveGame->names.names[37];
    case 50:
        return gSaveGame->names.names[38];
    case 51:
        return gSaveGame->names.names[39];
    case 52:
        return gSaveGame->names.names[40];
    case 53:
        return gSaveGame->names.names[41];
    case 54:
        return gSaveGame->names.names[42];
    case 55:
        return gSaveGame->names.names[43];
    case 56:
        return gSaveGame->names.names[44];
    case 57:
        return gSaveGame->names.names[45];
    case 58:
        return gSaveGame->names.names[46];
    case 59:
        return gSaveGame->names.names[47];
    case 60:
        return gSaveGame->names.names[48];
    case 61:
        return gSaveGame->names.names[49];
    case 62:
        return gSaveGame->names.names[50];
    case 63:
        return gSaveGame->names.names[51];
    case 64:
        return gSaveGame->names.names[52];
    case 39:
    case 40: {
        const u8* fallback;
        DefaultString(188, fallback);
        const NameList* names = &gSaveGame->names;
        const u8* name = names->names[53];
        token = name;
        return ReadLength(token) > 1 ? name : fallback;
    }
    case 41:
    case 42:
    case 43: {
        const u8* fallback;
        DefaultString(189, fallback);
        const NameList* names = &gSaveGame->names;
        const u8* name = names->names[54];
        token = name;
        return ReadLength(token) > 1 ? name : fallback;
    }
    default:
        return NULL;
    }
}

extern "C" const u8* GetAlternatePlayerName() {
    u8 code = MessageBank::People;
    const u8* fallback;
    gMessageBank->GetDirect(code, 0, fallback);
    const NameList* names = &gSaveGame->names;
    const u8* name = names->names[1];
    return NameSize(name) > 1 ? name : fallback;
}

extern "C" const u8* GetLineMessage(u8 index) {
    MessageBank* bank = gMessageBank;
    return bank->Get(MessageBank::Line, index);
}

extern "C" const u8* GetStringMessage(u16 index) {
    MessageBank* bank = gMessageBank;
    return bank->Get(MessageBank::Strings, index);
}

extern "C" const u8* GetStructureMessage(u8 index) {
    MessageBank* bank = gMessageBank;
    return bank->Get(MessageBank::Structure, index);
}

#ifdef __MWERKS__
#pragma pop
#endif
