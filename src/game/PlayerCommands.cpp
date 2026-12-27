#include "game/PlayerCommands.h"

using namespace PlayerCommands;

// Columns from GetPlayerCommandTarget. The facing variant is already folded into the
// target number. Column 42 comes from GetMountedCommandTarget and 76 is a rejected shipment.
// Keep the repeated column groups together so exceptions are visible per item.
#define ANIMAL_TARGETS /* 2-19 */                                                                  \
    Offer, TalkAnimal, TalkAnimal, TalkAnimal, Offer, Offer, TalkAnimal, TalkAnimal, 0, Offer,     \
        TalkAnimal, TalkAnimal, Offer, TalkAnimal, TalkAnimal, TalkAnimal, Offer, Offer
#define RESIDENT_TARGETS /* 20-28 */ Show, Show, Show, Show, 0, Show, Show, Show, 0
#define CHECK_FIELD /* 29-38 */ Check, Check, Check, Check, Check, Check, Check, Check, Check, Check
#define USE_FIELD /* 29-38 */ Use, Use, Use, Use, Use, Use, Use, Use, Check, Check
#define PLANT /* 29-38 */ Check, Use, Check, Check, Check, Check, Check, Check, Check, Check
#define GROUND /* 39-42 */ 0, 0, Check, 0
#define CHECK_FIXTURES /* 43-52 */                                                                 \
    Check, Check, Check, Check, Check, Check, Check, Check, Check, Check
#define ITEM_EXITS /* 53-60 */ 56, 58, 55, 57, 89, 90, 95, 96
#define ITEM_STORAGE /* 61-73 */                                                                   \
    Check, Check, Check, Check, Check, Store, Check, Check, Check, Check, Check, Check, Check
#define FOOD_STORAGE /* 61-73 */                                                                   \
    Check, Check, Check, Check, Check, Store, 43, 43, Check, Check, Check, Check, Check
#define CHECK_SHIPMENTS /* 74-76 */ Check, Check, Check
#define OTHER_TARGETS /* 77-85 */ 12, 98, 99, 100, Offer, Offer, Check, Check, 50

// Y is normally available for edible items at every target except 42.
#define TEN(c) c, c, c, c, c, c, c, c, c, c
#define EAT_AFTER_MOUNT                                                                            \
    TEN(Consume), TEN(Consume), TEN(Consume), TEN(Consume), Consume, Consume, Consume
#define EAT                                                                                        \
    TEN(Consume), TEN(Consume), TEN(Consume), TEN(Consume), Consume, Consume, 0, EAT_AFTER_MOUNT

const ActionPair playerCommands[SourceCount] = {
    // 0. Unclassified
    {{}, {}},

    // 1. Empty hands
    {{0, 0, TalkAnimal, 19, TalkAnimal, 20, TalkAnimal, TalkAnimal, Mount, TalkAnimal, 0,
      TalkAnimal, TalkAnimal, TalkAnimal, TalkAnimal, 19, TalkAnimal, 20, 6, 7,
      Talk, Talk, 4, 4, 0, Talk, Talk, Talk, 0,
      Check, Check, Check, Check, Check, 28, Check, 26, Check, 28,
      0, 0, 27, Dismount,
      Check, Check, Check, Check, Check, Check, 36, Check, Check, Check,
      52, 54, 51, 53, 87, 88, 95, 96,
      97, Check, 34, Check, 37, Check, Check, Check, 36, Check, Check, Check, Check,
      CHECK_SHIPMENTS,
      2, 98, 99, 100, 6, 6, Check, Check, 50},
     {0, 0, Pet, 0, 0, 0, Pet, Pet, 0, 0, 0, Pet, 0, 0, Pet, 0, 0, 0, 0, 0,
      6, 8, 6, 8, 0, 9, 8, 0, 0, TEN(0), 0, 0, 0, 32}},

    // 2. Carrying actor 2
    {{TalkCarried, TalkCarried, Offer, TalkCarried, TalkCarried, TalkCarried, Offer, Offer,
      TalkCarried, TalkCarried, 0, Offer, TalkCarried, TalkCarried, Offer, TalkCarried,
      TalkCarried, TalkCarried, Offer, Offer,
      0, 0, 0, 0, 0, 0, 0, Show, 0, TEN(TalkCarried), 0, 0, TalkCarried, 0,
      CHECK_FIXTURES, 60, 62, 59, 61, 91, 92, 95, 96,
      TEN(TalkCarried), TalkCarried, TalkCarried, TalkCarried, TalkCarried, TalkCarried,
      TalkCarried,
      TalkCarried, 98, 99, 100, Offer, Offer, TalkCarried, TalkCarried, TalkCarried},
     {TEN(PutDown), 0, PutDown, PutDown, PutDown, PutDown, PutDown, PutDown, PutDown, PutDown,
      PutDown,
      0, 0, 0, 0, 0, 0, 0, PutDown, PutDown, TEN(0),
      TEN(PutDown), TEN(PutDown), TEN(PutDown), TEN(PutDown),
      PutDown, PutDown, PutDown, PutDown, PutDown, PutDown, 0}},

    // 3. Carrying actors 48-55
    {{PutDown, PutDown, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, PutDown, PutDown, Check, 0,
      Check, Check, PutDown, PutDown, Check, Check, Check, Check, PutDown, Check,
      65, 69, 63, 67, 0, 0, 95, 96, TEN(Check), Check, Check, Check,
      CHECK_SHIPMENTS, OTHER_TARGETS},
     {PetCarried, NorthAction, PetCarried, PetCarried, PetCarried, PetCarried, PetCarried,
      PetCarried, PetCarried, PetCarried, 0, PetCarried, PetCarried, PetCarried, PetCarried,
      PetCarried, PetCarried, PetCarried, PetCarried, PetCarried,
      0, 0, 0, 0, 0, 0, 0, TEN(PetCarried), PetCarried, PetCarried, PetCarried, PetCarried,
      PetCarried, 0, TEN(PetCarried), TEN(PetCarried), TEN(PetCarried), TEN(PetCarried),
      PetCarried, PetCarried, 0}},

    // 4. Carrying actors 56-60
    {{PutDown, PutDown, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, PutDown, PutDown, Check, 0,
      Check, Check, PutDown, PutDown, Check, Check, Check, Check, PutDown, Check,
      73, 77, 71, 75, 0, 0, 95, 96, TEN(Check), Check, Check, Check,
      CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 5. Category 1
    {{InspectItem, InspectItem, ANIMAL_TARGETS,
      RESIDENT_TARGETS, Use, Use, Use, Use, Use, Use, Use, 18, Check, Check,
      GROUND, CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 6. Category 2
    {{InspectItem, InspectItem, ANIMAL_TARGETS,
      RESIDENT_TARGETS, Check, Check, Check, Use, Use, Use, Use, Use, Check, Check,
      Use, 0, Check, 0, CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE,
      CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 7. Category 3 (watering cans)
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, USE_FIELD, GROUND,
      Check, Check, Check, Check, Check, Check, Check, Check, Check, Refill,
      ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 8. Category 4
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 9. Items 0x4F6 and 0x4F7
    {{InspectItem, InspectItem, Offer, 16, TalkAnimal, 17, Offer, Offer, TalkAnimal, TalkAnimal,
      0, Offer, TalkAnimal, TalkAnimal, Offer, TalkAnimal, TalkAnimal, TalkAnimal, Offer, Offer,
      RESIDENT_TARGETS, CHECK_FIELD, GROUND, CHECK_FIXTURES,
      ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 10. Items 0x4F8 and 0x4F9
    {{InspectItem, InspectItem, Offer, TalkAnimal, TalkAnimal, TalkAnimal, Offer, Offer, TalkAnimal,
      TalkAnimal, 0, Offer, TalkAnimal, TalkAnimal, Offer, 16, TalkAnimal, 17, Offer, Offer,
      RESIDENT_TARGETS, CHECK_FIELD, GROUND, CHECK_FIXTURES,
      ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 11. Category 6
    {{InspectItem, InspectItem, Offer, TalkAnimal, TalkAnimal, TalkAnimal, Offer, Offer, TalkAnimal,
      TalkAnimal, 0, Offer, Use, TalkAnimal, Offer, TalkAnimal, TalkAnimal, TalkAnimal,
      Offer, Offer, RESIDENT_TARGETS, CHECK_FIELD, GROUND, CHECK_FIXTURES,
      ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 12. Category 7
    {{InspectItem, InspectItem, Offer, Use, TalkAnimal, Use, Offer, Offer, Use, TalkAnimal, 0,
      Offer, Use, TalkAnimal, Offer, Use, TalkAnimal, Use, Offer, Offer,
      RESIDENT_TARGETS, CHECK_FIELD, GROUND, CHECK_FIXTURES,
      ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS},
     {0, 0, 0, NorthAction, 0, NorthAction, 0, 0, NorthAction, 0, 0, 0, NorthAction, 0, 0,
      NorthAction, 0, NorthAction}},

    // 13. Category 17
    {{InspectItem, InspectItem, Use, Use, Use, Use, Use, Use, Use, Use, 0, Use, Use, Use, Use,
      Use, Use, Use, Use, Use, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 14. Seeds
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, PLANT, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE, Check, ShipCrop, Check, OTHER_TARGETS}, {}},

    // 15. Seeds with generation 2
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, PLANT, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE, Check, ShipCrop, Check, OTHER_TARGETS}, {}},

    // 16. Item 6
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, FOOD_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS},
     {TEN(Consume), 0, TEN(Consume), Consume, Consume, Consume, 0, Consume, Consume, Consume, 0,
      TEN(Consume), Consume, Consume, Consume, 0, EAT_AFTER_MOUNT}},

    // 17. Category 16
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, USE_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 18. Item 0x459
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS,
      Check, Check, Check, Give, Give, Store, Check, Check, Check, Check, Check, Check, Check,
      CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 19. Ordinary items
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, ITEM_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 20. Category 20
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS,
      Check, Check, Check, Give, Give, Store, Check, Check, Check, Check, Check, Check, Check,
      CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 21. Items with flag 0x02 or 0x04 after the earlier item and category tests
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, FOOD_STORAGE, CHECK_SHIPMENTS, OTHER_TARGETS}, {EAT}},

    // 22. Category 19
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, FOOD_STORAGE, ShipProduct, Check, Check, OTHER_TARGETS}, {EAT}},

    // 23. Items for which GetGiftItemGroup returns 4
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, FOOD_STORAGE, ShipProduct, Check, Check, OTHER_TARGETS}, {EAT}},

    // 24. Produce
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, FOOD_STORAGE, Check, ShipCrop, Check, OTHER_TARGETS}, {EAT}},

    // 25. Category 21
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS,
      Check, Check, Check, Check, Check, Store, Check, Check, Check, Check, Check, Check, 45,
      CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 26. Item 3
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      Give, Check, Check, Check, Check, Check, Give, Give, Check, Check, ITEM_EXITS, ITEM_STORAGE,
      CHECK_SHIPMENTS, 12, 98, 99, 100, Offer, Offer, Give, Check, 50}, {}},

    // 27. Item 4
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      Give, Check, Check, Check, Check, Check, Check, Check, Check, Check, ITEM_EXITS, ITEM_STORAGE,
      CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 28. Item 2
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      Check, Check, Check, Give, Check, Check, Check, Check, Check, Check, ITEM_EXITS, ITEM_STORAGE,
      CHECK_SHIPMENTS, OTHER_TARGETS}, {}},

    // 29. Item 30
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS,
      Check, Check, Check, Check, Check, Store, 43, 43, Check, Check, 44, Check, Check,
      ShipProduct, Check, Check, OTHER_TARGETS}, {EAT}},

    // 30. Category 29
    {{InspectItem, InspectItem, ANIMAL_TARGETS, RESIDENT_TARGETS, CHECK_FIELD, GROUND,
      CHECK_FIXTURES, ITEM_EXITS, FOOD_STORAGE, ShipProduct, Check, Check, OTHER_TARGETS}, {EAT}},
};
