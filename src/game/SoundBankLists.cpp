#include "dolphin/types.h"

// These short archive names share the bank directory with the longer names in SoundNames.cpp.
#ifdef __MWERKS__
#pragma push
#pragma section sconst_type ".sdata"
#endif
extern const char endingName[] = "ENDING";
extern const char event01Name[] = "EVENT01";
extern const char event02Name[] = "EVENT02";
extern const char event03Name[] = "EVENT03";
extern const char event04Name[] = "EVENT04";
extern const char event05Name[] = "EVENT05";
extern const char event06Name[] = "EVENT06";
extern const char event07Name[] = "EVENT07";
extern const char event08Name[] = "EVENT08";
extern const char mini01Name[] = "Mini01";
extern const char mini02Name[] = "Mini02";
extern const char nameEntryName[] = "NAME";
extern const char record2Name[] = "RECORD2";
extern const char record4Name[] = "RECORD4";
extern const char subName[] = "SUB";
extern const char titleName[] = "TITLE";
#ifdef __MWERKS__
#pragma pop
#endif

// A bank with songs stores the list of IDs up to the terminator.
enum { End = 0xFFFF };

extern const u16 bokujyo01Songs[] = {0, End};
extern const u16 bokujyo02Songs[] = {9, End};
extern const u16 endingSongs[] = {30, End};
extern const u16 event01Songs[] = {28, End};
extern const u16 event02Songs[] = {17, End};
extern const u16 event03Songs[] = {7, End};
extern const u16 event04Songs[] = {8, End};
extern const u16 event05Songs[] = {6, End};
extern const u16 event06Songs[] = {2, End};
extern const u16 event07Songs[] = {27, End};
extern const u16 event08Songs[] = {3, End};
extern const u16 kankyou01Songs[] = {21, End};
extern const u16 kankyou02Songs[] = {22, End};
extern const u16 kankyou03Songs[] = {23, End};
extern const u16 kankyou04Songs[] = {24, End};
extern const u16 kankyou05Songs[] = {20, End};
extern const u16 mini01Songs[] = {18, End};
extern const u16 mini02Songs[] = {19, End};
extern const u16 nameEntrySongs[] = {26, End};
extern const u16 record01Songs[] = {10, End};
extern const u16 record03Songs[] = {11, End};
extern const u16 record05Songs[] = {1, End};
extern const u16 record06Songs[] = {12, End};
extern const u16 record07Songs[] = {13, End};
extern const u16 record08Songs[] = {14, End};
extern const u16 record09Songs[] = {15, End};
extern const u16 record10Songs[] = {16, End};
extern const u16 record2Songs[] = {4, End};
extern const u16 record4Songs[] = {5, End};
extern const u16 subSongs[] = {25, End};
extern const u16 titleSongs[] = {29, End};

extern const u16 group2Streams[] = {26, 25, End};
