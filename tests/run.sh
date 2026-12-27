#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT

# The host ABI places C++ virtual bases differently from the GameCube.
compiler=build/compilers/GC/1.3.2/mwcceppc.exe
if [ -x build/tools/wibo ] && [ -f "$compiler" ]; then
    build/tools/wibo "$compiler" -nodefaults -proc gekko -align powerpc -enum int \
        -Cpp_exceptions off -RTTI off -char unsigned -nosyspath -i include \
        -c tests/save_layout.cpp -o "$build/save_layout.o"
fi

"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/arc.cpp \
    src/sdk/Arc.cpp -o "$build/arc"
"$build/arc"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/game.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/GameTime.cpp src/game/Random.cpp src/game/FrameEvents.cpp \
    src/game/EventBits.cpp src/game/Weather.cpp src/game/SceneTiming.cpp \
    src/game/WeatherTransitions.cpp src/game/WorldSettings.cpp src/game/methods/Leaf8001.cpp \
    src/game/methods/Actions800102DC.cpp src/game/methods/Actions800105CC.cpp \
    src/game/methods/Handlers800106D4.cpp src/game/methods/Operations80012A2C.cpp \
    src/game/methods/Logic800154A0.cpp src/game/methods/Logic80015558.cpp \
    src/game/methods/Adjustments80015760.cpp src/game/methods/Interactions800158FC.cpp \
    src/game/methods/Updates80015A34.cpp -o "$build/game"
"$build/game"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/wind.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/GameTime.cpp src/game/DayTimer.cpp src/game/methods/Operations80148C54.cpp \
    src/game/methods/Actions80148DA8.cpp src/game/methods/Logic80148360.cpp \
    src/game/methods/Handlers80140F90.cpp src/game/Wind.cpp \
    src/game/methods/Logic8012F374.cpp src/game/Random.cpp src/game/FieldRandomRanges.cpp -o "$build/wind"
"$build/wind"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/geometry.cpp tests/mtx.cpp tests/collision.cpp tests/trees.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/GameTime.cpp src/game/DayTimer.cpp src/game/ShadowCamera.cpp \
    src/game/OcclusionManager.cpp src/game/methods/Leaf8012.cpp \
    src/game/methods/Logic8019ADAC.cpp src/game/methods/Leaf8019.cpp \
    src/game/Axes.cpp src/game/Directions.cpp src/game/Camera.cpp src/game/Geometry.cpp \
    src/game/Collision.cpp src/game/CollisionEdge.cpp src/shared/ObjectTree.cpp -o "$build/geometry"
"$build/geometry"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/profiles.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections src/game/ResidentRecord.cpp \
    src/game/IdMap.cpp src/game/IdMapController.cpp src/game/IdResource.cpp \
    src/game/Location.cpp src/game/LocationAvailable.cpp src/game/Outside.cpp \
    src/game/Random.cpp src/game/CharacterProfile.cpp src/game/ProfileData.cpp \
    src/game/GameTime.cpp src/game/PackedArray.cpp src/game/methods/Leaf8001.cpp \
    src/game/methods/Logic80078254.cpp src/game/methods/Handlers8007423C.cpp \
    src/game/methods/Actions80072974.cpp src/game/methods/Leaf8007.cpp \
    src/game/methods/Logic80078278.cpp src/game/ChildGrowth.cpp \
    src/game/methods/Adjustments800793A0.cpp src/game/methods/Interactions800792DC.cpp \
    src/game/methods/Operations80070A94.cpp src/game/methods/Actions80005B20.cpp \
    src/game/methods/Actions801400D4.cpp src/game/methods/Actions801223BC.cpp \
    src/game/ScheduleController.cpp -o "$build/profiles"
"$build/profiles"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/actors.cpp \
    src/game/ActorSpeed.cpp src/game/ActorMovement.cpp src/game/GameTime.cpp -o "$build/actors"
"$build/actors"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/animal_movement.cpp tests/mtx.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/AnimalMovement.cpp src/game/AnimalStep.cpp src/game/AnimalWander.cpp src/game/AnimalChase.cpp \
    src/game/AnimalMotionSettings.cpp src/game/FieldRandomRanges.cpp src/game/MapObject.cpp \
    src/game/Axes.cpp src/game/Random.cpp src/game/methods/Logic80186AF8.cpp \
    src/game/methods/Logic8012AA50.cpp -o "$build/animal_movement"
"$build/animal_movement"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/player_commands.cpp \
    src/game/PlayerCommands.cpp src/game/methods/Logic8001153C.cpp -o "$build/player_commands"
"$build/player_commands"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/packed.cpp \
    src/game/PackedArray.cpp src/game/PriorityMask.cpp -o "$build/packed"
"$build/packed"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/resident_locations.cpp \
    src/game/PackedArray.cpp src/game/ResidentSlot.cpp src/game/ResidentLocationMaps.cpp \
    src/game/ResidentLocations.cpp src/game/ResidentSchedules.cpp src/game/ResidentThresholds.cpp \
    src/game/ResidentTargetActions.cpp -o "$build/resident_locations"
"$build/resident_locations"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/tasks.cpp tests/effects.cpp tests/mtx.cpp \
    src/game/Task.cpp src/game/TaskManager.cpp src/game/TaskCallbacks.cpp src/game/TaskList.cpp \
    src/game/PackedArray.cpp src/game/PriorityMask.cpp src/game/ScreenFade.cpp src/game/ScreenFadeDraw.cpp \
    src/game/Curve.cpp src/game/ScreenEffect.cpp src/game/TimedEffects.cpp src/game/MushEffect.cpp \
    src/game/MushDraw.cpp src/game/CaptureTexture.cpp src/game/RuntimeTexture.cpp \
    src/game/TevSetup.cpp src/game/TevSwap.cpp -o "$build/tasks"
"$build/tasks"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/rooms.cpp tests/storage.cpp tests/map.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/Storage.cpp src/game/Inventory.cpp src/game/Rucksack.cpp src/game/ObjectBoxStorage.cpp src/game/ToolRack.cpp \
    src/game/MapCondition.cpp src/game/Barn.cpp src/game/ItemData.cpp src/game/ItemGroups.cpp \
    src/game/Axes.cpp src/game/GameTime.cpp src/shared/RoomPlacement.cpp \
    src/game/IdMap.cpp src/game/IdMapController.cpp src/game/IdResource.cpp \
    src/game/Random.cpp src/game/Location.cpp src/game/LocationAvailable.cpp src/game/Outside.cpp \
    src/game/PackedArray.cpp src/game/MapChangePoint.cpp src/game/RoomGroup.cpp src/game/RoomInfo.cpp \
    src/game/ResidentSlot.cpp src/game/ResidentSave.cpp src/game/RoomActors.cpp -o "$build/rooms"
"$build/rooms"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/storage_menu.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections src/wlp1/methods/Logic0000E92C.cpp \
    src/game/Inventory.cpp src/game/Rucksack.cpp src/game/ItemData.cpp src/game/ObjectBoxStorage.cpp -o "$build/storage_menu"
"$build/storage_menu"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/save_data.cpp tests/card_artwork.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/PackedArray.cpp src/game/GameTime.cpp src/game/SavedNames.cpp \
    src/wlp1/methods/Logic0003ED8C.cpp src/wlp1/methods/Logic00041F3C.cpp \
    src/wlp1/methods/ConsoleLayouts.cpp src/game/Texture.cpp \
    src/wlp1/methods/Actions00040248.cpp src/wlp1/methods/Actions000412E4.cpp src/wlp1/methods/Actions000420FC.cpp \
    src/wlp1/methods/Logic00041620.cpp src/wlp1/SaveBuffers.cpp src/wlp1/SaveStream.cpp \
    src/wlp1/SaveFile.cpp src/wlp1/SaveSlot.cpp src/wlp1/methods/Logic00042C00.cpp \
    src/wlp1/methods/Leaf0008.cpp src/wlp1/methods/Operations00040CCC.cpp src/wlp1/methods/Updates00041E44.cpp \
    -o "$build/save_data"
"$build/save_data"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/farm_save.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/FarmSave.cpp src/game/GameTime.cpp src/game/LivestockQueue.cpp src/game/Random.cpp \
    src/game/methods/Leaf8001.cpp src/game/methods/Logic800580C0.cpp src/game/methods/Effects800580F0.cpp \
    src/game/methods/Actions801300D0.cpp src/game/methods/Logic80131DF8.cpp src/game/methods/Logic801320C0.cpp \
    src/game/methods/Logic80133AC0.cpp src/game/methods/Updates8013086C.cpp src/game/methods/Logic8008DB24.cpp \
    src/game/methods/Actions80082310.cpp src/game/methods/Logic8008DF7C.cpp src/game/PackedArray.cpp \
    src/game/Axes.cpp src/game/methods/Actions800D004C.cpp src/game/methods/Logic800D696C.cpp \
    src/game/methods/Logic80151978.cpp src/game/methods/Logic80151F74.cpp \
    src/game/methods/Handlers80152074.cpp src/game/Barn.cpp src/game/methods/Handlers80080238.cpp \
    src/game/AnimalCare.cpp src/game/methods/Actions80088F30.cpp -o "$build/farm_save"
"$build/farm_save"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/order_list.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections src/game/ItemGroups.cpp src/game/FarmSave.cpp \
    src/game/OrderSelection.cpp src/game/Ledger.cpp src/game/methods/Logic80054330.cpp \
    src/game/methods/Logic800F517C.cpp src/game/methods/Actions80050CC8.cpp src/game/methods/Logic80053CBC.cpp \
    src/game/methods/Adjustments800545F8.cpp src/game/methods/Actions800545AC.cpp \
    src/game/methods/Leaf8005.cpp src/game/methods/Updates80053EB8.cpp -o "$build/order_list"
"$build/order_list"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/event_flags.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/GameTime.cpp src/game/PackedArray.cpp src/game/methods/Actions8010299C.cpp \
    src/game/methods/Logic80109F20.cpp src/game/methods/Logic8010BDBC.cpp \
    src/game/methods/Logic8010C0C0.cpp -o "$build/event_flags"
"$build/event_flags"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/child_schedule.cpp \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    src/game/methods/Handlers80140F90.cpp src/game/methods/Handlers80145DD0.cpp \
    src/game/methods/Logic801453C4.cpp src/game/methods/Interactions80141560.cpp \
    src/game/ScheduleController.cpp src/game/ScheduleThresholds.cpp src/game/methods/Leaf8001.cpp \
    src/game/methods/Actions800105CC.cpp src/game/GameTime.cpp src/game/PackedArray.cpp \
    -o "$build/child_schedule"
"$build/child_schedule"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/seed_maker.cpp \
    src/game/SeedMaker.cpp src/game/CropItem.cpp src/game/ItemData.cpp -o "$build/seed_maker"
"$build/seed_maker"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/messages.cpp \
    src/game/Message.cpp -o "$build/messages"
"$build/messages"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/event_args.cpp -o "$build/event_args"
"$build/event_args"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/agc.cpp \
    src/game/Texture.cpp src/game/Agc.cpp -o "$build/agc"
"$build/agc"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/cooking.cpp \
    src/game/CookingData.cpp src/game/CookingSkill.cpp src/game/Ingredients.cpp \
    src/game/ItemGroups.cpp src/game/ItemData.cpp src/game/CropItem.cpp src/game/GameTime.cpp -o "$build/cooking"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/clz.cpp src/game/Clz.cpp -o "$build/clz"
"$build/clz"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude -Ilibs/ttyd/libs/dolsdk2004/include \
    tests/disc.cpp tests/files.cpp src/game/DisplayCache.cpp -x c++ libs/ttyd/libs/dolsdk2004/src/support/List.c \
    src/game/Aram.cpp src/game/File.cpp src/game/ResourceArchive.cpp src/game/Dvd.cpp \
    src/game/DecodeQueue.cpp src/game/LoadQueue.cpp src/game/Clz.cpp src/sdk/Arc.cpp -o "$build/files"
"$build/files"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/disc.cpp tests/mtx.cpp tests/map_resources.cpp tests/world.cpp \
    src/game/Aram.cpp src/game/File.cpp src/game/ResourceArchive.cpp src/game/Dvd.cpp \
    src/game/DecodeQueue.cpp src/game/LoadQueue.cpp src/game/Clz.cpp src/sdk/Arc.cpp \
    src/game/MapObject.cpp src/game/MapObjectList.cpp src/game/MapWorld.cpp src/game/MapResources.cpp \
    src/game/MapAreas.cpp src/game/MapContact.cpp src/game/MapContacts.cpp src/game/CollisionLayer.cpp \
    src/game/MapEntryList.cpp src/game/MapCollisionData.cpp src/game/Axes.cpp src/game/Directions.cpp \
    src/game/GameTime.cpp src/game/Barn.cpp src/game/Collision.cpp src/game/CollisionEdge.cpp \
    src/game/Geometry.cpp src/shared/ObjectTree.cpp -o "$build/map_resources"
"$build/map_resources"
sdk=libs/ttyd/libs/dolsdk2004
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude -ffp-contract=off \
    tests/animation.cpp tests/mtx.cpp src/game/Animation.cpp src/game/AnimationBank.cpp \
    src/game/AnimationKeys.cpp src/game/AnimationMath.cpp src/game/AnimationPose.cpp \
    src/game/AnimationSample.cpp src/sdk/Arc.cpp -x c++ "$sdk/src/mtx/quat.c" -o "$build/animation"
"$build/animation"
"${CXX:-c++}" -std=c++11 -Wall -Wextra -Werror -Iinclude -isystem "$sdk/include" -isystem "$sdk/src" \
    tests/skinning.cpp src/game/Skin.cpp -x c++ libs/doshin/src/charPipeline/skinning/SKNControl.c \
    tests/skeleton.cpp tests/model.cpp src/game/Skeleton.cpp src/game/ActorModel.cpp src/game/ModelBuild.cpp \
    src/game/Animation.cpp src/game/AnimationBank.cpp src/game/AnimationPose.cpp src/game/AnimationMath.cpp \
    src/game/AnimationKeys.cpp src/game/AnimationSample.cpp src/game/DisplayBuffers.cpp \
    tests/gpl.cpp tests/farm.cpp tests/display.cpp tests/textures.cpp tests/gd.cpp tests/disc.cpp tests/mtx.cpp \
    src/game/FarmPlots.cpp src/game/Camera.cpp src/game/Axes.cpp src/game/Directions.cpp \
    src/game/Task.cpp src/game/TaskManager.cpp src/game/TaskCallbacks.cpp src/game/TaskList.cpp \
    src/game/PackedArray.cpp src/game/PriorityMask.cpp \
    src/game/Gpl.cpp src/game/GplModifier.cpp src/game/StateConvert.cpp src/game/DisplayObject.cpp \
    src/game/DisplayCache.cpp src/game/Texture.cpp src/game/TextureCache.cpp src/game/TevSetup.cpp "$sdk/src/support/List.c" \
    src/game/Aram.cpp src/game/File.cpp src/game/ResourceArchive.cpp src/game/Dvd.cpp \
    src/game/DecodeQueue.cpp src/game/LoadQueue.cpp src/game/Clz.cpp src/sdk/Arc.cpp \
    "$sdk/src/mtx/quat.c" -o "$build/gpl"
"$build/gpl"
if [ -f orig/GYWEE9/game.iso ]; then
    if [ -f build/GYWEE9/report.json ]; then
        PYTHONPATH=. python3 tests/matching.py
    fi
    PYTHONPATH=. python3 tests/retail.py orig/GYWEE9/game.iso "$build/cooking" "$build/event_args"
    PYTHONPATH=. python3 tests/clz.py orig/GYWEE9/game.iso "$build/clz"
    PYTHONPATH=. python3 tests/map_files.py orig/GYWEE9/game.iso "$build/map_resources"
    PYTHONPATH=. python3 tests/animation.py orig/GYWEE9/game.iso "$build/animation"
    PYTHONPATH=. python3 tests/skeleton.py orig/GYWEE9/game.iso "$build/gpl"
    PYTHONPATH=. python3 tests/skin.py orig/GYWEE9/game.iso "$build/gpl"
    PYTHONPATH=. python3 tests/gpl.py orig/GYWEE9/game.iso "$build/gpl"
    PYTHONPATH=. python3 tests/spatial.py orig/GYWEE9/game.iso "$build/geometry"
    if [ -f build/GYWEE9/src/game/RucksackNavigation.o ]; then
        PYTHONPATH=. python3 tests/rucksack_navigation.py
    fi
    if [ -f build/GYWEE9/src/game/PlayerCommands.o ]; then
        PYTHONPATH=. python3 tests/player_commands.py
    fi
    if [ -f build/GYWEE9/src/game/ResidentLocations.o ]; then
        PYTHONPATH=. python3 tests/resident_locations.py
    fi
    if [ -f build/GYWEE9/src/game/ResidentMotion.o ]; then
        PYTHONPATH=. python3 tests/resident_motion.py
    fi
    if [ -f build/GYWEE9/src/game/MotionSequences.o ] && [ -f build/GYWEE9/src/game/MotionData.o ]; then
        PYTHONPATH=. python3 tests/motion_sequences.py
    fi
    if [ -f build/GYWEE9/src/game/VisibilityData.o ]; then
        PYTHONPATH=. python3 tests/visibility.py
    fi
else
    "$build/cooking"
fi
python3 -m unittest discover -s tests
