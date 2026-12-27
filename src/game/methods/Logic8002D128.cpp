#include "dolphin/mtx.h"
#include "game/ActorModel.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/LoadQueue.h"
#include "game/Texture.h"
#include "game/TextureBlocks.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct CharacterInfo {
    const char* path;
    f32 parameters[4];
    u8 flag;
};

struct CharacterPath {
    const char* path;
    u8 flag;
};

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern const char boyModel0Path[];
extern const char boyModel1Path[];
extern const char boyModel2Path[];
extern const char moiModel0Path[];
extern const char kartModel0Path[];
extern const char kartModel1Path[];
extern const char takaModel0Path[];
extern const char takaModel1Path[];
extern const char takaModel2Path[];
extern const char romaModel0Path[];
extern const char rumiModel0Path[];
extern const char rumiModel1Path[];
extern const char sebaModel0Path[];
extern const char sebaModel1Path[];
extern const char suaModel0Path[];
extern const char suaModel1Path[];
extern const char suaModel2Path[];
extern const char kuriModel0Path[];
extern const char kuriModel1Path[];
extern const char kuriModel2Path[];
extern const char hyuModel0Path[];
extern const char hyuModel1Path[];
extern const char hyuModel2Path[];
extern const char hyuModel3Path[];
extern const char guraModel0Path[];
extern const char guraModel1Path[];
extern const char guraModel2Path[];
extern const char sanModel0Path[];
extern const char sanModel1Path[];
extern const char keitModel0Path[];
extern const char keitModel1Path[];
extern const char gariModel0Path[];
extern const char ninaModel0Path[];
extern const char darilModel0Path[];
extern const char darilModel1Path[];
extern const char darilModel2Path[];
extern const char gusuModel0Path[];
extern const char godiModel0Path[];
extern const char keseModel0Path[];
extern const char keseModel1Path[];
extern const char keseModel2Path[];
extern const char pasaModel0Path[];
extern const char pasaModel1Path[];
extern const char pasaModel2Path[];
extern const char teiModel0Path[];
extern const char teiModel1Path[];
extern const char teiModel2Path[];
extern const char ruModel0Path[];
extern const char ruModel1Path[];
extern const char namiModel0Path[];
extern const char namiModel1Path[];
extern const char rockModel0Path[];
extern const char rockModel1Path[];
extern const char gafaModel0Path[];
extern const char gafaModel1Path[];
extern const char gafaModel2Path[];
extern const char mumuModel0Path[];
extern const char mumuModel1Path[];
extern const char floraModel0Path[];
extern const char floraModel1Path[];
extern const char besuModel0Path[];
extern const char besuModel1Path[];
extern const char mashModel0Path[];
extern const char mashModel1Path[];
extern const char sepiModel0Path[];
extern const char sepiModel1Path[];
extern const char padoModel0Path[];
extern const char koro1Model0Path[];
extern const char koro2Model0Path[];
extern const char koro3Model0Path[];
extern const char mkmkModel0Path[];
extern const char banModel0Path[];
extern const char banModel1Path[];
extern const char banModel2Path[];
extern const char darModel0Path[];
extern const char sepiChild0Path[];
extern const char sepiChild1Path[];
extern const char sepiChild2Path[];
extern const char sepiChild3Path[];
extern const char namiChild0Path[];
extern const char namiChild1Path[];
extern const char namiChild2Path[];
extern const char namiChild3Path[];
extern const char mumuChild0Path[];
extern const char mumuChild1Path[];
extern const char mumuChild2Path[];
extern const char mumuChild3Path[];
extern const char mumuAlternate0Path[];
extern const char mumuAlternate1Path[];
extern const char namiAlternate0Path[];
extern const char namiAlternate1Path[];
extern const char sepiAlternate0Path[];
extern const char sepiAlternate1Path[];
extern const char romaAlternate0Path[];
extern const char rumiAlternate0Path[];
extern const char gusuAlternate0Path[];
extern const char gusuAlternate1Path[];
extern const char moiAlternate0Path[];
extern const char gafaAlternate0Path[];
extern const char padoAlternate0Path[];
extern const char sepiChildBed0Path[];
extern const char mumuChildBed0Path[];
extern const char namiChildBed0Path[];
extern const char sepiChildBed1Path[];
extern const char mumuChildBed1Path[];
extern const char namiChildBed1Path[];
extern const char sepiChildBed2Path[];
extern const char mumuChildBed2Path[];
extern const char namiChildBedModelA2Path[];
extern const char cock1ArchivePath[];
extern const char cock2ArchivePath[];
extern const char chickenArchivePath[];
extern const char duck0ArchivePath[];
extern const char duck1ArchivePath[];
extern const char lizardArchivePath[];
extern const char mouseArchivePath[];
extern const char tanuArchivePath[];
extern const char kameArchivePath[];
extern const char cow0ArchivePath[];
extern const char cow1ArchivePath[];
extern const char cow2ArchivePath[];
extern const char sheep1ArchivePath[];
extern const char sheep2ArchivePath[];
extern const char goat1ArchivePath[];
extern const char goat2ArchivePath[];
extern const char dog0ModelPath[];
extern const char dog1ModelPath[];
extern const char cow0AfnArchivePath[];
extern const char cow0AmnArchivePath[];
extern const char cow0GfnArchivePath[];
extern const char cow0GmnArchivePath[];
extern const char cow0HfnArchivePath[];
extern const char cow0HmnArchivePath[];
extern const char cow0JfnArchivePath[];
extern const char cow0JmnArchivePath[];
extern const char cow1AnArchivePath[];
extern const char cow1AdArchivePath[];
extern const char cow1GnArchivePath[];
extern const char cow1GdArchivePath[];
extern const char cow1HnArchivePath[];
extern const char cow1HdArchivePath[];
extern const char cow1JnArchivePath[];
extern const char cow1JdArchivePath[];
extern const char cow2AnArchivePath[];
extern const char cow2AdArchivePath[];
extern const char cow2ArnArchivePath[];
extern const char cow2ArdArchivePath[];
extern const char cow2GnArchivePath[];
extern const char cow2GdArchivePath[];
extern const char cow2GrnArchivePath[];
extern const char cow2GrdArchivePath[];
extern const char cow2HnArchivePath[];
extern const char cow2HdArchivePath[];
extern const char cow2HrnArchivePath[];
extern const char cow2HrdArchivePath[];
extern const char cow2JnArchivePath[];
extern const char cow2JdArchivePath[];
extern const char cow2JrnArchivePath[];
extern const char cow2JrdArchivePath[];
extern const char sheep1NArchivePath[];
extern const char sheep1DArchivePath[];
extern const char sheep2NnArchivePath[];
extern const char sheep2NdArchivePath[];
extern const char sheep2SnArchivePath[];
extern const char sheep2SdArchivePath[];
extern const char goat1NArchivePath[];
extern const char goat1DArchivePath[];
extern const char goat2NArchivePath[];
extern const char goat2DArchivePath[];
extern const char umaN0ArchivePath[];
extern const char umaD0ArchivePath[];
extern const char umaN1ArchivePath[];
extern const char umaD1ArchivePath[];
extern const char cat1B0PalettePath[];
extern const char cat1F0EPalettePath[];
extern const char cat1F0MPalettePath[];
extern const char cat3B0PalettePath[];
extern const char cat3F0EPalettePath[];
extern const char cat3F0MPalettePath[];
extern const char cat2B0PalettePath[];
extern const char cat2F0EPalettePath[];
extern const char cat2F0MPalettePath[];
extern const char hiArchivePath[];
extern const char owlArchivePath[];
extern const char umaArchivePath[];
extern const char catArchivePath[];
}

extern const Vec characterOrigin = {0.0f, 0.0f, 0.0f};

extern const CharacterInfo characterInfo[] = {
    {boyModel0Path, {1.0f, 1.5f, 1.07f, 0.0f}, 44},
    {boyModel1Path, {1.0f, 1.5f, 1.07f, 0.0f}, 44},
    {boyModel2Path, {1.0f, 1.5f, 1.07f, 0.0f}, 44},
    {moiModel0Path, {1.1f, 1.2f, 0.82f, 0.0f}, 7},
    {kartModel0Path, {0.95f, 1.56f, 1.2f, 0.0f}, 44},
    {kartModel1Path, {0.95f, 1.56f, 1.2f, 0.0f}, 44},
    {takaModel0Path, {0.95f, 1.6f, 1.24f, 0.0f}, 56},
    {takaModel1Path, {0.95f, 1.6f, 1.24f, 0.0f}, 56},
    {takaModel2Path, {0.95f, 1.6f, 1.24f, 0.0f}, 56},
    {romaModel0Path, {0.9f, 1.39f, 0.88f, 0.0f}, 6},
    {rumiModel0Path, {0.9f, 1.2f, 0.93f, 0.0f}, 42},
    {rumiModel1Path, {0.95f, 1.33f, 1.0f, 0.0f}, 7},
    {sebaModel0Path, {0.95f, 1.73f, 1.36f, 0.0f}, 43},
    {sebaModel1Path, {0.95f, 1.73f, 1.36f, 0.0f}, 43},
    {suaModel0Path, {0.95f, 1.58f, 1.2f, 0.0f}, 45},
    {suaModel1Path, {0.95f, 1.58f, 1.2f, 0.0f}, 45},
    {suaModel2Path, {0.95f, 1.58f, 1.2f, 0.0f}, 45},
    {kuriModel0Path, {0.95f, 1.36f, 1.04f, 0.0f}, 7},
    {kuriModel1Path, {0.95f, 1.36f, 1.04f, 0.0f}, 7},
    {kuriModel2Path, {0.95f, 1.36f, 1.04f, 0.0f}, 7},
    {hyuModel0Path, {0.6f, 1.02f, 0.72f, 0.0f}, 44},
    {hyuModel1Path, {0.8f, 1.2f, 0.86f, 0.0f}, 44},
    {hyuModel2Path, {0.95f, 1.34f, 1.02f, 0.0f}, 44},
    {hyuModel3Path, {1.0f, 1.4f, 1.07f, 0.0f}, 44},
    {guraModel0Path, {1.0f, 1.43f, 1.1f, 0.0f}, 44},
    {guraModel1Path, {1.0f, 1.43f, 1.1f, 0.0f}, 44},
    {guraModel2Path, {1.0f, 1.43f, 1.1f, 0.0f}, 44},
    {sanModel0Path, {1.05f, 1.3f, 1.03f, 0.0f}, 7},
    {sanModel1Path, {1.05f, 1.3f, 1.03f, 0.0f}, 7},
    {keitModel0Path, {0.6f, 0.96f, 0.67f, 0.0f}, 44},
    {keitModel1Path, {0.9f, 1.25f, 0.96f, 0.0f}, 7},
    {gariModel0Path, {1.2f, 1.35f, 0.97f, 0.0f}, 20},
    {ninaModel0Path, {0.85f, 1.17f, 0.83f, 0.0f}, 6},
    {darilModel0Path, {0.95f, 1.5f, 1.1f, 0.0f}, 16},
    {darilModel1Path, {0.95f, 1.5f, 1.1f, 0.0f}, 16},
    {darilModel2Path, {0.95f, 1.5f, 1.1f, 0.0f}, 16},
    {gusuModel0Path, {1.1f, 1.73f, 1.1f, 0.0f}, 16},
    {godiModel0Path, {1.0f, 1.9f, 1.48f, 0.0f}, 26},
    {keseModel0Path, {0.9f, 1.4f, 1.1f, 0.0f}, 23},
    {keseModel1Path, {0.9f, 1.4f, 1.1f, 0.0f}, 23},
    {keseModel2Path, {0.9f, 1.4f, 1.1f, 0.0f}, 23},
    {pasaModel0Path, {0.9f, 1.4f, 1.1f, 0.0f}, 23},
    {pasaModel1Path, {0.9f, 1.4f, 1.1f, 0.0f}, 23},
    {pasaModel2Path, {0.9f, 1.4f, 1.1f, 0.0f}, 23},
    {teiModel0Path, {1.0f, 1.5f, 1.24f, 0.0f}, 44},
    {teiModel1Path, {1.0f, 1.5f, 1.24f, 0.0f}, 44},
    {teiModel2Path, {1.0f, 1.5f, 1.24f, 0.0f}, 44},
    {ruModel0Path, {0.9f, 1.3f, 0.94f, 0.0f}, 18},
    {ruModel1Path, {0.9f, 1.3f, 0.94f, 0.0f}, 18},
    {namiModel0Path, {1.0f, 1.38f, 0.97f, 0.0f}, 42},
    {namiModel1Path, {1.0f, 1.38f, 0.97f, 0.0f}, 42},
    {rockModel0Path, {1.0f, 1.39f, 1.0f, 0.0f}, 44},
    {rockModel1Path, {1.0f, 1.39f, 1.0f, 0.0f}, 44},
    {gafaModel0Path, {0.95f, 1.74f, 1.39f, 0.0f}, 44},
    {gafaModel1Path, {0.95f, 1.74f, 1.39f, 0.0f}, 44},
    {gafaModel2Path, {0.95f, 1.74f, 1.39f, 0.0f}, 44},
    {mumuModel0Path, {1.0f, 1.36f, 1.03f, 0.0f}, 7},
    {mumuModel1Path, {1.0f, 1.36f, 1.03f, 0.0f}, 7},
    {floraModel0Path, {1.0f, 1.4f, 1.06f, 0.0f}, 42},
    {floraModel1Path, {1.0f, 1.4f, 1.06f, 0.0f}, 42},
    {besuModel0Path, {1.15f, 1.54f, 1.3f, 0.0f}, 44},
    {besuModel1Path, {1.15f, 1.54f, 1.3f, 0.0f}, 44},
    {mashModel0Path, {1.15f, 1.53f, 1.17f, 0.0f}, 44},
    {mashModel1Path, {1.15f, 1.53f, 1.17f, 0.0f}, 44},
    {sepiModel0Path, {1.0f, 1.37f, 1.05f, 0.0f}, 7},
    {sepiModel1Path, {1.0f, 1.37f, 1.05f, 0.0f}, 7},
    {padoModel0Path, {0.9f, 1.5f, 1.16f, 0.0f}, 56},
    {koro1Model0Path, {1.1f, 0.5f, 0.3f, 0.0f}, 4},
    {koro2Model0Path, {1.1f, 0.3f, 0.18f, 0.0f}, 4},
    {koro3Model0Path, {1.1f, 0.5f, 0.3f, 0.0f}, 4},
    {mkmkModel0Path, {1.0f, 1.6f, 0.91f, 0.0f}, 25},
    {banModel0Path, {0.95f, 1.5f, 1.26f, 0.0f}, 23},
    {banModel1Path, {0.95f, 1.5f, 1.26f, 0.0f}, 23},
    {banModel2Path, {0.95f, 1.5f, 1.26f, 0.0f}, 23},
    {darModel0Path, {1.0f, 0.79f, 0.62f, 0.0f}, 28},
    {hiArchivePath, {1.0f, 2.0f, 1.0f, 0.0f}, 1},
};

extern const CharacterInfo childDefault[] = {
    {sepiChild0Path, {1.0f, 0.73f, 0.45f, 0.0f}, 31},
    {sepiChild1Path, {0.6f, 0.97f, 0.66f, 0.0f}, 44},
    {sepiChild2Path, {0.9f, 1.34f, 0.98f, 0.0f}, 44},
    {sepiChild3Path, {1.0f, 1.34f, 0.98f, 0.0f}, 44},
};

extern const CharacterInfo childSpouse4[] = {
    {namiChild0Path, {1.0f, 0.73f, 0.45f, 0.0f}, 31},
    {namiChild1Path, {0.6f, 0.97f, 0.66f, 0.0f}, 44},
    {namiChild2Path, {0.9f, 1.34f, 0.98f, 0.0f}, 44},
    {namiChild3Path, {1.0f, 1.34f, 0.98f, 0.0f}, 44},
};

extern const CharacterInfo childSpouse3[] = {
    {mumuChild0Path, {1.0f, 0.73f, 0.45f, 0.0f}, 31},
    {mumuChild1Path, {0.6f, 0.97f, 0.66f, 0.0f}, 44},
    {mumuChild2Path, {0.9f, 1.34f, 0.98f, 0.0f}, 44},
    {mumuChild3Path, {1.0f, 1.34f, 0.98f, 0.0f}, 44},
};

extern const CharacterInfo characterOverrides[] = {
    {mumuAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 7},   {mumuAlternate1Path, {1.0f, 1.0f, 1.0f, 0.0f}, 7},
    {namiAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 37},  {namiAlternate1Path, {1.0f, 1.0f, 1.0f, 0.0f}, 37},
    {sepiAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 7},   {sepiAlternate1Path, {1.0f, 1.0f, 1.0f, 0.0f}, 7},
    {romaAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 6},   {rumiAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 8},
    {gusuAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 16},  {gusuAlternate1Path, {1.0f, 1.0f, 1.0f, 0.0f}, 16},
    {moiAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 6},   {gafaAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 44},
    {padoAlternate0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 56},  {sepiChildBed0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 31},
    {mumuChildBed0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 31},  {namiChildBed0Path, {1.0f, 1.0f, 1.0f, 0.0f}, 31},
    {sepiChildBed1Path, {1.0f, 1.0f, 1.0f, 0.0f}, 44},  {mumuChildBed1Path, {1.0f, 1.0f, 1.0f, 0.0f}, 44},
    {namiChildBed1Path, {1.0f, 1.0f, 1.0f, 0.0f}, 44},  {sepiChildBed2Path, {1.0f, 1.0f, 1.0f, 0.0f}, 44},
    {mumuChildBed2Path, {1.0f, 1.0f, 1.0f, 0.0f}, 44},  {namiChildBedModelA2Path, {1.0f, 1.0f, 1.0f, 0.0f}, 44},
    {cock1ArchivePath, {1.0f, 0.62f, 0.35f, 0.7f}, 2}, {cock2ArchivePath, {1.0f, 0.53f, 0.36f, 0.7f}, 2},
    {chickenArchivePath, {1.0f, 0.54f, 0.38f, 0.6f}, 2}, {duck0ArchivePath, {1.0f, 0.64f, 0.37f, 0.6f}, 6},
    {duck1ArchivePath, {1.0f, 0.62f, 0.3f, 0.6f}, 6},
};

extern const CharacterInfo animalInfo[] = {
    {lizardArchivePath, {1.0f, 0.52f, 0.32f, 0.0f}, 19}, {mouseArchivePath, {1.0f, 0.28f, 0.13f, 0.0f}, 3},
    {tanuArchivePath, {1.0f, 0.3f, 0.18f, 0.0f}, 6},   {owlArchivePath, {1.0f, 0.57f, 0.36f, 0.0f}, 9},
    {kameArchivePath, {1.0f, 0.71f, 0.3f, 0.0f}, 6},
};

extern const CharacterPath animalPaths[] = {
    {cow0ArchivePath, 4}, {cow1ArchivePath, 4}, {cow2ArchivePath, 4}, {umaArchivePath, 5},
    {sheep1ArchivePath, 4}, {sheep2ArchivePath, 4}, {catArchivePath, 3},
};

extern const CharacterPath goatPaths[] = {
    {goat1ArchivePath, 4},
    {goat2ArchivePath, 4},
};

extern const CharacterPath dogPaths[] = {
    {dog0ModelPath, 4}, {dog1ModelPath, 4},
};

extern const char* const characterPaths[] = {
    cow0AfnArchivePath, cow0AmnArchivePath, cow0GfnArchivePath, cow0GmnArchivePath, cow0HfnArchivePath, cow0HmnArchivePath,
    cow0JfnArchivePath, cow0JmnArchivePath, cow1AnArchivePath, cow1AdArchivePath, cow1GnArchivePath, cow1GdArchivePath,
    cow1HnArchivePath, cow1HdArchivePath, cow1JnArchivePath, cow1JdArchivePath, cow2AnArchivePath, cow2AdArchivePath,
    cow2ArnArchivePath, cow2ArdArchivePath, cow2GnArchivePath, cow2GdArchivePath, cow2GrnArchivePath, cow2GrdArchivePath,
    cow2HnArchivePath, cow2HdArchivePath, cow2HrnArchivePath, cow2HrdArchivePath, cow2JnArchivePath, cow2JdArchivePath,
    cow2JrnArchivePath, cow2JrdArchivePath, sheep1NArchivePath, sheep1DArchivePath, sheep2NnArchivePath, sheep2NdArchivePath,
    sheep2SnArchivePath, sheep2SdArchivePath, goat1NArchivePath, goat1DArchivePath, goat2NArchivePath, goat2DArchivePath,
    umaN0ArchivePath, umaD0ArchivePath, umaN1ArchivePath, umaD1ArchivePath,
};

extern const char* const catTextures[3][3] = {
    {cat1B0PalettePath, cat1F0EPalettePath, cat1F0MPalettePath},
    {cat3B0PalettePath, cat3F0EPalettePath, cat3F0MPalettePath},
    {cat2B0PalettePath, cat2F0EPalettePath, cat2F0MPalettePath},
};

extern const u8 characterChapter[][6] = {
    {0, 0, 0, 1, 1, 2},       {78, 78, 79, 80, 81, 81}, {64, 64, 64, 64, 64, 65},
    {56, 56, 56, 57, 57, 57}, {49, 49, 49, 50, 50, 50}, {3, 3, 3, 3, 3, 3},
    {4, 4, 4, 4, 4, 5},       {6, 6, 6, 7, 7, 8},       {9, 9, 9, 9, 9, 9},
    {10, 10, 11, 11, 11, 11}, {12, 12, 12, 13, 13, 13}, {14, 14, 14, 14, 15, 16},
    {17, 17, 17, 18, 18, 19}, {20, 21, 22, 23, 23, 23}, {24, 24, 24, 25, 25, 26},
    {27, 27, 27, 28, 28, 28}, {29, 29, 29, 30, 30, 30}, {31, 31, 31, 31, 31, 31},
    {32, 32, 32, 32, 32, 32}, {33, 33, 33, 33, 34, 35}, {36, 36, 36, 36, 36, 36},
    {37, 37, 37, 37, 37, 37}, {38, 38, 38, 39, 39, 40}, {41, 41, 41, 42, 42, 43},
    {44, 44, 44, 45, 45, 46}, {47, 47, 47, 48, 48, 48}, {51, 51, 51, 52, 52, 52},
    {53, 53, 53, 54, 54, 55}, {58, 58, 58, 58, 58, 59}, {60, 60, 60, 60, 60, 61},
    {62, 62, 62, 63, 63, 63}, {66, 66, 66, 66, 66, 66}, {67, 67, 67, 67, 67, 67},
    {68, 68, 68, 68, 68, 68}, {69, 69, 69, 69, 69, 69}, {70, 70, 70, 70, 70, 70},
    {71, 71, 71, 72, 72, 73}, {74, 74, 74, 74, 74, 74}, {75, 75, 75, 75, 75, 75},
};

extern const f32 animalPair[][4] = {
    {1.0f, 0.58f, 0.36f, 0.8f},
    {1.0f, 0.51f, 0.34f, 0.7f},
};

extern const f32 animalTrio[][4] = {
    {1.0f, 0.44f, 0.3f, 0.7f},
    {1.0f, 0.44f, 0.3f, 0.7f},
    {1.0f, 0.44f, 0.3f, 0.7f},
};

extern const f32 animalGroup[][4] = {
    {1.0f, 0.5f, 0.3f, 0.8f}, {1.0f, 0.5f, 0.3f, 0.8f}, {1.0f, 0.5f, 0.3f, 0.8f},
    {1.0f, 0.5f, 0.3f, 0.8f}, {1.0f, 0.5f, 0.3f, 0.8f},
};

extern const f32 poultryModelParameters[][4] = {
    {1.0f, 0.62f, 0.35f, 0.7f}, {1.0f, 0.53f, 0.36f, 0.7f}, {0.6f, 0.54f, 0.38f, 0.6f},
    {1.0f, 0.62f, 0.3f, 0.6f},  {0.6f, 0.64f, 0.37f, 0.6f},
};

// Character IDs for the 22 alternate models, including nine child variants.
extern "C" const u8 lbl_8024A8BC[22] = {
    3, 3, 4, 4, 2, 2, 8, 9, 20, 20, 5, 27, 31, 1, 1, 1, 1, 1, 1, 1, 1, 1,
};

// Animal IDs also perform this read before selecting their own parameters.
// The unused bytes for them lie in the adjacent animal parameter tables.
static inline s32 ChapterModelIndex(s32 character) {
#ifdef AWL_HOST
    return characterChapter[character][GameClock::Instance()->Chapter()];
#else
    uaddr address = reinterpret_cast<uaddr>(characterChapter);
    return *reinterpret_cast<const u8*>(address + character * 6 + GameClock::Instance()->Chapter());
#endif
}

static inline const CharacterInfo* ChildInfo(s32 index) {
#ifdef AWL_HOST
    switch (gSaveGame->spouse) {
#else
    switch (Field<s32>(gSaveGame, 0x27E54)) {
#endif
    default:
    case -1:
    case 2:
        return &childDefault[index - 0x4E];
    case 3:
        return &childSpouse3[index - 0x4E];
    case 4:
        return &childSpouse4[index - 0x4E];
    }
}

static inline void ReadCharacterScale(s32 character, s32 column, f32* out) {
#ifdef AWL_HOST
    // Pet and wildlife IDs have their own scale tables and no chapter entry.
    s32 index = character >= 0x27 && character <= 0x30 ? -1 : ChapterModelIndex(character);
#else
    s32 index = ChapterModelIndex(character);
#endif
    const f32* values;
    switch (character) {
    case 1:
        values = ChildInfo(index)->parameters;
        break;
    case 0x27:
    case 0x28:
        values = animalPair[character - 0x27];
        break;
    case 0x29:
    case 0x2A:
    case 0x2B:
        values = animalTrio[character - 0x29];
        break;
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
        values = animalGroup[character - 0x2C];
        break;
    default:
        values = characterInfo[index].parameters;
        break;
    }
    if (out) {
        *out = values[column];
    }
}

static inline void ReadScale(s32 index, s32 column, f32* out) {
    if (out) {
        *out = poultryModelParameters[index][column];
    }
}

extern "C" {
f32 GetCharacterModelScale(s32 character) {
    f32 scale;
    ReadCharacterScale(character, 0, &scale);
    return scale;
}

f32 GetPoultryModelScale(s32 index) {
    f32 scale;
    ReadScale(index, 0, &scale);
    return scale;
}

f32 GetCharacterModelHeight(s32 character) {
    f32 scale;
    ReadCharacterScale(character, 1, &scale);
    return scale;
}

f32 GetCharacterEyeHeight(s32 character) {
    f32 scale;
    ReadCharacterScale(character, 2, &scale);
    return scale;
}

f32 GetCharacterPreviewScale(s32 character) {
    f32 scale;
    ReadCharacterScale(character, 3, &scale);
    return scale;
}

u8 GetCharacterLookAtJoint(s32 character, s32 variant) {
    const CharacterInfo* info;
    if (variant != -1) {
        info = &characterOverrides[variant];
    } else {
#ifdef AWL_HOST
        if (character >= 0x27 && character <= 0x2B) return 0;
#endif
        s32 index = ChapterModelIndex(character);
        switch (character) {
        case 1:
            info = ChildInfo(index);
            break;
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2A:
        case 0x2B:
            info = NULL;
            break;
        default:
            info = &characterInfo[index];
            break;
        }
    }
    if (info != NULL) {
        return info->flag;
    }
    return 0;
}

f32 GetCharacterLookAtAngle(s32 character) {
    switch (character) {
    case 0x15:
    case 0x23:
        return 45.0f;
    default:
        return 90.0f;
    }
}
}

struct CharacterModelData {
    ResourceArchive archive;
    Skeleton* skeleton;
    GplResource* geometry;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* body;
    void* unknown;
    void* animation;
};

extern "C" {
extern CharacterModelData characterModelData[76];
extern const char childModelCacheKey[];
void* RelocateFrameArchive(void*);
}

static inline void CacheCharacter(const char* name, const char* source) {
    FileManager* files = FileManager::Instance();
    LoadQueue* queue = LoadQueue::Instance();
    if (source == NULL) {
        source = name;
    }
    if (files->Locate(name) == FileManager::Aram) {
        queue->Reset();
        queue->Cache(name, source);
        queue->Wait();
    }
}

static inline void LoadCharacter(s32 character) {
    const CharacterInfo* info;
    s32 index = ChapterModelIndex(character);
    if (index == 0x4E || index == 0x4F || index == 0x50 || index == 0x51) {
        info = ChildInfo(index);
        CacheCharacter(childModelCacheKey, info->path);
    } else {
        if (index >= 0x4C) {
            return;
        }
        info = &characterInfo[index];
        CacheCharacter(info->path, NULL);
    }
    ResourceArchive* archive = &characterModelData[character].archive;
    archive->Load(info->path);
    characterModelData[character].skeleton = UnpackSkeleton(archive->At(1));
    OpenGpl(&characterModelData[character].geometry, static_cast<GeoPalette*>(archive->At(2)),
            static_cast<Skin*>(archive->At(3)));
    characterModelData[character].eyes = static_cast<TexturePalette*>(archive->At(4))->Unpack();
    characterModelData[character].mouth = static_cast<TexturePalette*>(archive->At(5))->Unpack();
    characterModelData[character].body = static_cast<TexturePalette*>(archive->At(6))->Unpack();
    if (archive->Size(7) != 0) {
        characterModelData[character].animation = RelocateFrameArchive(archive->At(7));
    } else {
        characterModelData[character].animation = NULL;
    }
}

extern "C" void LoadChapterCharacterModel(s32 character) {
    LoadCharacter(character);
}
