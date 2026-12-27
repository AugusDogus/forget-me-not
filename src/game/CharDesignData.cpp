#include "game/Field.h"
#include "game/LoadQueue.h"

struct CharacterInfo {
    const char* path;
    f32 parameters[4];
    u8 flag;
};

extern "C" {
extern const u8 lbl_8024A8BC[22];
extern const CharacterInfo lbl_8024A534[5];
extern const char* const lbl_8024A604[46];

// The original path pool is writable, though callers only read these strings.
#pragma push
#pragma section const_type ".data"
#pragma section sconst_type ".sdata"
extern const char boyModel0Path[] = "boy_0.arc";
extern const char boyModel1Path[] = "boy_1.arc";
extern const char boyModel2Path[] = "boy_2.arc";
extern const char moiModel0Path[] = "moi_0.arc";
extern const char kartModel0Path[] = "kart_0.arc";
extern const char kartModel1Path[] = "kart_1.arc";
extern const char takaModel0Path[] = "taka_0.arc";
extern const char takaModel1Path[] = "taka_1.arc";
extern const char takaModel2Path[] = "taka_2.arc";
extern const char romaModel0Path[] = "roma_0.arc";
extern const char rumiModel0Path[] = "rumi_0.arc";
extern const char rumiModel1Path[] = "rumi_1.arc";
extern const char sebaModel0Path[] = "seba_0.arc";
extern const char sebaModel1Path[] = "seba_1.arc";
extern const char suaModel0Path[] = "sua_0.arc";
extern const char suaModel1Path[] = "sua_1.arc";
extern const char suaModel2Path[] = "sua_2.arc";
extern const char kuriModel0Path[] = "kuri_0.arc";
extern const char kuriModel1Path[] = "kuri_1.arc";
extern const char kuriModel2Path[] = "kuri_2.arc";
extern const char hyuModel0Path[] = "hyu_0.arc";
extern const char hyuModel1Path[] = "hyu_1.arc";
extern const char hyuModel2Path[] = "hyu_2.arc";
extern const char hyuModel3Path[] = "hyu_3.arc";
extern const char guraModel0Path[] = "gura_0.arc";
extern const char guraModel1Path[] = "gura_1.arc";
extern const char guraModel2Path[] = "gura_2.arc";
extern const char sanModel0Path[] = "san_0.arc";
extern const char sanModel1Path[] = "san_1.arc";
extern const char keitModel0Path[] = "keit_0.arc";
extern const char keitModel1Path[] = "keit_1.arc";
extern const char gariModel0Path[] = "gari_0.arc";
extern const char ninaModel0Path[] = "nina_0.arc";
extern const char darilModel0Path[] = "daril_0.arc";
extern const char darilModel1Path[] = "daril_1.arc";
extern const char darilModel2Path[] = "daril_2.arc";
extern const char gusuModel0Path[] = "gusu_0.arc";
extern const char godiModel0Path[] = "godi_0.arc";
extern const char keseModel0Path[] = "kese_0.arc";
extern const char keseModel1Path[] = "kese_1.arc";
extern const char keseModel2Path[] = "kese_2.arc";
extern const char pasaModel0Path[] = "pasa_0.arc";
extern const char pasaModel1Path[] = "pasa_1.arc";
extern const char pasaModel2Path[] = "pasa_2.arc";
extern const char teiModel0Path[] = "tei_0.arc";
extern const char teiModel1Path[] = "tei_1.arc";
extern const char teiModel2Path[] = "tei_2.arc";
extern const char ruModel0Path[] = "ru_0.arc";
extern const char ruModel1Path[] = "ru_1.arc";
extern const char namiModel0Path[] = "nami_0.arc";
extern const char namiModel1Path[] = "nami_1.arc";
extern const char rockModel0Path[] = "rock_0.arc";
extern const char rockModel1Path[] = "rock_1.arc";
extern const char gafaModel0Path[] = "gafa_0.arc";
extern const char gafaModel1Path[] = "gafa_1.arc";
extern const char gafaModel2Path[] = "gafa_2.arc";
extern const char mumuModel0Path[] = "mumu_0.arc";
extern const char mumuModel1Path[] = "mumu_1.arc";
extern const char floraModel0Path[] = "flora_0.arc";
extern const char floraModel1Path[] = "flora_1.arc";
extern const char besuModel0Path[] = "besu_0.arc";
extern const char besuModel1Path[] = "besu_1.arc";
extern const char mashModel0Path[] = "mash_0.arc";
extern const char mashModel1Path[] = "mash_1.arc";
extern const char sepiModel0Path[] = "sepi_0.arc";
extern const char sepiModel1Path[] = "sepi_1.arc";
extern const char padoModel0Path[] = "pado_0.arc";
extern const char koro1Model0Path[] = "koro1_0.arc";
extern const char koro2Model0Path[] = "koro2_0.arc";
extern const char koro3Model0Path[] = "koro3_0.arc";
extern const char mkmkModel0Path[] = "mkmk_0.arc";
extern const char banModel0Path[] = "ban_0.arc";
extern const char banModel1Path[] = "ban_1.arc";
extern const char banModel2Path[] = "ban_2.arc";
extern const char darModel0Path[] = "dar_0.arc";
extern const char hiArchivePath[] = "hi.arc";

extern const char sepiChild0Path[] = "son_0_sepi.arc";
extern const char sepiChild1Path[] = "son_1_sepi.arc";
extern const char sepiChild2Path[] = "son_2_sepi.arc";
extern const char sepiChild3Path[] = "son_3_sepi.arc";
extern const char namiChild0Path[] = "son_0_nami.arc";
extern const char namiChild1Path[] = "son_1_nami.arc";
extern const char namiChild2Path[] = "son_2_nami.arc";
extern const char namiChild3Path[] = "son_3_nami.arc";
extern const char mumuChild0Path[] = "son_0_mumu.arc";
extern const char mumuChild1Path[] = "son_1_mumu.arc";
extern const char mumuChild2Path[] = "son_2_mumu.arc";
extern const char mumuChild3Path[] = "son_3_mumu.arc";

extern const char mumuAlternate0Path[] = "mumu_a0.arc";
extern const char mumuAlternate1Path[] = "mumu_a1.arc";
extern const char namiAlternate0Path[] = "nami_a0.arc";
extern const char namiAlternate1Path[] = "nami_a1.arc";
extern const char sepiAlternate0Path[] = "sepi_a0.arc";
extern const char sepiAlternate1Path[] = "sepi_a1.arc";
extern const char romaAlternate0Path[] = "roma_a0.arc";
extern const char rumiAlternate0Path[] = "rumi_a0.arc";
extern const char gusuAlternate0Path[] = "gusu_a0.arc";
extern const char gusuAlternate1Path[] = "gusu_a1.arc";
extern const char moiAlternate0Path[] = "moi_a0.arc";
extern const char gafaAlternate0Path[] = "gafa_a0.arc";
extern const char padoAlternate0Path[] = "pado_a0.arc";

extern const char sepiChildBed0Path[] = "son_a0_sepi.arc";
extern const char mumuChildBed0Path[] = "son_a0_mumu.arc";
extern const char namiChildBed0Path[] = "son_a0_nami.arc";
extern const char sepiChildBed1Path[] = "son_a1_sepi.arc";
extern const char mumuChildBed1Path[] = "son_a1_mumu.arc";
extern const char namiChildBed1Path[] = "son_a1_nami.arc";
extern const char sepiChildBed2Path[] = "son_a2_sepi.arc";
extern const char mumuChildBed2Path[] = "son_a2_mumu.arc";
extern const char namiChildBedModelA2Path[] = "son_a2_nami.arc";

extern const char cock1ArchivePath[] = "cock1.arc";
extern const char cock2ArchivePath[] = "cock2.arc";
extern const char chickenArchivePath[] = "chicken.arc";
extern const char duck0ArchivePath[] = "duck0.arc";
extern const char duck1ArchivePath[] = "duck1.arc";

extern const char lizardArchivePath[] = "lizard.arc";
extern const char mouseArchivePath[] = "mouse.arc";
extern const char tanuArchivePath[] = "tanu.arc";
extern const char owlArchivePath[] = "owl.arc";
extern const char kameArchivePath[] = "kame.arc";

extern const char cow0ArchivePath[] = "cow0.arc";
extern const char cow1ArchivePath[] = "cow1.arc";
extern const char cow2ArchivePath[] = "cow2.arc";
extern const char umaArchivePath[] = "uma.arc";
extern const char sheep1ArchivePath[] = "sheep1.arc";
extern const char sheep2ArchivePath[] = "sheep2.arc";
extern const char catArchivePath[] = "cat.arc";
extern const char goat1ArchivePath[] = "goat1.arc";
extern const char goat2ArchivePath[] = "goat2.arc";
extern const char dog0ModelPath[] = "dog0.arc";
extern const char dog1ModelPath[] = "dog1.arc";

extern const char cow0AfnArchivePath[] = "cow0_afn.arc";
extern const char cow0AmnArchivePath[] = "cow0_amn.arc";
extern const char cow0GfnArchivePath[] = "cow0_gfn.arc";
extern const char cow0GmnArchivePath[] = "cow0_gmn.arc";
extern const char cow0HfnArchivePath[] = "cow0_hfn.arc";
extern const char cow0HmnArchivePath[] = "cow0_hmn.arc";
extern const char cow0JfnArchivePath[] = "cow0_jfn.arc";
extern const char cow0JmnArchivePath[] = "cow0_jmn.arc";

extern const char cow1AnArchivePath[] = "cow1_an.arc";
extern const char cow1AdArchivePath[] = "cow1_ad.arc";
extern const char cow1GnArchivePath[] = "cow1_gn.arc";
extern const char cow1GdArchivePath[] = "cow1_gd.arc";
extern const char cow1HnArchivePath[] = "cow1_hn.arc";
extern const char cow1HdArchivePath[] = "cow1_hd.arc";
extern const char cow1JnArchivePath[] = "cow1_jn.arc";
extern const char cow1JdArchivePath[] = "cow1_jd.arc";

extern const char cow2AnArchivePath[] = "cow2_an.arc";
extern const char cow2AdArchivePath[] = "cow2_ad.arc";
extern const char cow2ArnArchivePath[] = "cow2_arn.arc";
extern const char cow2ArdArchivePath[] = "cow2_ard.arc";
extern const char cow2GnArchivePath[] = "cow2_gn.arc";
extern const char cow2GdArchivePath[] = "cow2_gd.arc";
extern const char cow2GrnArchivePath[] = "cow2_grn.arc";
extern const char cow2GrdArchivePath[] = "cow2_grd.arc";
extern const char cow2HnArchivePath[] = "cow2_hn.arc";
extern const char cow2HdArchivePath[] = "cow2_hd.arc";
extern const char cow2HrnArchivePath[] = "cow2_hrn.arc";
extern const char cow2HrdArchivePath[] = "cow2_hrd.arc";
extern const char cow2JnArchivePath[] = "cow2_jn.arc";
extern const char cow2JdArchivePath[] = "cow2_jd.arc";
extern const char cow2JrnArchivePath[] = "cow2_jrn.arc";
extern const char cow2JrdArchivePath[] = "cow2_jrd.arc";

extern const char sheep1NArchivePath[] = "sheep1_n.arc";
extern const char sheep1DArchivePath[] = "sheep1_d.arc";
extern const char sheep2NnArchivePath[] = "sheep2_nn.arc";
extern const char sheep2NdArchivePath[] = "sheep2_nd.arc";
extern const char sheep2SnArchivePath[] = "sheep2_sn.arc";
extern const char sheep2SdArchivePath[] = "sheep2_sd.arc";
extern const char goat1NArchivePath[] = "goat1_n.arc";
extern const char goat1DArchivePath[] = "goat1_d.arc";
extern const char goat2NArchivePath[] = "goat2_n.arc";
extern const char goat2DArchivePath[] = "goat2_d.arc";
extern const char umaN0ArchivePath[] = "uma_n0.arc";
extern const char umaD0ArchivePath[] = "uma_d0.arc";
extern const char umaN1ArchivePath[] = "uma_n1.arc";
extern const char umaD1ArchivePath[] = "uma_d1.arc";
extern const char dog0NArchivePath[] = "dog0_n.arc";
extern const char dog1NArchivePath[] = "dog1_n.arc";

extern const char cat1B0PalettePath[] = "cat_1_b0.tpl";
extern const char cat1F0EPalettePath[] = "cat_1_f0_e.tpl";
extern const char cat1F0MPalettePath[] = "cat_1_f0_m.tpl";
extern const char cat3B0PalettePath[] = "cat_3_b0.tpl";
extern const char cat3F0EPalettePath[] = "cat_3_f0_e.tpl";
extern const char cat3F0MPalettePath[] = "cat_3_f0_m.tpl";
extern const char cat2B0PalettePath[] = "cat_2_b0.tpl";
extern const char cat2F0EPalettePath[] = "cat_2_f0_e.tpl";
extern const char cat2F0MPalettePath[] = "cat_2_f0_m.tpl";

extern const char yamameArchivePath[] = "yamame.arc";
extern const char iwanaArchivePath[] = "iwana.arc";
extern const char itouArchivePath[] = "itou.arc";
extern const char wakasagiArchivePath[] = "wakasagi.arc";
extern const char arowanaArchivePath[] = "arowana.arc";
extern const char troutArchivePath[] = "trout.arc";
extern const char silverArchivePath[] = "silver.arc";
extern const char bassArchivePath[] = "bass.arc";
const char* fishArchivePaths[] = {
    yamameArchivePath, iwanaArchivePath, itouArchivePath, wakasagiArchivePath,
    arowanaArchivePath, troutArchivePath, silverArchivePath, bassArchivePath,
};

extern const char boyShadowModelPath[] = "boy_shadow.gpl";
extern const char cow1ShadowModelPath[] = "cow1_shadow.gpl";
extern const char cow2ShadowModelPath[] = "cow2_shadow.gpl";
extern const char goat1ShadowModelPath[] = "goat1_shadow.gpl";
const char* shadowModelPaths[] = {
    boyShadowModelPath, cow1ShadowModelPath, cow2ShadowModelPath, goat1ShadowModelPath,
};

extern const char childModelCacheKey[] = "@son-model";
extern const char charDesignSource[] = "CharDesignData.cpp";
#pragma pop

void GetLivestockModelDimensions(s32 variant, f32* scale, f32* height, f32* width, f32* distance) {
    f32 modelScale;
    f32 modelHeight;
    f32 modelDistance;
    switch (variant) {
    case 0:
    case 6:
    case 12:
    case 18:
        modelHeight = 1.41f;
        modelScale = 1.0f;
        modelDistance = 2.2f;
        break;
    case 1:
    case 7:
    case 13:
    case 19:
        modelHeight = 1.38f;
        modelScale = 1.0f;
        modelDistance = 2.2f;
        break;
    case 2:
    case 3:
    case 8:
    case 9:
    case 14:
    case 15:
    case 20:
    case 21:
        modelHeight = 1.0f;
        modelScale = 0.9f;
        modelDistance = 1.7f;
        break;
    case 4:
    case 5:
    case 10:
    case 11:
    case 16:
    case 17:
    case 22:
    case 23:
        modelHeight = 0.71f;
        modelScale = 1.0f;
        modelDistance = 1.0f;
        break;
    case 24:
        modelHeight = 0.96f;
        modelScale = 1.0f;
        modelDistance = 1.32f;
        break;
    case 25:
    case 26:
        modelHeight = 0.85f;
        modelScale = 1.1f;
        modelDistance = 0.62f;
        break;
    case 27:
        modelHeight = 1.57f;
        modelScale = 1.0f;
        modelDistance = 2.0f;
        break;
    default:
        modelHeight = 1.0f;
        modelScale = 1.0f;
        modelDistance = 1.0f;
        break;
    }
    if (scale) {
        *scale = modelScale;
    }
    if (height) {
        *height = modelHeight;
    }
    if (width) {
        *width = 1.0f;
    }
    if (distance) {
        *distance = modelDistance;
    }
}

void* SetLivestockModelDefaults(void* self, u32 variant) {
    switch (variant) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
    case 10:
    case 11:
    case 12:
    case 13:
    case 16:
    case 17:
    case 18:
    case 19:
    case 22:
    case 23:
        Field<s32>(self, 0x24) = 0;
        return self;
    case 2:
    case 3:
    case 8:
    case 9:
    case 14:
    case 15:
    case 20:
    case 21:
        Field<s32>(self, 0x24) = 0;
        return self;
    case 25:
    case 26:
        Field<s32>(self, 0x24) = 0;
        return self;
    default:
        Field<s32>(self, 0x24) = 0;
        return self;
    }
}

s32 GetAlternateModelCharacterId(s32 variant) {
    return lbl_8024A8BC[variant];
}

#pragma push
#pragma section const_type ".data"
static const u8 paletteIndices[] = {
    8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 35, 36, 37, 38, 40, 42, 44,
};
static const char* const fixedPaths[] = {
    gusuAlternate0Path, gusuAlternate1Path, moiAlternate0Path, gafaAlternate0Path,
    padoAlternate0Path, dog0ModelPath, dog1ModelPath, dog0NArchivePath,
    dog1NArchivePath,
};
static const char* const childPaths[] = {
    sepiChild0Path, sepiChild1Path, sepiChild2Path, sepiChild3Path,
    namiChild0Path, namiChild1Path, namiChild2Path, namiChild3Path,
    mumuChild0Path, mumuChild1Path, mumuChild2Path, mumuChild3Path,
};
static const char* const childBedPaths[] = {
    sepiChildBed0Path, sepiChildBed1Path, sepiChildBed2Path, namiChildBed0Path,
    namiChildBed1Path, namiChildBedModelA2Path, mumuChildBed0Path, mumuChildBed1Path,
    mumuChildBed2Path,
};

extern const char wildAnimalModelCacheKey[] = "@wildanimal-model";
extern const char childBedModelCacheKey[] = "@son-bed-model";
#pragma pop

#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))

static inline void ReserveChildren(FileManager* files, AramCache* aram) {
    u32 i;
    u32 maxSize = 0;
    for (i = 0; i < ARRAY_SIZE(childPaths); ++i) {
        u32 size = files->Size(childPaths[i]);
        if (size > maxSize) {
            maxSize = size;
        }
    }
    aram->Reserve(childModelCacheKey, maxSize);
}

static inline void ReserveChildBeds(FileManager* files, AramCache* aram) {
    u32 maxSize = 0;
    for (u32 i = 0; i < ARRAY_SIZE(childBedPaths); ++i) {
        u32 size = files->Size(childBedPaths[i]);
        if (size > maxSize) {
            maxSize = size;
        }
    }
    aram->Reserve(childBedModelCacheKey, maxSize);
}

void CacheCharacterResources() {
    FileManager* files = FileManager::Instance();
    AramCache* aram = AramCache::Instance();
    LoadQueue* queue = gLoadQueue;
    const char* path;
    u32 maxSize;

    for (u32 i = 0; i < ARRAY_SIZE(paletteIndices); ++i) {
        path = lbl_8024A604[paletteIndices[i]];
        aram->Reserve(path, files->Size(path));
        queue->Cache(path, path);
    }
    for (u32 i = 0; i < ARRAY_SIZE(fixedPaths); ++i) {
        path = fixedPaths[i];
        aram->Reserve(path, files->Size(path));
        queue->Cache(path, path);
    }

    maxSize = 0;
    for (u32 i = 0; i < ARRAY_SIZE(lbl_8024A534); ++i) {
        u32 size = files->Size(lbl_8024A534[i].path);
        if (size > maxSize) {
            maxSize = size;
        }
    }
    aram->Reserve(wildAnimalModelCacheKey, maxSize);
    ReserveChildren(files, aram);
    ReserveChildBeds(files, aram);
}
}
