#include "dolphin/types.h"

struct EventFrame;

struct EventTrack {
    u32 count;
    EventFrame* frames;
};

// DispatchAnimationFrameEvents reads the kind first, then only the payload for that command.
enum EventKind {
    PlaySound = 0,
    StopSound = 1,
    StepWithEffect = 4,
    Step = 5,
    GroundSound = 6,
    AlternateGroundSound = 7,
    GroundEffect = 8,
    Rumble = 10,
    NoAction = 12,
};

struct EventHeader {
    u32 kind;
};

struct SoundEvent {
    EventHeader header;
    u16 sound;
};

struct RumbleEvent {
    EventHeader header;
    u8 pattern;
};

extern "C" {
extern EventFrame frames00[], frames01[], frames02[], frames03[], frames04[];
extern EventFrame frames05[], frames06[], frames07[], frames08[], frames09[];
extern EventFrame frames10[], frames11[], frames12[], frames13[], frames14[];
extern EventFrame frames15[], frames16[], frames17[], frames18[], frames19[];
extern EventFrame frames20[], frames21[], frames22[], frames23[], frames24[];
extern EventFrame frames25[], frames26[], frames27[], frames28[], frames29[];
extern EventFrame frames30[], frames31[], frames32[], frames33[], frames34[];
extern EventFrame frames35[], frames36[];

// The larger effect records live alongside the frame lists.
extern EventHeader effect02, effect03, effect04, effect20, effect07, effect08;
extern EventHeader effect09, effect10, effect11, effect12, effect13, effect24;
}

// Suffixes are indices in animationTracks, independent of storage order.
EventHeader noAction07 = {NoAction};
EventHeader* end07[] = {&noAction07};
EventHeader step00 = {Step};
EventHeader* events00[] = {&step00};
EventHeader step01 = {StepWithEffect};
EventHeader* events01[] = {&step01};
EventTrack track00 = {2, frames00};
EventTrack track01 = {2, frames01};

SoundEvent play02 = {{PlaySound}, 0x106};
EventHeader* events02[] = {&effect02, &play02.header};
EventTrack track02 = {1, frames02};

SoundEvent play03 = {{PlaySound}, 0xF4};
SoundEvent stop03 = {{StopSound}, 0xF4};
EventHeader* events03[] = {&effect03, &play03.header};
EventHeader* events04[] = {&effect04, &play03.header};
EventHeader* end03[] = {&stop03.header};
EventTrack track03 = {2, frames03};
EventTrack track04 = {2, frames04};
EventHeader* events20[] = {&effect20};
EventTrack track20 = {1, frames20};

SoundEvent play05 = {{PlaySound}, 0xF9};
RumbleEvent rumble05 = {{Rumble}, 1};
EventTrack track05 = {1, frames05};
SoundEvent play06 = {{PlaySound}, 0x131};
EventHeader* events06[] = {&play06.header};
EventTrack track06 = {2, frames06};
EventHeader* events07[] = {&effect07};
EventTrack track07 = {2, frames07};
EventHeader* events08[] = {&effect08};
EventTrack track08 = {1, frames08};

SoundEvent play09 = {{PlaySound}, 0xED};
EventHeader* events09[] = {&effect09, &play09.header};
EventTrack track09 = {1, frames09};
SoundEvent play10 = {{PlaySound}, 0x130};
EventHeader* events10[] = {&effect10, &play10.header};
EventTrack track10 = {1, frames10};
SoundEvent play11 = {{PlaySound}, 0x102};
EventHeader* events11[] = {&play11.header};
EventHeader* end11[] = {&effect11};
EventTrack track11 = {2, frames11};

SoundEvent play13 = {{PlaySound}, 4};
SoundEvent stop14 = {{StopSound}, 4};
EventHeader* events12[] = {&effect12};
EventHeader* events13[] = {&effect13, &play13.header};
EventHeader* events14[] = {&stop14.header};
EventTrack track12 = {1, frames12};
EventTrack track13 = {1, frames13};
EventTrack track14 = {1, frames14};

SoundEvent play15 = {{PlaySound}, 0xD9};
EventHeader* events15[] = {&play15.header};
EventTrack track15 = {2, frames15};
SoundEvent play16 = {{PlaySound}, 0xDF};
EventHeader* events16[] = {&play16.header};
EventTrack track16 = {1, frames16};
SoundEvent play17 = {{PlaySound}, 0xF5};
EventHeader* events17[] = {&play17.header};
EventTrack track17 = {1, frames17};

EventHeader groundSound18 = {GroundSound};
EventHeader groundEffect = {GroundEffect};
EventHeader* events18[] = {&groundSound18};
EventHeader* end18[] = {&groundEffect};
EventTrack track18 = {3, frames18};
EventHeader groundSound19 = {AlternateGroundSound};
EventHeader* events19[] = {&groundSound19};
EventTrack track19 = {3, frames19};

SoundEvent play21 = {{PlaySound}, 0xC4};
EventHeader* events21[] = {&play21.header};
EventTrack track21 = {1, frames21};
SoundEvent play22 = {{PlaySound}, 0xF3};
EventHeader* events22[] = {&play22.header};
EventTrack track22 = {1, frames22};
SoundEvent play23 = {{PlaySound}, 0xC3};
EventHeader* events23[] = {&play23.header};
SoundEvent play24 = {{PlaySound}, 0x12B};
EventHeader* events24[] = {&play24.header, &effect24};
EventTrack track23 = {1, frames23};
EventTrack track24 = {1, frames24};

SoundEvent play25 = {{PlaySound}, 0xEB};
EventHeader* events25[] = {&play25.header};
SoundEvent stop26 = {{StopSound}, 0xEB};
EventHeader* events26[] = {&stop26.header};
SoundEvent play27 = {{PlaySound}, 0xB7};
EventHeader* events27[] = {&play27.header};
SoundEvent stop28 = {{StopSound}, 0xB7};
EventHeader* events28[] = {&stop28.header};
EventTrack track25 = {1, frames25};
EventTrack track26 = {1, frames26};
EventTrack track27 = {1, frames27};
EventTrack track28 = {1, frames28};

SoundEvent play29 = {{PlaySound}, 0x105};
EventHeader* events29[] = {&play29.header};
EventTrack track29 = {1, frames29};
SoundEvent play30 = {{PlaySound}, 0xEF};
EventHeader* events30[] = {&play30.header};
EventTrack track30 = {1, frames30};
SoundEvent play31 = {{PlaySound}, 0x105};
EventHeader* events31[] = {&play31.header};
EventTrack track31 = {1, frames31};
SoundEvent play32 = {{PlaySound}, 0xEF};
EventHeader* events32[] = {&play32.header};
EventTrack track32 = {1, frames32};
SoundEvent play33 = {{PlaySound}, 0xF2};
EventHeader* events33[] = {&play33.header};
EventTrack track33 = {1, frames33};
SoundEvent play34 = {{PlaySound}, 0x105};
EventHeader* events34[] = {&play34.header};
EventTrack track34 = {1, frames34};
SoundEvent play35 = {{PlaySound}, 0x105};
EventHeader* events35[] = {&play35.header};
EventTrack track35 = {1, frames35};
SoundEvent play36 = {{PlaySound}, 0xF8};
EventHeader* events36[] = {&play36.header};
EventTrack track36 = {1, frames36};
