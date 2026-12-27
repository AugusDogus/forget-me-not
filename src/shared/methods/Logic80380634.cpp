#include "game/ActorModel.h"
#include "game/MapCondition.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/Room.h"
#include "game/RoomObjects.h"
#include "game/Task.h"

#ifndef AWL_HOST
inline RoomPieceFlag::~RoomPieceFlag() {}
#endif

inline RoomObjectCursor::RoomObjectCursor(ObjectTreeData* tree) : depth(-1) {
    if (tree) {
        depth = 0;
        stack[0].node = &tree->root;
        stack[0].branch = 0;
        offset = 0;
    }
}

inline ObjectNode* RoomObjectCursor::Current() const {
    if (depth < 0) {
        return 0;
    }
    return stack[depth].node;
}

inline void RoomObjectCursor::Pop() {
    ObjectNode* node = stack[depth].node;
    if (node->Leaf()) {
        offset += node->count;
    }
    --depth;
    if (depth >= 0) {
        ++stack[depth].branch;
    }
}

inline void RoomObjectCursor::Next() {
    while (depth >= 0) {
        Frame& frame = stack[depth];
        while (frame.branch < 4) {
            ObjectNode* child = frame.node->Child(frame.branch);
            if (child) {
                Push(child);
                return;
            }
            ++frame.branch;
        }
        Pop();
    }
}

inline RoomObjectCursor RoomObjectCursor::operator++(int) {
    RoomObjectCursor previous = *this;
    do {
        Next();
    } while (depth >= 0 && !stack[depth].node->Leaf());
    return previous;
}

#ifdef AWL_HOST
#include "game/List.inl"
#include "game/RoomFacility.h"
#else
struct RoomPlacedEntry : RoomEntry {
    RoomPlacedEntry(s32 id, s32 kind, const Vec* position, const Vec* direction, f32 a, f32 b,
                    RoomPiece* owner, GplResource* resource);
    s32 kind;
    s32 state;
    GplInstance* display;
    s32 fieldDC;
    s32 fieldE0;
    Vec first, second;
    RoomPiece* owner;
    GplResource* resource;
    s32 parameter;
    u32 field108;
};
#endif

extern "C" {
extern const RoomArchive roomArchives[];
RoomPiece* CreateRoomObject(RoomPieces*, s32);
}

static inline s32 CountPoints(ObjectTreeData* tree) {
    s32 count = 0;
    RoomObjectCursor cursor(tree);
    while (ObjectNode* node = (cursor++).Current()) {
        count += node->count;
    }
    return count;
}

// The room range copies the selected model pointer. Additional pieces use the
// table slot directly. Keeping that distinction preserves MWCC code generation.
template <class LoopModel>
static inline void PlacePiece(RoomPiece* piece, const ObjectPoint* point, GplInstance** instances,
                              ActorModel** models) {
    enum { FirstModel = 200, FirstLoopingModel = 400 };

    u32 index;
    if (point->id >= FirstModel) {
        if (point->id >= FirstLoopingModel) {
            index = point->id - FirstLoopingModel;
            piece->flags[5].Set();
            LoopModel model = models[index];
            model->SetLoop(1);
        } else {
            index = point->id - FirstModel;
        }
        piece->models = models;
    } else {
        index = point->id;
        piece->geometry = instances;
    }
    piece->index = index;
    piece->parent = point->transform;
    PSMTXCopy(point->transform, piece->matrix);
}

#ifdef __MWERKS__
#pragma push
#pragma opt_dead_assignments off
#endif
extern "C" void PlaceRoomObjects(RoomObject* self, s32 room) {
    TaskManager* tasks = gTasks;
    RoomPieces* pieces = gRoomObjects;

    s32 id;
    s32 index = 0;
    for (id = roomArchives[room].firstPiece; id < roomArchives[room].endPiece; ++index, ++id) {
        RoomPiece* piece = CreateRoomObject(pieces, id);
        piece->flags[1].Set();
        const ObjectPoint* point = GetRoomObjectPoint(self->tree3, index);
        PlacePiece<ActorModel*>(piece, point, self->instances, self->models);
        if (MapCondition(id)) {
            piece->flags[0].Set();
        }
    }

    s32 count = CountPoints(self->tree3);
    for (s32 extra = 0x139; index < count; ++index, ++extra) {
        RoomPiece* piece = CreateRoomObject(pieces, extra);
        const ObjectPoint* point = GetRoomObjectPoint(self->tree3, index);
        PlacePiece<ActorModel* const&>(piece, point, self->instances, self->models);
        piece->flags[0].Set();
        piece->flags[1].Set();
    }

    s32 tree4Index;
    count = CountPoints(self->tree4);
    for (tree4Index = 0, id = 0x1B9; tree4Index < count; ++tree4Index, ++id) {
        RoomPiece* piece = CreateRoomObject(pieces, id);
        const ObjectPoint* point = GetRoomObjectPoint(self->tree4, tree4Index);
        PlacePiece<ActorModel* const&>(piece, point, self->instances, self->models);
        piece->flags[0].Set();
        piece->flags[4].Set();
    }

    s32 tree5Index;
    count = CountPoints(self->tree5);
    for (tree5Index = 0, id = 0x1C4; tree5Index < count; ++tree5Index, ++id) {
        RoomPiece* piece = CreateRoomObject(pieces, id);
        const ObjectPoint* point = GetRoomObjectPoint(self->tree5, tree5Index);
        PlacePiece<ActorModel* const&>(piece, point, self->instances, self->models);
        piece->flags[0].Set();
        piece->flags[2].Set();
        piece->flags[3].Set();
    }

    void* taskAddress;
    RoomPiece* owner;
    const RoomPlacement* place = roomPlacements[room];
    if (place) {
        for (s32 entryId = 0xD3; place->kind != -1; ++place, ++entryId) {
            owner = FindRoomObjectById(pieces, place->id);
#ifdef AWL_HOST
            Vec position = place->position;
            FacilityObject* entry = new ("RoomObject.cpp", 826)
                FacilityObject(entryId, place->kind, &position, &place->direction, owner,
                               GetRoomGplResource(self), place->field24, place->field28);
            taskAddress = entry;
            entry->message = place->parameter;
#else
            RoomPlacedEntry* entry = new ("RoomObject.cpp", 826)
                RoomPlacedEntry(entryId, place->kind, &place->position, &place->direction,
                                place->field24, place->field28, owner, GetRoomGplResource(self));
            taskAddress = entry;
            entry->parameter = place->parameter;
#endif
            self->entries.Append(entry);

            // Mirror the nullable base conversion emitted for the Task subobject.
            if (entry) {
                taskAddress = &static_cast<Task&>(*entry);
            }
            tasks->Register(static_cast<Task*>(taskAddress), 0xD000);
        }
    }

    RoomPiece* piece = FindRoomObjectById(pieces, 0x8F);
    if (piece) {
        piece->alpha = 128;
        piece->flags[2].Set();
        piece->flags[3].Set();
        piece->flags[1].Clear();
    }
}
#ifdef __MWERKS__
#pragma pop
#endif
