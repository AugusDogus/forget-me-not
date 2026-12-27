#include "dolphin/types.h"

// Names referenced by the sound archive bank directory.
char bankBokujyo01[] = "BOKUJYO01";
char bankBokujyo02[] = "BOKUJYO02";
char bankGameAll[] = "GAME_ALL";
char bankJouchuu[] = "JYOUCHUU";
char bankKankyou01[] = "KANKYOU_01";
char bankKankyou02[] = "KANKYOU_02";
char bankKankyou03[] = "KANKYOU_03";
char bankKankyou04[] = "KANKYOU_04";
char bankKankyou05[] = "KANKYOU_05";
char bankRecord01[] = "RECORD01";
char bankRecord03[] = "RECORD03";
char bankRecord05[] = "RECORD05";
char bankRecord06[] = "RECORD06";
char bankRecord07[] = "RECORD07";
char bankRecord08[] = "RECORD08";
char bankRecord09[] = "RECORD09";
char bankRecord10[] = "RECORD10";
char bankTurutan[] = "TURUTAN_SP";

// Prefixes share their index with the stream header archive.
extern "C" {
const char* streamPrefixes[] = {
    "Hana01_", "Hana02_", "Hana03_", "LIVE_01_", "LIVE_02_", "Tv", NULL,
};

// Each disc stream has a matching pair of DVD ranges in the sound manager.
const char* discStreamFiles[] = {
    "ART.adp",      "BAR01.adp",    "BAR02.adp",    "HAKA.adp",
    "HANABI.adp",   "KORO.adp",     "Minka1.adp",   "Minka2.adp",
    "Minka2_2.adp", "Minka2_3.adp", "Minka3.adp",   "NOUJYO.adp",
    "PIANO_1.adp",  "PIANO_2.adp",  "PIANO_3.adp",  "PIANO_4.adp",
    "SCI.adp",      "SIJIN_0.adp",  "SIJIN_01.adp", "SIJIN_02.adp",
    "SIJIN_03.adp", "TENT.adp",     "YADOYA.adp",   "YASIKI.adp",
    NULL,
};

const char* GetSoundStreamPrefix(s32 index) {
#ifdef AWL_HOST
    if (index < 0 || index >= sizeof(streamPrefixes) / sizeof(*streamPrefixes) - 1) return NULL;
#endif
    return streamPrefixes[index];
}
}
