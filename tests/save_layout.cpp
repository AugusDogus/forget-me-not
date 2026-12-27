#include "game/SaveDataManager.h"
#include "game/SaveGame.h"
#include "game/Wind.h"

#ifndef __MWERKS__
#error Use the game's CodeWarrior compiler.
#endif

#define OFFSET(T, field, value) typedef char at_##T##_##field[(u32)&((T*)0)->field == value ? 1 : -1]
#define SIZE(T, bytes) typedef char size_##T[sizeof(T) == bytes ? 1 : -1]
#define ARRAY(T, field, count, stride) \
    typedef char bytes_##T##_##field[sizeof(((T*)0)->field) == (count) * (stride) ? 1 : -1]; \
    typedef char width_##T##_##field[sizeof(((T*)0)->field[0]) == (stride) ? 1 : -1]

// GYWEE9 SceneLoad allocations at 801779A4 and 801779F8.
SIZE(SaveGame, 0x2A394);

// 8000D250 constructor. r31 is this, also stored into gSaveGame at 8000D35C.
OFFSET(SaveGame, rucksack, 0x50);
OFFSET(SaveGame, refrigerator, 0x1480);
OFFSET(SaveGame, foodStock, 0x14A8);
OFFSET(SaveGame, shelf, 0x14D0);
OFFSET(SaveGame, seedMaker, 0x14F8);
OFFSET(SaveGame, toolRack, 0x1550);
OFFSET(SaveGame, ledger, 0x1578);
OFFSET(SaveGame, productStorage, 0x1119C);
OFFSET(SaveGame, cropStorage, 0x111BC);
OFFSET(SaveGame, orderSelection, 0x111DC);
OFFSET(SaveGame, statement, 0x11244);
OFFSET(SaveGame, activeStatement, 0x11568);
OFFSET(SaveGame, digFindBox, 0x1188C);
OFFSET(SaveGame, supplies, 0x118B4);
OFFSET(SaveGame, collectionBox, 0x118C8);
OFFSET(SaveGame, queue, 0x118F4);
OFFSET(SaveGame, storage, 0x11960);
OFFSET(SaveGame, money, 0x11A14);
OFFSET(SaveGame, field11A30, 0x11A30);
OFFSET(SaveGame, field11A4C, 0x11A4C);
OFFSET(SaveGame, dishes, 0x11A68);
OFFSET(SaveGame, upgradeOrder, 0x11A84);
OFFSET(SaveGame, animalOrders, 0x11A9C);
OFFSET(SaveGame, orderSchedule, 0x11B08);
OFFSET(SaveGame, pendingOrder, 0x11B58);
OFFSET(SaveGame, player, 0x11B80); // 801130C4
OFFSET(SaveGame, names, 0x11D00);
OFFSET(SaveGame, eventFlags, 0x12078); // 80113078, 80013B4C
OFFSET(SaveGame, barn, 0x123D0);
OFFSET(SaveGame, coopFeed, 0x124A4);
OFFSET(SaveGame, incubator, 0x124B4);
OFFSET(SaveGame, residents, 0x124C4); // 8000DC50
ARRAY(SaveGame, residents, 33, 0x124);
OFFSET(SaveGame, childStats, 0x14A68); // 80126964
OFFSET(SaveGame, partnerAffection, 0x14AF0);
ARRAY(SaveGame, partnerAffection, 3, 0x20);
OFFSET(SaveGame, cropLedger, 0x14B50);
OFFSET(SaveGame, report, 0x14C04);
OFFSET(SaveGame, pet, 0x14D50);
OFFSET(SaveGame, dogMotion, 0x14DE4);
OFFSET(SaveGame, grass, 0x14E84); // 8000DC78
ARRAY(SaveGame, grass, 572, 8);
OFFSET(SaveGame, crops, 0x16064); // 8000DC90
ARRAY(SaveGame, crops, 210, 0x15C);
OFFSET(SaveGame, calendar, 0x27DDC);
OFFSET(SaveGame, broadcast, 0x27DE4);
OFFSET(SaveGame, recordPlayer, 0x27E34);
OFFSET(SaveGame, field27E40, 0x27E40);
OFFSET(SaveGame, field27E46, 0x27E46);
OFFSET(SaveGame, counts, 0x27E4C);
ARRAY(SaveGame, counts, 4, 2);
OFFSET(SaveGame, spouse, 0x27E54);
OFFSET(SaveGame, mapItems, 0x27E58);
OFFSET(SaveGame, animals, 0x27E60);
OFFSET(SaveGame, facility0, 0x299A4);
OFFSET(SaveGame, facility1, 0x299A5);
OFFSET(SaveGame, facility2, 0x299A6);
OFFSET(SaveGame, facility3, 0x299A7);
OFFSET(SaveGame, flag299A8, 0x299A8);
OFFSET(SaveGame, flag299A9, 0x299A9);
OFFSET(SaveGame, petFoodAvailable, 0x299AA);
OFFSET(SaveGame, flag299AB, 0x299AB);
OFFSET(SaveGame, flag299AC, 0x299AC);
OFFSET(SaveGame, flag299AD, 0x299AD);
OFFSET(SaveGame, flag299AE, 0x299AE);
OFFSET(SaveGame, calfAreaActive, 0x299AF);
OFFSET(SaveGame, calfFeedPending, 0x299B0);
OFFSET(SaveGame, first, 0x299B4);
OFFSET(SaveGame, second, 0x299BC);
OFFSET(SaveGame, third, 0x299C4);
OFFSET(SaveGame, fourth, 0x299CC);
OFFSET(SaveGame, fifth, 0x299D4);
OFFSET(SaveGame, sixth, 0x299DC);
OFFSET(SaveGame, seventh, 0x299E4);
OFFSET(SaveGame, seed, 0x299EC);
OFFSET(SaveGame, linkPeerId, 0x299F0);
OFFSET(SaveGame, claimedLinkFlags, 0x299F4);
OFFSET(SaveGame, linkPoints, 0x299F8);
OFFSET(SaveGame, flags, 0x299FC);
OFFSET(SaveGame, rumbleEnabled, 0x29A00);
OFFSET(SaveGame, flag29A01, 0x29A01);
OFFSET(SaveGame, field29A04, 0x29A04);
OFFSET(SaveGame, schedule, 0x29A08); // 80013B5C
OFFSET(SaveGame, dogId, 0x29A60); // 8012697C
OFFSET(SaveGame, catId, 0x29A64); // 80126970
OFFSET(SaveGame, petFoodItem, 0x29A68); // 8000E264
OFFSET(SaveGame, savedFlags, 0x29A6C);
ARRAY(SaveGame, savedFlags, 64, 8);
OFFSET(SaveGame, pendingDishes, 0x29C6C);
OFFSET(SaveGame, dialogueCounter, 0x29C72);

// 8000DA7C initializer and 8000E2AC..8000E308 transfer lengths.
OFFSET(SaveGame, positions, 0x29C78);
ARRAY(SaveGame, positions, 65, 0xC);
OFFSET(SaveGame, directions, 0x29F84);
ARRAY(SaveGame, directions, 65, 0xC);
OFFSET(SaveGame, rooms, 0x2A290);
ARRAY(SaveGame, rooms, 65, 4);

// Contiguous starts from 8000D250 and explicit array strides.
SIZE(SavedNames, 0x378);
SIZE(AnimalData, 0x1B44);
SIZE(ResidentRecord, 0x124);
SIZE(ChildStats, 0x88);
SIZE(PlayerStatus, 0x180);
SIZE(EventFlags, 0x358);
SIZE(ScheduleController, 0x58);
SIZE(SavedFlag, 8);
SIZE(Timestamp, 8);

// 8004B26C and 8004EBB4.
OFFSET(PlayerStatus, stamina, 0x4);
OFFSET(PlayerStatus, maxStamina, 0x10);
OFFSET(PlayerStatus, fullness, 0x14);
OFFSET(PlayerStatus, mood, 0x20);
OFFSET(PlayerStatus, ranchingSkill, 0x2C);
OFFSET(PlayerStatus, farmingSkill, 0x30);
OFFSET(PlayerStatus, cookingSkill, 0x34);
SIZE(StatusLevel, 4);
OFFSET(StatusLevel, points, 0);
OFFSET(StatusLevel, level, 2);
OFFSET(PlayerStatus, hoePoints, 0x38);
OFFSET(PlayerStatus, sicklePoints, 0x44);
OFFSET(PlayerStatus, wateringCanPoints, 0x50);
OFFSET(PlayerStatus, cowMilkerPoints, 0x5C);
OFFSET(PlayerStatus, goatMilkerPoints, 0x68);
OFFSET(PlayerStatus, shearingTool0Points, 0x74);
OFFSET(PlayerStatus, shearingTool1Points, 0x80);
OFFSET(PlayerStatus, shearingTool2Points, 0x8C);
OFFSET(PlayerStatus, hoeUses, 0x98);
ARRAY(PlayerStatus, hoeUses, 5, 6);
OFFSET(PlayerStatus, sickleUses, 0xB6);
ARRAY(PlayerStatus, sickleUses, 5, 6);
OFFSET(PlayerStatus, wateringCanUses, 0xD4);
ARRAY(PlayerStatus, wateringCanUses, 4, 6);
OFFSET(PlayerStatus, cowMilkerUses, 0xEC);
OFFSET(PlayerStatus, goatMilkerUses, 0xF2);
OFFSET(PlayerStatus, shearingToolUses, 0xF8);
ARRAY(PlayerStatus, shearingToolUses, 3, 6);
OFFSET(PlayerStatus, brushUses, 0x10A);
OFFSET(PlayerStatus, fishingRodUses, 0x110);
ARRAY(PlayerStatus, fishingRodUses, 2, 6);
OFFSET(PlayerStatus, wakeTime, 0x11C);
OFFSET(PlayerStatus, sleepTime, 0x124);
OFFSET(PlayerStatus, awakeLimit, 0x12C);
OFFSET(PlayerStatus, sleepinessTime, 0x134);
OFFSET(PlayerStatus, nextHungerWarning, 0x13C);
OFFSET(PlayerStatus, item, 0x144);
OFFSET(PlayerStatus, carried, 0x148);
OFFSET(PlayerStatus, sleepy, 0x14C);
OFFSET(PlayerStatus, recoveryRate, 0x150);
OFFSET(PlayerStatus, staminaCostRate, 0x154);
OFFSET(PlayerStatus, staminaWarning20, 0x158);
OFFSET(PlayerStatus, staminaWarning40, 0x159);
OFFSET(PlayerStatus, criticalHungerWarning, 0x15A);
OFFSET(PlayerStatus, hungerWarning, 0x15B);
OFFSET(PlayerStatus, sleepinessWarning, 0x15C);
OFFSET(PlayerStatus, skillGroup, 0x160);
OFFSET(PlayerStatus, dreamFrames, 0x164);
OFFSET(PlayerStatus, dreamType, 0x168);
OFFSET(PlayerStatus, staminaResting, 0x16C);
OFFSET(PlayerStatus, position, 0x170);
OFFSET(PlayerStatus, horseStateFlag, 0x17C);
OFFSET(PlayerStatus, flag17D, 0x17D);

// 80073DE8, 800742D8, and ClearResidentLocationHistory at 80078254.
OFFSET(ResidentRecord, id, 0x4);
OFFSET(ResidentRecord, taskType, 0x6);
OFFSET(ResidentRecord, mood, 0x7);
OFFSET(ResidentRecord, energy, 0x8);
OFFSET(ResidentRecord, introduced, 0xC);
OFFSET(ResidentRecord, greeted, 0xD);
OFFSET(ResidentRecord, statTopic, 0xE);
OFFSET(ResidentRecord, savedValue, 0xF);
OFFSET(ResidentRecord, talkCount, 0x10);
OFFSET(ResidentRecord, dailyTalkCount, 0x11);
OFFSET(ResidentRecord, field12, 0x12);
OFFSET(ResidentRecord, field13, 0x13);
OFFSET(ResidentRecord, previousItem, 0x14);
OFFSET(ResidentRecord, receivedItem, 0x16);
OFFSET(ResidentRecord, elapsed, 0x18);
OFFSET(ResidentRecord, duration, 0x1C);
OFFSET(ResidentRecord, minimum, 0x20);
OFFSET(ResidentRecord, dailySchedule, 0x24);
OFFSET(ResidentRecord, scheduleStep, 0x25);
OFFSET(ResidentRecord, actionSequence, 0x26);
OFFSET(ResidentRecord, actionStep, 0x27);
OFFSET(ResidentRecord, location, 0x28);
OFFSET(ResidentRecord, previousLocation, 0x2A);
OFFSET(ResidentRecord, visited, 0x2C);
ARRAY(ResidentRecord, visited, 3, 2);
OFFSET(ResidentRecord, itemExpiry, 0x34);
OFFSET(ResidentRecord, sleepTransition, 0x3C);
OFFSET(ResidentRecord, departure, 0x44);
OFFSET(ResidentRecord, scheduleStart, 0x4C);
OFFSET(ResidentRecord, flags, 0x54);
OFFSET(ResidentRecord, options, 0x108);

// 800784AC and ConstructResidentProgressEntry at 800796BC.
OFFSET(ChildStats, entries, 0x4);
ARRAY(ChildStats, entries, 6, 0x10);
OFFSET(ChildStats, first, 0x64);
OFFSET(ChildStats, second, 0x65);
OFFSET(ChildStats, third, 0x66);
OFFSET(ChildStats, dailyChildInteractionCount, 0x67);
OFFSET(ChildStats, field68, 0x68);
OFFSET(ChildStats, flags, 0x6C);
OFFSET(ChildFlags, storage, 0x18);
ARRAY(ChildFlags, storage, 2, 1);
SIZE(ChildSkill, 0x10);
OFFSET(ChildSkill, ability, 0x0);
OFFSET(ChildSkill, interest, 0x2);
OFFSET(ChildSkill, abilityPoints, 0x4);
OFFSET(ChildSkill, interestPoints, 0x8);
OFFSET(ChildSkill, previousAbility, 0xC);

// 8010B7AC, 8010BE0C (72 counters cleared), 8010C188 (512 bytes transferred).
OFFSET(EventFlags, story, 0x4);
OFFSET(EventFlags, completed, 0x2C);
OFFSET(EventFlags, active, 0xC4);
OFFSET(EventFlags, counters, 0x11C);
ARRAY(EventFlags, counters, 128, 4);
OFFSET(EventFlags, greetings, 0x31C);
OFFSET(EventFlags, pending, 0x33C);

// 80144E34, 80145448, 801454BC and 80145DD0.
OFFSET(ScheduleController, state, 0x4);
OFFSET(ScheduleController, choices, 0x38);
ARRAY(ScheduleController, choices, 3, 8);
OFFSET(ScheduleController, nextSeason, 0x50);
SIZE(ScheduleEvents, 0x34);
OFFSET(ScheduleEvents, active, 0x0);
OFFSET(ScheduleEvents, nextHalfSeason, 0x4);
OFFSET(ScheduleEvents, eventEnd, 0xC);
OFFSET(ScheduleEvents, seen, 0x14);
OFFSET(ScheduleEvents, previous, 0x30);
SIZE(ScheduleChoice, 8);
OFFSET(ScheduleChoice, skill, 0x0);
OFFSET(ScheduleChoice, variant, 0x4);

// Wind construction at 80148F78 and the three transfer routines.
using namespace Wind;
SIZE(Manager, 0x38);
SIZE(Speed, 0x18);
SIZE(Direction, 0x1C);
OFFSET(Manager, speed, 0x4);
OFFSET(Manager, direction, 0x1C);

// wlp1 35AF0 allocates the card manager. 3EE28 polls both pairs of channels.
typedef MemoryCards::Manager CardManager;
typedef MemoryCards::Channel CardChannel;
typedef MemoryCards::Status CardStatus;
SIZE(CardManager, 0x14120);
OFFSET(CardManager, workArea, 0x20);
OFFSET(CardManager, channels, 0x14020);
OFFSET(CardManager, probes, 0x140A0);
SIZE(CardChannel, 0x38);
OFFSET(CardChannel, result, 0x14);
OFFSET(CardChannel, fileNo, 0x28);
OFFSET(CardChannel, writeOffset, 0x2C);
OFFSET(CardChannel, readOffset, 0x30);
OFFSET(CardChannel, present, 0x34);
OFFSET(CardChannel, open, 0x35);

// wlp1 3F4CC tests the computed banner offset. 41F3C sets both source addresses.
SIZE(CardStatus, 0x6C);
OFFSET(CardStatus, bannerFormat, 0x2E);
OFFSET(CardStatus, iconAddr, 0x30);
OFFSET(CardStatus, iconFormat, 0x34);
OFFSET(CardStatus, iconSpeed, 0x36);
OFFSET(CardStatus, commentAddr, 0x38);
OFFSET(CardStatus, offsetBanner, 0x3C);
OFFSET(CardStatus, offsetIcon, 0x44);
OFFSET(CardStatus, offsetData, 0x68);

// wlp1 35D40 allocates 0xA8 bytes. 416D4 constructs the stream base at 0x9C.
SIZE(SaveDataManager, 0xA8);
OFFSET(SaveDataManager, cardStatus, 0x8);
OFFSET(SaveDataManager, header, 0x74);
OFFSET(SaveDataManager, buffer, 0x8C);
OFFSET(SaveDataManager, cursor, 0x90);
OFFSET(SaveDataManager, size, 0x94);
OFFSET(SaveDataManager, checksum, 0x98);
