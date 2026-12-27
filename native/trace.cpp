#include "trace.h"

#include "game/EventInterpreter.h"
#include "game/FishingManager.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Weather.h"
#include "sdk/gx.h"
#include "sdk/modules.h"
#include "sdk/os.h"
#include "wlp0/BoardSearch.h"
#include "wlp0/states/SceneBoard.h"
#include "wlp0/states/SceneDrink.h"
#include "wlp0/states/SceneTomb.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>

extern "C" AnimalRecord* GetCowRecordByIndex(AnimalData*, u32);
extern "C" AnimalRecord* GetBirdRecordByIndex(AnimalData*, s32, u32);
extern "C" s32 GetHorseId(AnimalData*);
extern "C" s32 ResolveSavedNameIndex(s32);

static unsigned nameCode(int id) {
    if (id < 0) return 0;
    const int slot = ResolveSavedNameIndex(id);
    if (slot < 0 || slot >= SavedNames::Count) return 0;
    const auto& name = gSaveGame->names.names[slot];
    return name[0] ? (name[0] << 8) | name[1] : 0;
}

void awl::trace(const vi::Frame& frame, u32 frameEvents) {
    const auto& scene = *gSceneController;
    const auto gx = awl::gx::stats();
    const auto& pad = frame.pad;
    std::printf("frame=%u vi=%u scene=%d mode=%d next=%d events=%u elapsed_ms=%u buttons=%u "
                "pressed=%u released=%u repeat=%u interval=%u flips=%u draws=%" PRIu64
                " vertices=%" PRIu64 " copies=%" PRIu64 " rng=%u",
                GetFrameCount(), frame.retraces, scene.currentScene, scene.currentMode, scene.nextScene,
                frameEvents, GetFrameTime(), pad.held, pad.pressed, pad.released, pad.repeat, scene.interval,
                frame.flips, gx.draws, gx.vertices, gx.copies, AwlRandomState());
    if (scene.currentScene == 7 && scene.current) {
        const auto& tomb = *static_cast<const SceneTomb*>(scene.current);
        std::printf(" tomb_state=%d tomb_score=%u", tomb.state, tomb.score);
    } else if (scene.currentScene == 8 && scene.current) {
        const auto& board = *static_cast<const SceneBoard*>(scene.current);
        std::printf(" board_state=%d board_turns=%d", board.state, board.game ? board.game->turns : -1);
    } else if (scene.currentScene == 9 && scene.current) {
        const auto& drink = *static_cast<const SceneDrink*>(scene.current);
        std::printf(" drink_state=%d drink_step=%d drink_player=%u drink_opponent=%u drink_won=%d",
                    drink.state, drink.step, drink.scores[0].total, drink.scores[1].total,
                    gRuntimeState && gRuntimeState->field544);
    }
    // Chapter initialization has not yet finished setting up the scene.
    if (gEventManager && gSaveGame && gClock && scene.currentScene != 0) {
        const auto& event = *gEventManager;
        const auto& script = event.script;
        const auto& position = gSaveGame->positions[0];
        const auto* cow = GetCowRecordByIndex(&gSaveGame->animals, 0);
        const auto* chicken = GetBirdRecordByIndex(&gSaveGame->animals, 0, 0);
        const auto* rooster = GetBirdRecordByIndex(&gSaveGame->animals, 0, 1);
        const auto* chick = GetBirdRecordByIndex(&gSaveGame->animals, 0, 2);
        const auto& order = gSaveGame->orderSelection;
        const auto& affection = gSaveGame->partnerAffection;
        const CropSave* crop = nullptr;
        unsigned tilled = 0, wet = 0, planted = 0, wateredCrops = 0;
        u16 water = 0;
        for (const auto& plot : gSaveGame->crops) {
            tilled += plot.field07 == 2;
            planted += plot.seed != 0;
            wet += plot.water != 0;
            wateredCrops += plot.seed != 0 && plot.water != 0;
            if (!crop && plot.seed) crop = &plot;
            water = std::max(water, plot.water);
        }
        std::printf(" event=%d trigger=%d first=%d second=%d state=%d pc=%u status=%d"
                    " message=%d reply=%d ticks=%u room=%d x=%.9g y=%.9g z=%.9g item=%d"
                    " tilled=%u hoe_uses=%d can=%d can_uses=%d wet=%u water=%d planted=%u"
                    " wet_crops=%u seeds=%d shelf_seeds=%d milk=%d herbs=%d cooking_xp=%d"
                    " bin_milk=%d payment=%d money=%d order_item=%d order_qty=%d"
                    " shelf_medicine=%d order_animal=%d reserved_stall=%d"
                    " cow_affection=%d stall_feed=%d",
                    event.eventId, event.type, event.first, event.second, event.state,
                    script.pc, script.status, script.message, script.reply, gClock->ticks,
                    gSaveGame->rooms[0], position.x, position.y, position.z, gSaveGame->player.item,
                    tilled, gSaveGame->player.hoeUses[0].value, gSaveGame->counts[0],
                    gSaveGame->player.wateringCanUses[0].value, wet, water, planted,
                    wateredCrops, gSaveGame->rucksack.Quantity(FirstSeed), gSaveGame->shelf.Quantity(FirstSeed),
                    gSaveGame->rucksack.Quantity(8), gSaveGame->rucksack.Quantity(1075),
                    gSaveGame->player.cookingSkill.points,
                    gSaveGame->productStorage.Quantity(8), gSaveGame->field11A4C.amount.value,
                    gSaveGame->money.amount.value, order.slots[0].item, order.slots[0].quantity,
                    gSaveGame->shelf.Quantity(5), order.data.purchase, gSaveGame->barn.Find(0x42),
                    cow ? cow->Affection() : -1, gSaveGame->barn.stalls[0].feed[1]);
        std::printf(" chapter=%u spouse=%d partner=%d feather=%d shelf_feather=%d"
                    " affection0=%u affection1=%u affection2=%u",
                    gClock->Chapter(), gSaveGame->spouse, gSaveGame->eventFlags.counters[EventFlags::SpouseChoice],
                    gSaveGame->rucksack.Quantity(1311), gSaveGame->shelf.Quantity(1311),
                    affection[0].points, affection[1].points, affection[2].points);
        if (gClock->Chapter() > 0) {
            const auto& child = gSaveGame->positions[1];
            std::printf(" child_task=%d child_room=%d child_x=%.9g child_z=%.9g child_held_ticks=%d",
                        SavedResident(gSaveGame, 1)->taskType, gSaveGame->rooms[1], child.x, child.z,
                        gRuntimeState ? gRuntimeState->field580 : -1);
        }
        std::printf(" crop_stage=%d crop_progress=%u crop_dryness=%u crop_ripe=%d crop_seed=%d crop_water=%d"
                    " tomatoes=%d",
                    crop ? crop->stage : -1, crop ? crop->stageProgress : 0, crop ? crop->progress7 : 0,
                    crop && crop->flags.Get(2), crop ? crop->seed : 0, crop ? crop->water : 0,
                    gSaveGame->rucksack.Quantity(31) + gSaveGame->rucksack.Quantity(32) +
                        gSaveGame->rucksack.Quantity(33));
        std::printf(" chicken_affection=%d chicken_variant=%d coop_feed=%d eggs=%d"
                    " shelf_feed=%d bird_feed=%d carried=%d",
                    chicken ? chicken->Affection() : -1, chicken ? chicken->Variant() : -1,
                    gSaveGame->coopFeed.feed.value, gSaveGame->rucksack.Quantity(28),
                    gSaveGame->shelf.Quantity(2), gSaveGame->rucksack.Quantity(2), gSaveGame->player.carried);
        std::printf(" birds=%u rooster_variant=%d chick_variant=%d incubating=%d hatch_ticks=%u chick_named=%d",
                    CountBirds(&gSaveGame->animals), rooster ? rooster->Variant() : -1,
                    chick ? chick->Variant() : -1, gSaveGame->incubator.active, gSaveGame->incubator.deadline.ticks,
                    chick && nameCode(chick->Id()));
        const int horse = GetHorseId(&gSaveGame->animals);
        const auto horseName = nameCode(horse);
        const bool mounted = gRuntimeState && gRuntimeState->field3F2;
        const bool present = horse >= 0 && unsigned(horse) < std::size(gSaveGame->rooms);
        std::printf(" horse_id=%d horse_named=%d horse_name_code=%u horse_room=%d horse_x=%.9g horse_z=%.9g"
                    " mounted=%d horse_speed=%.9g", horse, horseName != 0, horseName,
                    present ? gSaveGame->rooms[horse] : -1,
                    present ? gSaveGame->positions[horse].x : 0, present ? gSaveGame->positions[horse].z : 0,
                    mounted, mounted ? gRuntimeState->field3D8 : 0);
        const auto& ledger = gSaveGame->cropLedger;
        const auto& dig = gSaveGame->report;
        std::printf(" dig_active=%d dig_result=%d dig_item=%d dig_count=%u dig_last=%d dig_bag=%d",
                    dig.active, dig.result, dig.value, gSaveGame->digFindBox.Count(), dig.lastFind,
                    dig.lastFind > 0 && dig.lastFind <= LastItem ? gSaveGame->rucksack.Quantity(dig.lastFind) : 0);
        const auto& farming = gSaveGame->player.farmingSkill;
        std::printf(" farming_xp=%d farming_level=%d takakura_schedule=%d",
                    farming.points, farming.level, SavedResident(gSaveGame, 7)->dailySchedule);
        std::printf(" tartan=%d hybrid_points=%d hybrid_mood=%d hybrid_skill=%d hybrid_active=%d"
                    " parent1=%d parent2=%d result=%d takakura_room=%d takakura_x=%.9g takakura_z=%.9g",
                    gSaveGame->flag299AE, ledger.first.value, ledger.third.value, ledger.second.value,
                    gRuntimeState && gRuntimeState->field49, gRuntimeState ? gRuntimeState->field3C : 0,
                    gRuntimeState ? gRuntimeState->field40 : 0, gRuntimeState ? gRuntimeState->field44 : 0,
                    gSaveGame->rooms[7], gSaveGame->positions[7].x, gSaveGame->positions[7].z);
        unsigned programs = 0;
        const auto& seen = gSaveGame->broadcast.history.seen;
        for (unsigned i = 0; i < std::size(seen); ++i)
            if (seen[i]) programs |= 1u << i;
        const int forecasts = gWeather ? gWeather->firstViewed | (gWeather->secondViewed << 1) : 0;
        std::printf(" forecast_seen=%d tv_seen=%u", forecasts, programs);
        std::printf(" guide=%d rumble=%d stereo=%d diary_slot=%d", gSaveGame->flag29A01,
                    gSaveGame->rumbleEnabled, OSGetSoundMode(), gRuntimeState ? AwlCardSlot() : -1);
        const auto* fishing = gFishingManager && gFishingManager->enabled ? gFishingManager : nullptr;
        int fish = 0;
        for (int item = 0x46f; item <= 0x47e; ++item) fish += gSaveGame->rucksack.Quantity(item);
        std::printf(" rod=%d fish_flags=%u fish_count=%d fishing=%d fish_area=%d fish_index=%d fish_bite=%d",
                    gSaveGame->rucksack.Quantity(1266), gSaveGame->flags & 0xffffu, fish,
                    fishing ? fishing->state : -1, fishing ? fishing->cast.area : -1,
                    fishing ? fishing->cast.fishIndex : -1, fishing ? fishing->cast.biteTimer : 0);
    }
    std::putchar('\n');
    std::fflush(stdout);
}
