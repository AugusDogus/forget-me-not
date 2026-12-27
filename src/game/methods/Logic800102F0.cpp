#include "game/FrameEvents.h"
#include "game/List.h"

enum {
    TicksPerMinute = 600,
    TicksPerDay = TicksPerMinute * 60 * 24,
    TicksPerYear = TicksPerDay * 40
};

static inline u32 FindChapter(const GameTime& time) {
    u32 year = time.ticks / TicksPerYear;
    u32 chapter;
    for (chapter = 0; chapter < 6; ++chapter) {
        if (year < chapterYears[chapter]) {
            break;
        }
        year -= chapterYears[chapter];
    }
    return chapter;
}

static inline u32 CurrentChapter(const GameTime& time) {
    u32 chapter = FindChapter(time);
    if (chapter >= 6) {
        chapter = 5;
    }
    return chapter;
}

static inline u32 ChapterStart(u32 chapter) {
    u32 years = 0;
    for (u32 i = 0; i < chapter; ++i) {
        years += chapterYears[i];
    }
    return years * TicksPerYear;
}

static inline u32 Day(const GameTime& time) {
    return time.ticks / TicksPerDay % 10;
}

extern "C" {
void AdvanceGameClock(GameClock* clock) {
    clock->flag0B = false;
    if (clock->running) {
        u32 day = Day(*clock);
        u32 chapter = CurrentChapter(*clock);
        clock->ticks += 20;
        u32 nextDay = Day(*clock);
        u32 nextChapter = CurrentChapter(*clock);
        if (!clock->flag09 && day != nextDay) {
            clock->ticks -= 20;
            clock->suspended = true;
            return;
        }
        clock->suspended = false;
        if (day != nextDay) {
            clock->flag0B = true;
        }
        if (chapter != nextChapter || FindChapter(*clock) >= 6) {
            clock->flag0C = true;
        }
    }
}

void SetTimeBeforeChapterStart(GameTime* time) {
    time->ticks = ChapterStart(FindChapter(*time));
    time->ticks -= TicksPerMinute;
}

void SetTimeToNextChapter(GameTime* time) {
    time->ticks = ChapterStart(CurrentChapter(*time) + 1);
}
}

#ifdef AWL_HOST
#include "game/FieldActor.h"
typedef ItemGroup ItemActorLink;
#else
struct ActorHandle {
    u32 field00;
    s32 id;
};

struct ItemActorLink : ListNode<ItemActorLink> {
    ActorHandle* handle;
};
#endif

extern "C" {
extern ItemActorLink lbl_802E8EFC;

ItemActorLink* FindActorLinkById(IntrusiveList<ItemActorLink>* list, s32 id) {
    ListNode<ItemActorLink>* link = list->head.next;
    ListNode<ItemActorLink>* end = &list->tail;
    while (link != end) {
        ItemActorLink* actor = link->value;
        ListNode<ItemActorLink>* next = link->next;
#ifdef AWL_HOST
        if (actor->id == id) {
#else
        if (actor->handle->id == id) {
#endif
            return actor;
        }
        link = next;
    }
    return &lbl_802E8EFC;
}
}
