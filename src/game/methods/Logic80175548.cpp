#include "game/Memory.h"
#include "game/Preload.h"
#include "dolphin/gx/GXGet.h"
#include "game/Directions.h"
#include "game/VectorMath.h"
#include "game/List.inl"
#include "game/Task.h"

extern "C" void PreloadTextureObject(PreloadTexture*, const GXTexObj*);

PreloadGroup::~PreloadGroup() {
    if (textures) {
        delete[] textures;
        textures = NULL;
    }
}

extern "C" void LoadPreloadGroup(PreloadGroup* self, TexturePalette* palette) {
    s32 i;
    s32 count = palette->Count();
    self->textures = new ("PreloadManager.cpp", 374) PreloadTexture[count];
    for (i = 0; i < count; ++i) {
        GXTexObj obj;
        InitTexture(&obj, palette->Entry(i));
        PreloadTextureObject(&self->textures[i], &obj);
    }
}

extern "C" s32 GetPreloadBankFreeSpace(const PreloadBank* bank) {
    if (bank->used >= bank->capacity)
        return 0;
    return bank->capacity - bank->used;
}

struct TurnController {
    u32 field00;
    Vec target;
    Vec direction;
    f32 step;
};

extern "C" Vec NormalizeOrUnitZ(const Vec* value) {
    if (0.0f != PSVECMag(value)) {
        Vec result;
        PSVECNormalize(value, &result);
        return result;
    }
    return unitZ;
}

extern "C" Vec* UpdateTurnDirection(TurnController* self) {
    if (0.0f != self->step) {
        Mtx rotation;
        PSMTXRotRad(rotation, 'y', 0.017453292f * self->step);
        Vec direction = self->direction;
        PSMTXMultVec(rotation, &direction, &self->direction);
        Vec result;
        result = NormalizeOrUnitZ(&self->direction);
        CopyVector(&self->direction, &result);
        if (PSVECDotProduct(&self->target, &self->direction) > 0.99f) {
            CopyVector(&self->direction, &self->target);
            self->step = 0.0f;
        }
    }
    return &self->direction;
}

#include "game/QueueItem.h"

struct Task8017617C;
extern Task8017617C* gTask8017617C;

struct Task8017617C : Task, Singleton<Task8017617C, &gTask8017617C> {
    typedef ListNode<QueueItem> Link;
    typedef IntrusiveList<QueueItem> Queue;

    Task8017617C();
    virtual ~Task8017617C();
    virtual s32 BeginUpdate(u32 events);

    u32 current;
    Queue queues[2];
    s32 counts[2];
};

extern "C" void ResetTaskQueues(Task8017617C* self);

Task8017617C::Task8017617C() : Singleton<Task8017617C, &gTask8017617C>(this) {
    ResetTaskQueues(this);
}

Task8017617C::~Task8017617C() {
    ResetTaskQueues(this);
}

s32 Task8017617C::BeginUpdate(u32) {
    Link* node;
    u32 i;
    u32 source;
    s32 difference;
    u32 dest;
    current = (current + 1) & 1;
    for (i = 0; i < 2; ++i) {
        Queue* queue = &queues[i];
        node = queue->head.next;
        while (node != &queue->tail) {
            QueueItem* item = node->value;
            if (item->marked == 1) {
                Link* old = node;
                node = node->next;
                old->Detach();
                --counts[i];
            } else {
                item->marked = 1;
                node = node->next;
            }
        }
    }

    difference = counts[0] - counts[1];
    if (difference > 1) {
        source = 0;
        dest = 1;
    } else if (difference < -1) {
        difference = -difference;
        source = 1;
        dest = 0;
    } else {
        return 0;
    }

    Queue* queue = &queues[source];
    node = queue->head.next;
    for (; difference > 1 && node != &queue->tail; node = node->next) {
        node->value->queue = dest;
        Link* moved = node;
        node = node->next;
        moved->Detach();
        queues[dest].Append(moved);
        --counts[source];
        ++counts[dest];
        difference -= 2;
    }
    return 0;
}

QueueItem::QueueItem() : ListNode<QueueItem>(this), marked(0), queue(0) {}

template struct IntrusiveList<QueueItem>;
#ifdef AWL_HOST
template struct ListNode<QueueItem>;
#endif

#ifdef AWL_HOST
#include "sdk/boot.h"
extern "C" Task* AwlCreateTaskQueues(const char* source, int line) {
    return new (source, line) Task8017617C;
}
#endif
