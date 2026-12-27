#include "game/Camera.h"
#include "game/CookingData.h"
#include "game/Dvd.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"
#include "game/Scene.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"

struct AnimalActors;
struct Board;
struct BoardConsole;
struct BoardSearch;
struct CropField;
struct DialogTask;
struct DigGroundManager;
struct EffectArchive;
struct EraseManager;
struct EventManager;
struct FieldManager;
struct FieldView;
struct FileUpdater;
struct FishingManager;
struct FishingSession;
struct FocusView;
struct ItemGroups;
namespace Wind { struct Manager; }
struct MapItemObjectManager;
struct MapMotion;
struct OcclusionManager;
struct OrderManager;
struct PanView;
struct ParticleManager;
struct PreloadManager;
struct RecordPlayer;
struct ResidentManager;
#ifdef AWL_HOST
struct RoomPieces;
#else
struct RoomObjects;
#endif
struct RoomView;
struct RuntimeState;
struct SaveGame;
struct ShadowManager;
struct SoundManager;
struct Task8014E150;
struct Task8017617C;
struct Text;
struct WildPlantManager;
struct WindowAtlas;

// Room modules register their instances in the main program alongside the shared managers.
DvdErrorScreen* gDvdErrorScreen;
PreloadManager* gPreloadManager;
FishingManager* gFishingManager;
DigGroundManager* gDigGroundManager;
RoomActors* roomActors;
FileUpdater* gFileUpdater;

WildPlantManager* gWildPlantManager;
MapMotion* gMapMotion;
Task8014E150* gMapSoundListener;
BoardConsole* gBoardConsole;
BoardSearch* gBoardSearch;
Board* gBoardGame;
#ifdef AWL_HOST
RoomPieces* gRoomObjects;
#else
RoomObjects* gRoomObjects;
#endif
RuntimeState* gRuntimeState;
FishingSession* gFishingSession;

AnimalActors* gAnimalActors;
EraseManager* gEraseManager;
EffectArchive* gPathDataArchive;
ParticleManager* gParticleManager;
Screen* gScreen;

EventManager* gEventManager;
ShadowManager* gShadowManager;
DialogTask* gDialogTask;
WindowAtlas* gWindowAtlas;
SaveGame* gSaveGame;
Wind::Manager* gWind;
Weather* gWeather;
RecordPlayer* gRecordPlayer;
ResidentManager* gResidentManager;
Task8017617C* gTask8017617C;
SoundManager* gSoundManager;

OrderManager* gOrderManager;
Text* gMessageBank;
MapItemObjectManager* gMapItemObjects;
FieldManager* gFieldManager;
OcclusionManager* gOcclusionManager;
CropField* gCropField;

SceneController* gSceneController;
CookingData* gCooking;

GameClock* gClock;
RoomView* gRoomView;
PanView* gPanView;
FocusView* gFocusView;
ScreenProjection* gScreenProjection;
FieldView* gFieldView;
ItemGroups* gItemGroups;

Camera* gCamera;
