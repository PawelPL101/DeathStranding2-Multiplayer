#pragma once
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include <initializer_list>

#include "detour.h"
#include "release_kind.h"

namespace ds2coop {

#ifndef DS2COOP_SEAT
#define DS2COOP_SEAT 1
#endif
constexpr int kSeat = DS2COOP_SEAT;
enum Break : long { kBreakNone, kBreakSeatGuard, kBreakSeatOff, kBreakHisSide, kBreakDisconnect, kBreakClock, kBreakTwins, kBreakTwinSound, kBreakSpot, kBreakLandInside, kBreakMenuHold, kBreakStays, kBreakBeside, kBreakTwice, kBreakSum, kBreakRoomScene, kBreakGoesHome, kBreakOwnWay, kBreakRideTaken, kBreakTabStands, kBreakMenuGear, kBreakHostFacts, kBreakFactSave, kBreakMarks, kBreakRideLikes, kBreakHostScenes, kBreakRideTwin, kBreakRoomHour, kBreakOwnScenes, kBreakMechCamps, kBreakDeadStay, kBreakBrokenKept, kBreakReinforce, kBreakShortLevel };
#ifdef DS2COOP_HIDDEN
inline volatile long g_broken = 0;
inline bool BrokenOnPurpose(Break what) { return g_broken == what; }
#else
constexpr bool BrokenOnPurpose(Break) { return false; }
#endif
inline bool g_friend_link = false;
#ifndef DS2COOP_RELEASE
#define DS2COOP_ECHO_BUILD "echo-test-73"
#endif
constexpr char kEchoBuild[] = DS2COOP_ECHO_BUILD;
constexpr char kBuiltAt[] = __DATE__ " " __TIME__;
constexpr char kBuildTag[] = "DS2COOP-BUILD:" DS2COOP_ECHO_BUILD "|" __DATE__ " " __TIME__ "|";

constexpr uint32_t kTickSlot = 0x318A3A0;
constexpr uint32_t kTickOriginal = 0x718610;
constexpr uint32_t kSaveQueue = 0x6BB130;
constexpr uint32_t kUnsaveMask = 0xB689E0;
constexpr uint32_t kAnimate = 0x27D670;
constexpr uint32_t kIsLoading = 0x709C60;
constexpr uint32_t kGameModule = 0x623E338;
constexpr uint32_t kInGameVtable = 0x318A348;
constexpr uint32_t kGameState = 0x623E4C0;
constexpr uint32_t kSubspaceMgr = 0x623EA00;
constexpr uint32_t kPlayerList = 0x623DF40;
constexpr uint32_t kPlayerEntityVtable = 0x3233158;
constexpr uint32_t kSkinnedModelVtable = 0x312F898;
constexpr uint32_t kGearPostUpdate = 0xEEF600;
constexpr uint32_t kInventoryUpdate = 0xEFE770;
constexpr uint32_t kGearUpdate = 0xEED6C0;
constexpr uint32_t kMenuCameraUpdate = 0xEEAF10;
constexpr uint64_t kCancelSavingBySystem = 1ull << 12;

struct Called { uint32_t rva; BYTE first[8]; };
constexpr uint32_t kNewGuid = 0x2070190;
constexpr uint32_t kCreateEntity = 0x169CB0;
constexpr uint32_t kInitEntity = 0x12DE50;
constexpr uint32_t kAddEntity = 0x1754B0;
constexpr uint32_t kRemoveEntity = 0x176A40;
constexpr uint32_t kShowEntity = 0x134440;
constexpr uint32_t kKeepHidden = 0x134570;
constexpr uint32_t kBuildModelSpace = 0x2680720;
constexpr uint32_t kPoseBounds = 0x2680250;
constexpr uint32_t kSwapModel = 0x130310;
constexpr uint32_t kDropSuitParts = 0xEC3A80;
constexpr uint32_t kSetModelType = 0xEC3B60;
constexpr uint32_t kTellChildren = 0xE7B550;
constexpr uint32_t kFindComponent = 0x11FFA0;
constexpr uint32_t kSetParent = 0x130900;
constexpr uint32_t kGearFlag = 0x138810;
constexpr uint32_t kCloseShadow = 0x13CE30;
constexpr uint32_t kSetWeak = 0x11D820;
constexpr Called kCalled[] = {
    {kSetWeak, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}},
    {kNewGuid, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B}},       {kCreateEntity, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},
    {kInitEntity, {0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x49, 0x8D, 0xAB}},    {kAddEntity, {0x48, 0x89, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4C}},
    {kRemoveEntity, {0x48, 0x85, 0xD2, 0x0F, 0x84, 0x05, 0x04, 0x00}},  {kShowEntity, {0x40, 0x53, 0x55, 0x48, 0x83, 0xEC, 0x38, 0x48}}, {kKeepHidden, {0x40, 0x53, 0x55, 0x48, 0x83, 0xEC, 0x38, 0x48}},
    {kBuildModelSpace, {0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57}}, {kPoseBounds, {0x40, 0x53, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00}},
    {0x44ED10, {0x48, 0x89, 0x6C, 0x24, 0x20, 0x41, 0x56, 0x48}}, {0x2ED9B0, {0x40, 0x56, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B}},
    {kSwapModel, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}},     {kDropSuitParts, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}},
    {kFindComponent, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x4C, 0x8B, 0x49}},  {kSetParent, {0x40, 0x55, 0x53, 0x57, 0x48, 0x8D, 0x6C, 0x24}},
    {kGearFlag, {0x48, 0x89, 0x6C, 0x24, 0x20, 0x56, 0x48, 0x83}},      {kCloseShadow, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74}},
    {0x103E80, {0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74}},       {0x169930, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x53, 0x56}},
    {0x148A70, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83}},       {0xB468E0, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},
    {0x33BD40, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74}},
    {0x120070, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74}},       {0x1201A0, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x81, 0x98}},
    {0x109D80, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B}},       {0xEC7010, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74}},
    {0x136E90, {0x4C, 0x8B, 0xDC, 0x55, 0x41, 0x56, 0x41, 0x57}},
    {kSetModelType, {0x80, 0xB9, 0xF8, 0x2C, 0x00, 0x00, 0x00, 0x4C}},  {kTellChildren, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},
    {0x1EC630, {0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x53, 0x10, 0x48}}, {0x1EC120, {0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x53, 0x10, 0x48}},
    {0x1EC1F0, {0x89, 0x54, 0x24, 0x10, 0x48, 0x83, 0xEC, 0x38}}, {0x1EC1B0, {0x89, 0x54, 0x24, 0x10, 0x48, 0x83, 0xEC, 0x38}},
    {0x1EBF50, {0x48, 0x85, 0xC9, 0x0F, 0x84, 0x92, 0x00, 0x00}}, {0x1EC090, {0x48, 0x85, 0xC9, 0x0F, 0x84, 0x85, 0x00, 0x00}},
    {0x3478E0, {0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83}}, {0x122C10, {0x48, 0x89, 0x74, 0x24, 0x20, 0x55, 0x48, 0x8D}},
    {0x123C40, {0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83}}, {0x3BF210, {0x48, 0x85, 0xD2, 0x0F, 0x84, 0x16, 0x01, 0x00}},
    {0x3CF940, {0x48, 0x8B, 0xC4, 0x88, 0x50, 0x10, 0x56, 0x41}}, {0x2423D20, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x89}},
    {0x2421950, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89}}, {0x240DA50, {0x40, 0x53, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00}},
    {0x270FEA0, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0xC5, 0xFC}}, {0x2706C60, {0xC5, 0xFA, 0x11, 0x4C, 0x24, 0x10, 0x53, 0x48}},
    {0x24BD5A0, {0x40, 0x55, 0x53, 0x41, 0x56, 0x48, 0x8D, 0x6C}},
    {0x1E0F190, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x53, 0x41, 0x54}}, {0x246CCA0, {0x48, 0x89, 0x5C, 0x24, 0x18, 0x57, 0x48, 0x81}},
    {0x24394F0, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83}}, {0xE0D60, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08, 0x48}},
    {0x12CDF20, {0x40, 0x53, 0x56, 0x41, 0x56, 0x41, 0x57, 0x48}}, {0x20850E0, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x48}},
    {0x2085C60, {0x48, 0x8B, 0xC4, 0x48, 0x81, 0xEC, 0xC8, 0x00}}, {0x148D40, {0x48, 0x8B, 0xC4, 0x53, 0x55, 0x56, 0x57, 0x48}},
    {0x182510, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C}},
};

constexpr int kJoints = 80;
constexpr int kJointBytes = 0x30;
constexpr int kRing = 2048;
constexpr int kMaxChannels = 64;

struct PoseRecord {
    LONG64 qpc;
    float dt;
    int channels;
    BYTE transform[0x40];
    BYTE joints[kJoints * kJointBytes];
    float channel[kMaxChannels];
};

struct Stats {
    volatile LONG64 ticks, in_world_ticks, loading_ticks, saves_blocked, mask_refused, poses, pose_refused, animate_calls;
    volatile LONG64 tick_cost, record_cost, worst_frame;
    volatile LONG last_save_type, menu_sam_state, moved_joints, last_count, faults;
    volatile LONG64 bits0, bits1;
    volatile float hips_height;
    volatile LONG in_animate, overlaps;
    volatile LONG64 late_moves;
    double late_most;
    double x, y, z;
};

struct Echo {
    BYTE* base = nullptr;
    size_t size = 0;
    const char* error = "not installed";
    bool installed = false;
    NearPage page;
    Detour save_queue, unsave_mask, animate, gear_guard, gear_update_guard, inventory_guard, camera_guard, place_impact, start_impact, feed_impact;
    uint64_t tick_before = 0;
    volatile LONG off = 0;
    void* volatile sam_model = nullptr;
    bool on_title = false;
    void* sam_entity = nullptr;
    LONG64 last_tick = 0, world_since = 0, tick_poses = 0;
    volatile LONG64 stood_still = 0;
    bool frozen = false;
    volatile LONG recording = 0;
    LONG64 freq = 1;
    Stats s = {};
    volatile LONG64 ring_count = 0;
    PoseRecord ring[kRing];
};

inline Echo g_echo;
inline void StartLine();
template <class F> void LogApart(F log);
template <class F> void LogPair(F log);
inline bool g_want_apart = false;
inline bool g_apart = false;
inline bool g_two_pcs = false;
inline bool g_stays = false;
inline bool g_arriving = false;
inline PoseRecord* g_my_ring = g_echo.ring;
inline volatile LONG64* g_my_poses = &g_echo.ring_count;

void BodyTick(bool world, BYTE* sam);
void BodyAnimated(void* model);
bool IsOurBody(const void* component);
extern void* volatile g_body_model;
bool PrepareEars(NearPage& page);
bool OpenEars();
void CloseEars();
bool PrepareFx(NearPage& page);
bool PrepareHits(NearPage& page);
bool OpenHits();
void CloseHits();
void LogHits();
bool PreparePoints(NearPage& page);
bool PrepareSteps(NearPage& page);
bool PrepareFeet();
bool PrepareSolid(NearPage& page);
bool PreparePlaces(NearPage& page);
bool OpenPlaces();
void ClosePlaces();
bool PrepareHolo(NearPage& page);
bool OpenHolo();
void CloseHolo();
bool PrepareStructs(NearPage& page);
bool OpenStructs();
void CloseStructs();
void LogStructs();
void LogFigures();
void CloseFigures();
bool PrepareStones();
void LogStones();
void CheckSharpShadow();
void CheckLoader();
void CheckFiles();
void CheckSnow();
bool OpenSnow();
void CloseSnow();
bool OpenSolid();
void CloseSolid();
bool OpenPoints();
void ClosePoints();
bool OpenFx();
void CloseFx();
void PrepareSky(NearPage& page);
void OpenSky();
void OpenTitleLook();
void OpenMultiplayer();
void PrepareLeave(NearPage& page);
void OpenLeave();
void PrepareMap(NearPage& page);
void OpenMap();
void LogMap();
void PrepareMarks(NearPage& page);
void OpenMarks();
void LogMarks();
void PrepareRideLikes();
void PrepareScreen(size_t image_size);
void OpenScreen();
void PreparePictures();
void OpenLanPage();
void LogLanPage();
void LogPlayers();
bool PrepareIntro(NearPage& page);
void OpenIntro(bool play);
void IntroStep();
void LogSky();
void PrepareBuilds();
void LogBuilds();
void PrepareWear(NearPage& page);
void PrepareFresh(NearPage& page);
void OpenFresh();
void LogFresh();
void OpenWear();
void LogWear();
void PrepareOwners(NearPage& page);
void OpenOwners();
void LogOwners();
bool GuardToo(int number);
void PrepareGuard(NearPage& page);
void OpenGuard();
void LogGuard();
void PrepareCraters(NearPage& page);
void OpenCraters();
void LogCraters();
void PrepareCatchers();
void LogCatchers();
void PrepareTar();
void PreparePause(NearPage& page);
void OpenPause();
void LogPause();
void PrepareTerminals(NearPage& page);
void PrepareStoryOrders(NearPage& page);
void PrepareTaskText(NearPage& page);
void PrepareSceneSkip(NearPage& page);
void PrepareStorySteps(NearPage& page);
void OpenStorySteps();
void OpenTerminals();
void OpenStoryOrders();
void OpenTaskText();
void OpenSceneSkip();
void PrepareSceneLamps(NearPage& page);
void OpenSceneLamps();
void LogSceneLamps();
void PrepareTrains(NearPage& page);
void OpenTrains();
void LogTrains();
void LogTerminals();
void LogStoryOrders();
void LogStoryVisit();
void LogFarSeen();
void LogTar();
void PrepareMaterials(NearPage& page);
void OpenMaterials();
bool SaveAskOpen(const void* options);
bool SavePasses(uint8_t type);
inline bool g_saves_with_him = false;
const char* SavingRule();
void LogGate();
bool CopyHolds();
void LeaveHolds();
void LogSaving();
void LogCargoLook();
void PrepareLedger();
void LogLedger();
void PrepareCargoOwner(NearPage& page);
void OpenCargoOwner();
void PrepareGround();
void PrepareLost(NearPage& page);
void OpenLost();
void PrepareFound(NearPage& page);
void OpenFound();
void LogFound();
void LogGround();
void PrepareCargoGate(NearPage& page);
void OpenCargoGate();
void LogCargoGate();
void PrepareRoads();
void LogRoads();
void PrepareSame(NearPage& page);
void OpenSame();
void LogSame();
void PrepareOldRoads(NearPage& page);
void OpenOldRoads(bool two);
void LogOldRoads();
void PrepareMines(NearPage& page);
void OpenMines(bool two);
void LogMines();
bool SameAside(const BYTE* o);
bool CatapultReady();
void SameOutOfSave(BYTE* m);
void SameBackAfterSave(BYTE* m);
void SameLeaves();
void PreparePeople();
void LogPeople();
void PreparePuppets();
void LogPuppets();
void PreparePresent(NearPage& page);
void OpenPresent();
void LogPresent();
void PrepareCarried();
void LogCarried();
void PrepareLead(NearPage& page);
void OpenLead();
void LogLead();
void PrepareBts();
void LogBts();
void PrepareNames();
void PrepareEnemyLook();
void PrepareHarm(NearPage& page);
void OpenHarm();
void PrepareBodies(NearPage& page);
void OpenBodies();
void LogBodies();
void LogHarm();
void PrepareHurt(NearPage& page);
void OpenHurt();
void LogHurt();
void LogVolleys();
void PrepareNoticed(NearPage& page);
void OpenNoticed();
void PrepareScanned(NearPage& page);
void OpenScanned();
void LogScanned();
void LogNoticed();
void PrepareShipLook(NearPage& page);
void OpenShipLook();
void LogShipLook();
void PrepareShipPlace(NearPage& page);
void OpenShipPlace();
void LogShipPlace();
void PrepareLand(NearPage& page);
void OpenLand();
void LogLand();
void PrepareShipCourse(NearPage& page);
void OpenShipCourse();
void LogShipCourse();
void PrepareRope(NearPage& page);
void OpenRope();
void LogRope();
void PrepareDoors(NearPage& page);
void OpenDoors();
void LogDoors();
void RopeGoes(const char* why);
void PrepareRides(NearPage& page);
void OpenRides();
void LogRides();
void RidesTidy();
void PrepareRideLife(NearPage& page);
void OpenRideLife();
void LogRideLife();
void PrepareRideDirt();
void LogRideDirt();
void PrepareRideLead(NearPage& page);
void OpenRideLead();
void LogRideLead();
void PrepareSeats(NearPage& page);
void OpenSeats();
void LogSeats();
void PrepareRideNear(NearPage& page);
void OpenRideNear();
void LogRideNear();
void SeatTidy();
void SeatSits(void* model);
void LogNames();
void LogSteam();
void PrepareLift(NearPage& page);
void OpenLift();
void LogLift();
void PrepareJoinText();
void PrepareHands();
void LogJoinText();
void PrepareArrive();
void PrepareHappens(NearPage& page);
void OpenHappens();
void LogHappens();
void PrepareEw(NearPage& page);
void OpenEw();
void LogEw();
void PrepareHostFacts(NearPage& page);
void OpenHostFacts();
void LogHostFacts();
void PrepareHostScenes();
void LogHostScenes();
void PrepareCoffin(NearPage& page);
void OpenCoffin();
void LogCoffin();

template <class T>
inline T Rd(const void* p, size_t off) {
    T v;
    memcpy(&v, static_cast<const BYTE*>(p) + off, sizeof(T));
    return v;
}
inline BYTE* Global(uint32_t rva) { return Rd<BYTE*>(g_echo.base, rva); }
inline LONG64 g_time_ahead = 0;
inline LONG64 Now() {
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    return q.QuadPart + g_time_ahead;
}

inline LONG64 Clock() { return Now() - g_echo.stood_still; }

struct TravelCalm { bool travelled = false; LONG64 quiet = 0; };
inline TravelCalm g_calm;
inline bool CalmEnough(TravelCalm& c, LONG64 bits, bool there, LONG64 now) {
    if (bits & 1ll << 13) c.travelled = true;
    if (!there || (bits & (1ll << 13 | 1ll << 24 | 1ll << 31))) c.quiet = 0;
    else if (!c.quiet) c.quiet = now;
    return c.travelled && c.quiet && now - c.quiet > g_echo.freq / 2;
}

inline int FeatureFault(const EXCEPTION_POINTERS* x, volatile LONG* dead, const char* name);
template <class F>
inline void Guarded(volatile LONG* dead, const char* name, F f) {
    if (*dead) return;
    __try {
        f();
    } __except (FeatureFault(GetExceptionInformation(), dead, name)) {
    }
}

enum class LeavePhase { Idle, Clear, Save, Tidy, Gone };
struct LeaveSave {
    LeavePhase phase = LeavePhase::Idle;
    BYTE* menu = nullptr;
    DWORD thread = 0;
    LONG64 since = 0;
    bool open = false;
    bool asked = false, passed = false, saw = false;
    bool guarded = false;
    bool by_itself = false;
    void (*title)() = nullptr;
    bool failed = false, told = false;
    int top = 0;
};
inline LeaveSave g_leave;
inline void ShipSavesAt(void* system, uint64_t* how);
inline uint64_t SaveQueueHook(void* system, uint8_t type, uint8_t slot, int d, uint64_t e, uint64_t f, uint64_t g, uint64_t h, uint64_t i, uint64_t j) {
    if (ds2more::g_story_saves) return reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(g_echo.save_queue.call_original)(system, type, slot, d, e, f, g, h, i, j);
    if (g_leave.open && g_leave.top < 4 && type == 4 && !ds2more::g_story_visits) {
        g_leave.passed = true;
        ShipSavesAt(system, &e);
        return reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(g_echo.save_queue.call_original)(system, type, slot, d, e, f, g, h, i, j);
    }
    if (SavePasses(type)) {
        if (g_saves_with_him) ShipSavesAt(system, &e);
        return reinterpret_cast<uint64_t (*)(void*, uint8_t, uint8_t, int, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(g_echo.save_queue.call_original)(system, type, slot, d, e, f, g, h, i, j);
    }
    g_echo.s.last_save_type = type;
    InterlockedIncrement64(&g_echo.s.saves_blocked);
    return 0;
}
inline uint64_t* UnsaveMaskHook(void* self, uint64_t* out, const void* options) {
    uint64_t* r = reinterpret_cast<uint64_t* (*)(void*, uint64_t*, const void*)>(g_echo.unsave_mask.call_original)(self, out, options);
    if (g_leave.open && !ds2more::g_story_visits) return r;
    if (SaveAskOpen(options)) return r;
    *out |= kCancelSavingBySystem;
    InterlockedIncrement64(&g_echo.s.mask_refused);
    return r;
}

inline void Record(void* model, float dt) {
    if (InterlockedExchange(&g_echo.recording, 1)) return;
    const LONG64 t0 = Now();
    const int index = Rd<int>(model, 0x230);
    const BYTE* pose = static_cast<BYTE*>(model) + 0xD0 + static_cast<ptrdiff_t>(index) * 0xB0;
    const BYTE *begin = nullptr, *end = nullptr;
    if (index == 0 || index == 1) {
        begin = Rd<const BYTE*>(pose, 0x30);
        end = Rd<const BYTE*>(pose, 0x38);
    }
    const ptrdiff_t count = begin ? (end - begin) / kJointBytes : 0;
    g_echo.s.last_count = static_cast<LONG>(count);
    if (count != kJoints) {
        InterlockedIncrement64(&g_echo.s.pose_refused);
    } else {
        const LONG64 n = *g_my_poses;
        PoseRecord& r = g_my_ring[n % kRing];
        r.qpc = t0 - g_echo.stood_still;
        r.dt = dt;
        memcpy(r.transform, static_cast<BYTE*>(g_echo.sam_entity) + 0xE8, sizeof(r.transform));
        memcpy(r.joints, begin, sizeof(r.joints));
        const float *cb = Rd<const float*>(pose, 0x98), *ce = Rd<const float*>(pose, 0xA0);
        r.channels = (cb && ce > cb && ce - cb <= kMaxChannels) ? static_cast<int>(ce - cb) : 0;
        if (r.channels) memcpy(r.channel, cb, r.channels * sizeof(float));
        if (n > 0) {
            const PoseRecord& q = g_my_ring[(n - 1) % kRing];
            LONG moved = 0;
            for (int i = 0; i < kJoints; ++i) moved += memcmp(r.joints + i * kJointBytes, q.joints + i * kJointBytes, 16) != 0;
            g_echo.s.moved_joints = moved;
        }
        g_echo.s.hips_height = Rd<float>(r.joints, 1 * kJointBytes + 0x18);
        MemoryBarrier();
        InterlockedIncrement64(g_my_poses);
        InterlockedIncrement64(&g_echo.s.poses);
    }
    InterlockedExchangeAdd64(&g_echo.s.record_cost, Now() - t0);
    InterlockedExchange(&g_echo.recording, 0);
}
inline volatile LONG g_fault_code = 0;
inline volatile LONG64 g_fault_rva = 0;
inline volatile LONG g_off_noted = 0, g_off_code = 0;
inline volatile LONG64 g_off_rva = 0;
inline thread_local bool t_in_search = false;
inline thread_local volatile LONG* t_held[8] = {};
inline thread_local int t_helds = 0;
inline volatile LONG g_locks_freed = 0;
inline void FreeHeld() {
    for (; t_helds > 0; --t_helds)
        if (t_helds <= 8 && t_held[t_helds - 1]) InterlockedExchange(t_held[t_helds - 1], 0), InterlockedIncrement(&g_locks_freed);
}
inline int NoteFault(const EXCEPTION_POINTERS* x) {
    if (!t_in_search) FreeHeld();
    g_fault_code = static_cast<LONG>(x->ExceptionRecord->ExceptionCode);
    g_fault_rva = static_cast<BYTE*>(x->ExceptionRecord->ExceptionAddress) - g_echo.base;
    return t_in_search ? EXCEPTION_CONTINUE_SEARCH : EXCEPTION_EXECUTE_HANDLER;
}
#ifndef DS2COOP_RELEASE
inline void TellSwitchedOff(void (*log)(const char*, ...)) { log("FAULT %08lX at DS2.exe+%llX. Test switched off; %s", g_off_code, g_off_rva, SaveAskOpen(nullptr) ? "nobody else was in this world, so the game goes on saving." : "saving stays blocked."); }
#else
inline void TellSwitchedOff(void (*log)(const char*, ...)) { log("FAULT %08lX at DS2.exe+%llX. Mod switched off; %s", g_off_code, g_off_rva, SaveAskOpen(nullptr) ? "nobody else was in this world, so the game goes on saving." : "saving stays blocked."); }
#endif
inline void OurFault() {
    if (!InterlockedExchange(&g_off_noted, 1)) g_off_code = g_fault_code, g_off_rva = g_fault_rva;
    g_echo.sam_model = nullptr;
    g_body_model = nullptr;
    InterlockedExchange(&g_echo.off, 1);
    InterlockedIncrement(&g_echo.s.faults);
}
inline bool PieceAnimated(BYTE* model);
inline bool GateAnimated(BYTE* model);
inline void LeadAnimated(void* model);
float SeatHurries(float dt);
void SeatHisStays(void* model);
inline void Animated(void* model, float dt) {
    reinterpret_cast<void (*)(void*, float)>(g_echo.animate.call_original)(model, model && model == g_echo.sam_model ? SeatHurries(dt) : dt);
    if (g_echo.off || !model) return;
    __try {
        if (model == g_echo.sam_model) SeatSits(model);
        if (model == g_echo.sam_model) Record(model, dt);
        else if (model == g_body_model) BodyAnimated(model);
        else if (!PieceAnimated(static_cast<BYTE*>(model)) && !GateAnimated(static_cast<BYTE*>(model))) LeadAnimated(model), SeatHisStays(model);
    } __except (NoteFault(GetExceptionInformation())) {
        OurFault();
    }
}
inline void AnimateHook(void* model, float dt) {
    InterlockedIncrement(&g_echo.s.in_animate);
    Animated(model, dt);
    InterlockedDecrement(&g_echo.s.in_animate);
}

using Handler = uint64_t (*)(void*, void*, void*, void*);
inline uint64_t GearGuardHook(void* self, void* a, void* b, void* c) {
    return IsOurBody(self) ? 0 : reinterpret_cast<Handler>(g_echo.gear_guard.call_original)(self, a, b, c);
}
inline uint64_t InventoryGuardHook(void* self, void* a, void* b, void* c) {
    return IsOurBody(self) ? 0 : reinterpret_cast<Handler>(g_echo.inventory_guard.call_original)(self, a, b, c);
}
inline uint64_t GearUpdateGuardHook(void* self, void* a, void* b, void* c) {
    return IsOurBody(self) ? 0 : reinterpret_cast<Handler>(g_echo.gear_update_guard.call_original)(self, a, b, c);
}
inline uint64_t CameraGuardHook(void* self, void* a, void* b, void* c) {
    return IsOurBody(self) ? 0 : reinterpret_cast<Handler>(g_echo.camera_guard.call_original)(self, a, b, c);
}

inline void (*g_log_now)(const char*, ...) = nullptr;
inline void Event(const char* fmt, ...);
inline int FeatureFault(const EXCEPTION_POINTERS* x, volatile LONG* dead, const char* name) {
    const int what = NoteFault(x);
    if (!InterlockedExchange(dead, 1))
        Event("FAULT %08lX at DS2.exe+%llX in: %s. %s", g_fault_code, g_fault_rva, name, t_in_search ? "Inside the game's own locked code: the game has to end here." : "Only this is switched off.");
    return what;
}
constexpr LONG64 kStandBits = 1ll << 30;
inline bool g_his_stands = false;
inline bool TimeRuns() { return !g_his_stands && !(g_echo.s.bits0 & kStandBits); }
}
#include "echo_ids.h"
#include "echo_time.h"
#include "echo_sync.h"
#include "echo_steps.h"
namespace ds2coop {

inline BYTE* LocalPlayerEntity() {
    BYTE* list = Global(kPlayerList);
    if (!list) return nullptr;
    const int n = Rd<int>(list, 0x38);
    BYTE** players = Rd<BYTE**>(list, 0x40);
    for (int i = 0; players && i < n && i < 8; ++i)
        if (players[i] && Rd<int>(players[i], 0x70) == 0) return Rd<BYTE*>(players[i], 0x48);
    return nullptr;
}
inline void FinishRecord(BYTE* sam) {
    static LONG64 done = 0;
    const LONG64 n = *g_my_poses;
    if (n == done || n == 0) return;
    done = n;
    PoseRecord& r = g_my_ring[(n - 1) % kRing];
    double far2 = 0;
    for (int i = 0; i < 3; ++i) {
        const double d = Rd<double>(sam, 0xE8 + i * 8) - Rd<double>(r.transform, i * 8);
        far2 += d * d;
    }
    if (far2 > 1e-8 && far2 < 4.0) InterlockedIncrement64(&g_echo.s.late_moves);
    if (far2 < 4.0 && far2 > g_echo.s.late_most * g_echo.s.late_most) g_echo.s.late_most = sqrt(far2);
    memcpy(r.transform, sam + 0xE8, sizeof(r.transform));
    if (!g_apart) WalkPath(r.transform, r.qpc);
}
inline void Tick(void* state) {
    const LONG64 t0 = Now();
    if (g_echo.last_tick && t0 - g_echo.last_tick > g_echo.s.worst_frame) g_echo.s.worst_frame = t0 - g_echo.last_tick;
    g_echo.frozen = g_echo.tick_poses == *g_my_poses;
    g_echo.tick_poses = *g_my_poses;
    if (g_echo.frozen && g_echo.last_tick && !g_apart) InterlockedExchangeAdd64(&g_echo.stood_still, t0 - g_echo.last_tick);
    g_echo.last_tick = t0;
    InterlockedIncrement64(&g_echo.s.ticks);

    g_echo.on_title = false;
    BYTE* gm = Global(kGameModule);
    BYTE* gs = Global(kGameState);
    BYTE* mgr = Global(kSubspaceMgr);
    bool world = false;
    if (gm && gs && Rd<void*>(gm, 0x490) == state && Rd<BYTE*>(state, 0) == g_echo.base + kInGameVtable) {
        g_echo.s.bits0 = Rd<LONG64>(gs, 0x160);
        SyncScale(Rd<float>(gm, 0x1D8), !(g_echo.s.bits0 & kStandBits), Now());
        g_echo.s.bits1 = Rd<LONG64>(gs, 0x168);
        const bool on_title = (g_echo.s.bits1 >> 3) & 1;
        if (reinterpret_cast<bool (*)(void*)>(g_echo.base + kIsLoading)(gm)) InterlockedIncrement64(&g_echo.s.loading_ticks);
        else world = !on_title, g_echo.on_title = on_title;
    }
    g_echo.s.menu_sam_state = mgr ? Rd<int>(mgr, 0x1C) : -1;

    BYTE* sam = world ? LocalPlayerEntity() : nullptr;
    BYTE* model = nullptr;
    if (sam && Rd<BYTE*>(sam, 0) == g_echo.base + kPlayerEntityVtable) {
        model = Rd<BYTE*>(sam, 0xC8);
        if (model && Rd<BYTE*>(model, 0) != g_echo.base + kSkinnedModelVtable) model = nullptr;
        g_echo.s.x = Rd<double>(sam, 0xE8);
        g_echo.s.y = Rd<double>(sam, 0xF0);
        g_echo.s.z = Rd<double>(sam, 0xF8);
    }
    const bool calm = CalmEnough(g_calm, g_echo.s.bits0, model != nullptr, t0);
    if (g_echo.on_title || (model && model == g_echo.sam_model && g_calm.quiet)) g_calm.travelled = false;
    if (model) {
        InterlockedIncrement64(&g_echo.s.in_world_ticks);
        if (!g_echo.world_since) g_echo.world_since = t0;
        if ((calm || t0 - g_echo.world_since > 10 * g_echo.freq) && g_echo.sam_model != model) {
            g_echo.sam_model = nullptr;
            g_echo.sam_entity = sam;
            MemoryBarrier();
            g_echo.sam_model = model;
            g_calm.travelled = false;
        }
    } else {
        g_echo.sam_model = nullptr;
        g_echo.world_since = 0;
    }
    if (model && sam == g_echo.sam_entity) FinishRecord(sam);
    BodyTick(world, model ? sam : nullptr);
    InterlockedExchangeAdd64(&g_echo.s.tick_cost, Now() - t0);
}
inline volatile LONG g_left_cleanly = 0;
inline void TakeHimOut();
inline void PlacesGiveBack();
inline void CourseFree();
inline int FaultOnLeaving(const EXCEPTION_POINTERS* x, LONG* code, LONG64* rva) {
    *code = static_cast<LONG>(x->ExceptionRecord->ExceptionCode);
    *rva = static_cast<BYTE*>(x->ExceptionRecord->ExceptionAddress) - g_echo.base;
    return t_in_search ? EXCEPTION_CONTINUE_SEARCH : EXCEPTION_EXECUTE_HANDLER;
}
inline void LeaveCleanly() {
    if (InterlockedExchange(&g_left_cleanly, 1)) return;
    LONG code = 0;
    LONG64 rva = 0;
    __try {
        CourseFree();
    } __except (FaultOnLeaving(GetExceptionInformation(), &code, &rva)) {
        Event("FAULT %08lX at DS2.exe+%llX while his hands were given back after the first fault", code, rva);
    }
    __try {
        TakeHimOut();
    } __except (FaultOnLeaving(GetExceptionInformation(), &code, &rva)) {
        Event("FAULT %08lX at DS2.exe+%llX while he was taken out after the first fault: a figure of him may stay where he was until the next load", code, rva);
    }
    __try {
        PlacesGiveBack();
    } __except (FaultOnLeaving(GetExceptionInformation(), &code, &rva)) {
        Event("FAULT %08lX at DS2.exe+%llX while what was made for him at my buildings was given back after the first fault", code, rva);
    }
}
inline void SeatTicks(void* state) {
    if (g_echo.off) return LeaveCleanly();
    if (g_echo.s.in_animate) InterlockedIncrement(&g_echo.s.overlaps);
    __try {
        Tick(state);
    } __except (NoteFault(GetExceptionInformation())) {
        OurFault();
    }
}
inline void TickHook(void* state) {
    reinterpret_cast<void (*)(void*)>(g_echo.base + kTickOriginal)(state);
    IntroStep();
    SeatTicks(state);
    for (int i = 2; i <= ds2more::kSeats; ++i)
        if (const auto tick = ds2more::g_table.seat[i].tick) tick(state);
}

inline bool SameBytes(uint32_t rva, const BYTE* want, size_t n) { return memcmp(g_echo.base + rva, want, n) == 0; }

inline void MoreOpens();
inline bool PrepareEcho(BYTE* base, size_t image_size) {
    Echo& e = g_echo;
    e.base = base, e.size = image_size;
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    e.freq = f.QuadPart;
    const BYTE save_bytes[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x55, 0x41, 0x54, 0x41, 0x55, 0x41};
    const BYTE mask_bytes[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B, 0x0D};
    const BYTE anim_bytes[] = {0x40, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xB0, 0x01, 0x00, 0x00, 0x48, 0x8D, 0x6C};
    const BYTE load_bytes[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x81, 0x48, 0x03, 0x00, 0x00, 0x48, 0x63, 0x89, 0x40, 0x03};
    if (!SameBytes(kSaveQueue, save_bytes, sizeof(save_bytes))) return e.error = "save function looks different", false;
    if (!SameBytes(kUnsaveMask, mask_bytes, sizeof(mask_bytes))) return e.error = "save-refuse function looks different", false;
    if (!SameBytes(kAnimate, anim_bytes, sizeof(anim_bytes))) return e.error = "animate function looks different", false;
    if (!SameBytes(kIsLoading, load_bytes, sizeof(load_bytes))) return e.error = "loading check looks different", false;
    const BYTE gear_bytes[] = {0x4C, 0x8B, 0xDC, 0x57, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xC8, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x05};
    const BYTE inv_bytes[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0xE8};
    if (!SameBytes(kGearPostUpdate, gear_bytes, sizeof(gear_bytes))) return e.error = "gear update looks different", false;
    if (!SameBytes(kInventoryUpdate, inv_bytes, sizeof(inv_bytes))) return e.error = "inventory update looks different", false;
    const BYTE gear_first_bytes[] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x83, 0xB9, 0x00, 0x03, 0x00};
    const BYTE camera_bytes[] = {0x48, 0x8B, 0xC4, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xD8, 0x01, 0x00, 0x00, 0x4C, 0x8B, 0x3D};
    if (!SameBytes(kGearUpdate, gear_first_bytes, sizeof(gear_first_bytes))) return e.error = "first gear update looks different", false;
    if (!SameBytes(kMenuCameraUpdate, camera_bytes, sizeof(camera_bytes))) return e.error = "menu camera update looks different", false;
    const BYTE place_bytes[] = {0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x4C, 0x89, 0x64, 0x24, 0x20, 0x41};
    const BYTE start_bytes[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20, 0x56, 0x57, 0x41, 0x56, 0x48, 0x81};
    const BYTE feed_bytes[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x81, 0xEC, 0xE0, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD9};
    if (!SameBytes(kPlaceImpact, place_bytes, sizeof(place_bytes)) || !SameBytes(kStartImpact, start_bytes, sizeof(start_bytes)) ||
        !SameBytes(kFeedImpact, feed_bytes, sizeof(feed_bytes)))
        return e.error = "footstep functions look different", false;
    const struct { uint32_t from, to; } contacts[] = {{kSamStepPlaced, kPlaceImpact}, {kSamHitPlaced, kPlaceImpact}, {kSamWadePlaced, kPlaceImpact}, {kSamStepStarted, kStartImpact},
                                                      {kSamHitStarted, kStartImpact}, {kSamWadeStarted, kStartImpact}, {kSamWadeFed, kFeedImpact}};
    for (auto& c : contacts)
        if (Rd<BYTE>(base, c.from - 5) != 0xE8 || static_cast<uint32_t>(c.from + Rd<int32_t>(base, c.from - 4)) != c.to) return e.error = "a footstep or splash call looks different", false;
    for (const Called& c : kCalled)
        if (!SameBytes(c.rva, c.first, 8)) return e.error = "a game function we call looks different", false;
    CheckSharpShadow();
    CheckLoader();
    CheckFiles();
    CheckSnow();
    if (kSeat == 1 && Rd<BYTE*>(base, kTickSlot) != base + kTickOriginal) return e.error = "tick slot looks different", false;
    if (!e.page.Allocate(base, image_size)) return e.error = "no memory near the game code", false;
    PrepareBuilds();
    PrepareWear(e.page);
    PrepareFresh(e.page);
    PrepareOwners(e.page);
    PrepareRoads();
    PreparePeople();
    PreparePuppets();
    PrepareNames();
    PrepareJoinText();
    PrepareHands();
    PrepareEnemyLook();
    PrepareHurt(e.page);
    PrepareScanned(e.page);
    PrepareNoticed(e.page);
    if (kSeat == 1) PrepareIntro(e.page), PrepareLeave(e.page), PrepareScreen(image_size), PreparePictures();
    PrepareLift(e.page);
    PrepareArrive();
    PrepareShipLook(e.page);
    PrepareLand(e.page);
    PrepareShipCourse(e.page);
    PrepareRope(e.page);
    PrepareDoors(e.page);
    PrepareShipPlace(e.page);
    PrepareRides(e.page);
    PrepareRideLife(e.page);
    PrepareRideDirt();
    PrepareRideLead(e.page);
    PrepareSeats(e.page), PrepareRideNear(e.page);
    PrepareGuard(e.page);
    PrepareCraters(e.page);
    PrepareMaterials(e.page);
    PrepareCargoGate(e.page);
    PrepareLedger();
    PrepareCargoOwner(e.page);
    PrepareLost(e.page);
    PrepareFound(e.page);
    PrepareGround();
    PrepareSame(e.page);
    if (kSeat == 1) PrepareOldRoads(e.page);
    if (kSeat == 1) PrepareMines(e.page);
    PrepareSky(e.page);
    PrepareHarm(e.page);
    PrepareBodies(e.page);
    PrepareMap(e.page);
    PrepareMarks(e.page);
    PrepareRideLikes();
    PreparePresent(e.page);
    PrepareCarried();
    PrepareLead(e.page);
    PrepareBts();
    PrepareCatchers();
    PrepareTar();
    PreparePause(e.page);
    PrepareTerminals(e.page);
    PrepareStoryOrders(e.page);
    PrepareTaskText(e.page);
    PrepareSceneSkip(e.page);
    PrepareStorySteps(e.page);
    PrepareSceneLamps(e.page);
    PrepareTrains(e.page);
    PrepareEw(e.page);
    PrepareCoffin(e.page);
    PrepareHostFacts(e.page);
    PrepareHostScenes();
    PrepareHappens(e.page);
    if (!e.save_queue.Prepare(e.page, base + kSaveQueue, reinterpret_cast<const void*>(&SaveQueueHook), 5) ||
        !e.unsave_mask.Prepare(e.page, base + kUnsaveMask, reinterpret_cast<const void*>(&UnsaveMaskHook), 6) ||
        !e.animate.Prepare(e.page, base + kAnimate, reinterpret_cast<const void*>(&AnimateHook), 6) ||
        !e.gear_guard.Prepare(e.page, base + kGearPostUpdate, reinterpret_cast<const void*>(&GearGuardHook), 6) ||
        !e.inventory_guard.Prepare(e.page, base + kInventoryUpdate, reinterpret_cast<const void*>(&InventoryGuardHook), 6) ||
        !e.gear_update_guard.Prepare(e.page, base + kGearUpdate, reinterpret_cast<const void*>(&GearUpdateGuardHook), 5) ||
        !e.camera_guard.Prepare(e.page, base + kMenuCameraUpdate, reinterpret_cast<const void*>(&CameraGuardHook), 6) ||
        !e.place_impact.Prepare(e.page, base + kPlaceImpact, reinterpret_cast<const void*>(&PlaceImpactHook), 5) ||
        !e.start_impact.Prepare(e.page, base + kStartImpact, reinterpret_cast<const void*>(&StartImpactHook), 5) ||
        !e.feed_impact.Prepare(e.page, base + kFeedImpact, reinterpret_cast<const void*>(&FeedImpactHook), 5) || !PrepareEars(e.page) || !PrepareFx(e.page) || !PrepareHits(e.page) || !PreparePoints(e.page) || !PrepareSteps(e.page) || !PrepareFeet() || !PrepareSolid(e.page) || !PreparePlaces(e.page) || !PrepareHolo(e.page) || !PrepareStructs(e.page) || !PrepareStones() || !e.page.Seal())
        return e.error = "could not prepare the hooks", false;
    e.tick_before = Rd<uint64_t>(base, kTickSlot);
    if (g_want_apart) StartLine();
    e.error = "prepared";
    return true;
}
inline bool OpenEcho(BYTE* base) {
    Echo& e = g_echo;
    MoreOpens();
    if ((kSeat > 1 || (e.save_queue.Enable() && e.unsave_mask.Enable())) && e.gear_guard.Enable() && e.inventory_guard.Enable() && e.gear_update_guard.Enable() && e.camera_guard.Enable() && e.animate.Enable() && e.place_impact.Enable() &&
        e.start_impact.Enable() && e.feed_impact.Enable() && OpenEars() && OpenFx() && OpenHits() && OpenPoints() && OpenSteps() && OpenSolid() && OpenPlaces() && OpenHolo() && OpenStructs() && OpenSnow() &&
        (kSeat > 1 || Write8(base + kTickSlot, reinterpret_cast<uint64_t>(&TickHook)))) {
        OpenSky();
        OpenMap();
        OpenMarks();
        OpenHurt();
        OpenHappens();
        OpenEw();
        OpenCoffin();
        OpenHostFacts();
        OpenWear();
        OpenFresh();
        OpenOwners();
        OpenNoticed();
        OpenScanned();
        OpenGuard();
        OpenMaterials();
        OpenCraters();
        OpenCargoGate();
        OpenCargoOwner();
        OpenLost();
        OpenFound();
        OpenSame();
        if (kSeat == 1) OpenOldRoads(g_want_apart), OpenMines(g_want_apart);
        if (kSeat == 1) OpenTitleLook();
#ifndef DS2COOP_HIDDEN
        if (kSeat == 1) OpenIntro(g_want_apart);
#endif
        if (kSeat == 1 && g_want_apart) OpenMultiplayer(), OpenLeave(), OpenScreen(), OpenLanPage();
        OpenHarm();
        OpenBodies();
        OpenShipLook();
        OpenShipPlace();
        OpenLand();
        OpenShipCourse();
        OpenLift();
        OpenPresent();
        OpenLead();
        OpenRope();
        OpenDoors();
        OpenRides();
        OpenRideLife();
        OpenRideLead();
        OpenPause();
        OpenTerminals();
        OpenStoryOrders();
        OpenTaskText();
        OpenSceneSkip();
        OpenStorySteps();
        OpenSceneLamps();
        OpenTrains();
        OpenSeats(), OpenRideNear();
        e.error = "none";
        return e.installed = true;
    }
    CloseSnow();
    CloseStructs();
    CloseHolo();
    ClosePlaces();
    CloseSolid();
    CloseSteps();
    ClosePoints();
    CloseHits();
    CloseFx();
    CloseEars();
    e.feed_impact.Disable();
    e.start_impact.Disable();
    e.place_impact.Disable();
    e.animate.Disable();
    e.camera_guard.Disable();
    e.gear_update_guard.Disable();
    e.inventory_guard.Disable();
    e.gear_guard.Disable();
    e.unsave_mask.Disable();
    e.save_queue.Disable();
    return e.error = "could not write a hook", false;
}
inline bool InstallEcho(BYTE* base, size_t image_size) { return PrepareEcho(base, image_size) && OpenEcho(base); }

}
#include "echo_body.h"
#include "more_saves.h"
#include "log_level.h"
namespace ds2coop {

template <class LogFn>
inline void EchoLogLoop(LogFn log) {
    Echo& e = g_echo;
    g_log_now = log;
#ifndef DS2COOP_RELEASE
    log("%s (built %s): hooks %s (%s). Without a coop.txt, or with one that says alone, nothing is added to the world until F5; with one that says host or join the other PC's Sam comes by himself. %s [%s]",
#else
    log("%s (built %s): hooks %s (%s). %s [%s]",
#endif
        kEchoBuild, kBuiltAt, e.installed ? "installed" : "NOT installed", e.error, SavingRule(), kBuildTag);
    if (!e.installed) return;
    const double ms = 1000.0 / static_cast<double>(e.freq);
    LONG64 last_ticks = 0, last_poses = 0, last_blocked = 0, last_refused = 0, last_time = Now(), last_cost = 0, last_rec = 0;
    LONG last_faults = 0;
    bool was_recording = false;
    for (int round = 0;; ++round) {
        for (int i = 0; i < 10; ++i) {
            Sleep(500);
            const LONG64 b = e.s.saves_blocked, r = e.s.mask_refused;
            if (b != last_blocked) log("SAVE BLOCKED at the save function (type %ld), total %lld", e.s.last_save_type, b), last_blocked = b;
            if (last_refused == 0 && r) log("first time the game asked whether it may save: answered no"), last_refused = r;
            if (e.s.faults != last_faults) TellSwitchedOff(log), last_faults = e.s.faults;
            const bool rec = e.sam_model != nullptr;
            if (rec != was_recording) log(rec ? "recording Sam's pose: start" : "recording Sam's pose: stop"), was_recording = rec;
        }
#if !defined(DS2COOP_HIDDEN) && !defined(DS2COOP_RELEASE)
        if (round % 12) continue;
#endif
        if (kSeat > 1 && !g_pair.open) continue;
        const LONG64 now = Now(), t = e.s.ticks, p = e.s.poses, tc = e.s.tick_cost, rc = e.s.record_cost;
        const double secs = (now - last_time) * ms / 1000.0;
        const LONG64 dt = t - last_ticks, dp = p - last_poses;
#ifdef DS2COOP_RELEASE
        LogMinute(g_log_clock, log, now, t, e.s.worst_frame);
#endif
        log("fps %.1f worst %.1f ms | ticks %lld | menu Sam %ld | bits %llX %llX | no-save answers %lld | Sam %.1f %.1f %.1f | poses/s %.1f "
            "joints %ld moved %ld hips %.3f refused %lld | cost/frame %.4f ms tick %.4f ms pose",
            dt / secs, InterlockedExchange64(&e.s.worst_frame, 0) * ms, t, e.s.menu_sam_state, e.s.bits0, e.s.bits1, e.s.mask_refused, e.s.x,
            e.s.y, e.s.z, dp / secs, e.s.last_count, e.s.moved_joints, e.s.hips_height, e.s.pose_refused,
            dt ? (tc - last_cost) * ms / dt : 0.0, dp ? (rc - last_rec) * ms / dp : 0.0);
        if (BYTE* b = g_body.entity)
            __try {
                const Frame* f = g_items.frames ? &g_items.ring[(g_items.frames - 1) % kFrames] : nullptr;
                log("echo Sam: at %.1f %.1f %.1f, %s, %s, %.2f s behind me, fade %.2f, changes %d | animated %lld posed %lld | flags %llX | late places %lld, most %.3f m",
                    Rd<double>(b, 0xE8), Rd<double>(b, 0xF0), Rd<double>(b, 0xF8), g_show.mode == kPartner ? "his own place" : g_show.mode == kBehind ? "behind me" : g_show.mode == kBeside ? "beside me" : "in my footsteps",
                    g_show.on_track ? "on my track" : "live", static_cast<double>(g_show.live - g_show.event) / static_cast<double>(e.freq), g_show.w, g_show.switches, g_body.animated,
                    g_body.posed, Rd<LONG64>(b, 0x98), g_echo.s.late_moves, g_echo.s.late_most);
                log("items: live %ld made %d, before their moment %d, kept until the next one was there %d (%d fade with him) failed %d no room %d looks %d, without id %ld, not on this PC %ld | recorded %lld frames, last %d items %d joints %d faces %d layers | parts switched %d, lists that differ %d | "
                    "layers %d (models without id %ld) | face values %d, busy %d | drawing marks set %d",
                    g_items.live, g_items.made, g_items.ahead, g_items.bridged, g_items.fades, g_items.failed, g_items.dropped, g_items.look_sets, g_items.piece_nameless, g_items.unknown, g_items.frames, f ? f->items : 0, f ? f->joints : 0, f ? f->faces : 0,
                    f ? f->layers : 0, g_items.part_changes, g_items.other_parts, g_items.layers_seen, g_items.layer_nameless, g_items.face_count, g_items.foreign_face, g_items.marks);
                log("ground: steps %ld splashes %ld wading %ld noted (thread %ld, dropped %ld) | played %ld %ld %ld, no effect %ld (mine: %ld steps, %ld splashes), not copied %ld, numbers %d (of a kind the game does not read: %ld left out, first kind %d), skipped %ld, materials without id %ld, not on this PC %ld (of those played a step late %ld, the rest lost) | boots %u/%u sharp shadow set again %d, in the list %d times%s",
                    g_steps.taken[kStep], g_steps.splashes, g_steps.wades, g_steps.thread, g_steps.dropped, g_steps.played, g_steps.splashed, g_steps.waded,
                    g_steps.nothing, g_steps.silent[kStep], g_steps.silent[kSplash], g_steps.more, g_steps.names, g_steps.odd_numbers, g_steps.odd_kind, g_steps.skipped, g_steps.nameless, g_steps.unknown, g_steps.came_late, g_body.boots.state ? g_body.boots.state[1] : 0, g_body.boots.state ? g_body.boots.state[2] : 0, g_body.shadow_resets, g_sharp.listings, g_sharp.dead ? " OFF" : "");
                log("his sounds: kept %ld (no room %ld), played %d, not on this PC %d, grunts %d (left out up close %d), loops %d (%d now, no room %d, ended unsaid %d), too many %d, too far %d, faded %ld, counted apart %ld, %.0f m away, resting breaths left out %ld, state %d, refused by name %d, too late %d, lasting: out of range %d times, hushed %d times, at a place of their own %d, followed: no place %ld, not his look %ld, from his contacts %ld, stops kept for later: lost %d | dirt: copies %d waiting %d added %d | move effects: noted %ld (no room %ld) "
                    "played %d (%d now), without id %ld, not on this PC %d | body numbers set %d",
                    g_voices.kept, g_voices.full, g_voices.played, g_voices.unknown, g_voices.grunts, g_voices.close, g_voices.loops, g_voices.running, g_voices.waited, g_voices.reused, g_voices.capped, g_voices.far_off, g_voices.faded, g_voices.shared, g_voices.away, g_ears.asleep, g_ears.state, g_voices.refused, g_voices.late, g_voices.left_range, g_voices.hushed, g_voices.own_place, g_voices.his_full, g_voices.odd, g_ears.contact_sounds, g_voices.pending_lost, g_paint.copies, g_paint.waiting, g_paint.added,
                    g_fx.noted, g_fx.full, g_fx.played, g_fx.running, g_fx.nameless, g_fx.unknown, g_body.numbers);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        if (e.s.overlaps) log("WARNING: %ld ticks started while an animation job was running", e.s.overlaps);
        log("effects: made %d, dying out %d, removed %d, running %d, refused %d, no room %d, without id %d, not on this PC %d | cleaned kinds %d%s", g_effects.made, g_effects.faded, g_effects.removed, g_effects.running,
            g_effects.refused, g_effects.no_room, g_effects.nameless, g_effects.unknown, g_effects.cleans, g_items.effects_dead ? " | OFF AFTER A FAULT" : "");
        LogMoreEffects();
        log("his body: contacts noted %ld once, %ld lasting, %ld rings, at him %ld %ld %ld%s | named points lent %ld, unknown %ld, effects on them %d (%d nobody knows), on a numbered joint %d | places compared %d, worst %.2f m, off %d",
            g_steps.taken[kOneTime], g_steps.taken[kLasting], g_steps.taken[kRipples], g_steps.given[kOneTime], g_steps.given[kLasting], g_steps.given[kRipples], g_steps.dead ? " OFF AFTER A FAULT" : g_steps.rec_dead ? " (MINE ARE NOT NOTED ANY MORE: A FAULT)" : "",
            g_points.lent, g_points.unknown, g_effects.named, g_effects.lost, g_effects.numbered, g_effects.compared, g_effects.worst, g_effects.off_place);
        log("feet: %s, rays %ld (no ground %ld), legs bent %ld steps, most %.2f m, too far %ld, %.1f us per step%s", g_feet.ray ? "asking the game for the ground" : "NO GROUND", g_feet.rays, g_feet.no_ground, g_feet.fitted, g_feet.most, g_feet.too_far,
            static_cast<double>(g_feet.cost) * 1e6 / static_cast<double>(e.freq) / static_cast<double>(e.s.in_world_ticks ? e.s.in_world_ticks : 1), g_feet.dead ? " OFF AFTER A FAULT" : "");
        {
            char trusted[160] = "";
            int used = 0, shown = 0;
            for (int l = 0; l < 128 && shown < 8; ++l)
                if (g_feet.trust[l] && used >= 0) used += _snprintf_s(trusted + used, sizeof(trusted) - used, _TRUNCATE, " %02X %+d", l, g_feet.trust[l]), ++shown;
            log("ground under feet: my soles on what the legs find %ld, on what only the body finds %ld (the legs' answer up to %.2f m lower), sunk below both %ld (deepest %.2f m) | "
                "under him the two answers differed %ld times, layer known %ld, decided by what my feet showed %ld | layers my feet showed:%s",
                g_feet.soles[0], g_feet.soles[1], g_feet.body_most, g_feet.soles[2], g_feet.sunk_most, g_feet.differ, g_feet.layer_known, g_feet.by_trust, shown ? trusted : " none yet");
        }
        log("soft collision: my steps %ld, stopped or turned aside %ld, inside him %ld, touched %ld times, nearest %.2f m, after a stop %.2f m (wanted %.2f), got through %ld times | he went around me %ld times, through me %ld%s", g_solid.steps, g_solid.held, g_solid.inside, g_solid.touches, g_solid.nearest, g_solid.held_at, g_solid.wide, g_solid.leaks, g_solid.arounds, g_solid.throughs,
            g_solid.dead ? " OFF AFTER A FAULT" : "");
        log("places: at gates counted %ld times, his own scan walls %ld, went inside %ld, where Sam is an enemy %ld%s | buildings noticed him %ld times (held open %ld)%s | terminals opened for him %ld%s (looked at: of a structure %ld times, of none %ld times)", g_places.counted, g_places.scans, g_places.inside,
            g_places.refused, g_places.gate_dead || g_places.step_dead ? " OFF AFTER A FAULT" : "", g_places.noticed, g_places.kept, g_places.building_dead ? " OFF AFTER A FAULT" : "", g_places.opened, g_places.terminal_dead ? " OFF AFTER A FAULT" : "", g_places.terminals, g_places.terminals_alone);
        log("his scan walls%s: made %ld, let go %ld (at gates only for the player %ld, heard %ld) | gates only for the player near him %ld, he in a zone %ld, zones unreadable %ld | none: on his way out %ld, from the middle zone %ld, gate quiet %ld, lifts %ld, not made %ld, no room %ld | "
            "holograms%s: asked %ld, he was nearer %ld | turned %ld, to him %ld",
            !g_places.walls_ok ? " OFF (BYTES DIFFER)" : g_places.wall_dead ? " OFF AFTER A FAULT" : "", g_places.scans, g_places.walls_let_go, g_places.walls_player_only, g_places.walls_heard, g_places.player_gates, g_places.player_gates_in, g_places.zones_unread, g_places.walls_out,
            g_places.walls_middle, g_places.walls_quiet, g_places.walls_lift, g_places.walls_failed, g_places.walls_full, !g_holo.ready ? " OFF (BYTES DIFFER)" : g_holo.dead ? " OFF AFTER A FAULT" : "",
            g_holo.asked, g_holo.his, g_holo.turned, g_holo.turned_his);
        log("places 2: shelters sprayed for him %ld, stopped %ld%s | charging lines to him %ld frames%s (buildings without id %ld) | chiral bridges on for him %ld, kept on after Sam %ld%s", g_places.sprayed,
            g_places.sprays_off, g_places.spray_dead ? " OFF AFTER A FAULT" : "", g_places.lines, g_places.line_dead ? " OFF AFTER A FAULT" : "", g_items.charger_nameless, g_places.bridged, g_places.bridge_kept,
            g_places.chiral_dead ? " OFF AFTER A FAULT" : "");
#ifndef DS2COOP_RELEASE
        LogApart(log), LogPair(log);
#else
        LogPair(log);
#endif
        LogStructs();
        LogFigures();
        LogHits();
        LogStones();
        LogSky();
        LogBuilds();
        LogWear();
        LogFresh();
        LogOwners();
        LogGuard();
        LogGate();
        LogSaving();
        LogCargoLook();
        LogLedger();
        LogCargoGate();
        LogGround();
        LogFound();
        LogRoads();
        LogSame();
        if (kSeat == 1) LogOldRoads(), LogMines();
        LogPeople();
        LogHarm();
        LogBodies();
        LogPuppets();
        LogPresent();
        LogCarried();
        LogLead();
        LogBts();
        LogCraters();
        LogCatchers();
        LogTar();
        LogPause();
        LogTerminals();
        LogStoryOrders();
        LogStoryVisit();
        LogFarSeen();
        LogSceneLamps();
        LogTrains();
        LogTwins();
#ifdef DS2COOP_HIDDEN
        LogMakers();
        LogAsked();
#endif
        LogCrowd();
        LogMurmurs();
        LogHurt();
        LogVolleys();
        LogHappens();
        LogEw();
        LogCoffin();
        LogHostFacts();
        LogHostScenes();
        LogNoticed();
        LogScanned();
        LogNames();
        LogLanPage();
        LogPlayers();
        LogSteam();
        LogLift();
        LogJoinText();
        LogMap();
        LogMarks();
        LogShipLook();
        LogShipPlace();
        LogLand();
        LogShipCourse();
        LogRope();
        LogDoors();
        LogRides();
        LogRideLife();
        LogRideDirt();
        LogRideLead();
        LogSeats(), LogRideNear();
        char first[128] = "";
        if (g_ids.where)
            _snprintf_s(first, sizeof(first), _TRUNCATE, ", first in %s at +0x%lX: %s %llX", static_cast<const char*>(g_ids.where), g_ids.where_at, g_ids.where_object ? "an object of the game whose type is at" : "into the game at", g_ids.where_points);
        log("ids: %d held now, named %ld, without an id %ld, loaded twice %ld, table full %ld | looked up %ld, not on this PC %ld | given back %ld | sent data checked %ld, ADDRESSES IN IT %ld%s",
            g_ids.count, g_ids.named, g_ids.nameless, g_ids.twins, g_ids.full, g_ids.found, g_ids.missing, g_ids.given_back, g_ids.checked, g_ids.addresses, first);
        const Loader& ld = g_load;
        log("loader: %s | from the game's table %ld, asked to load %ld, arrived %ld (slowest %.0f ms), given up %ld, wrong kind %ld, waited %ld, let go %ld, refused again %ld, no manager %ld, not in the game's files so not asked: %ld",
            ld.dead ? "OFF (FAULT OR BYTES DIFFER)" : "on", ld.from_game, ld.asked, ld.arrived, ld.slowest, ld.gave_up, ld.wrong_kind, ld.waited, ld.let_go, ld.refusing, ld.not_ready, ld.not_root);
        const Placer& pl = g_placer;
        const Files& fl = g_files;
        char nofile[48] = {}, absent[24] = {};
        if (pl.placeless) _snprintf_s(nofile, _TRUNCATE, " (first %08X, type %X)", Short(pl.first_placeless), pl.first_type);
        if (fl.absent) _snprintf_s(absent, _TRUNCATE, ", first %08X", Short(fl.first_absent));
        log("files: directory of what is loaded: %u things of %ld files%s, found at once %ld, not there yet %ld, begun anew %ld", g_dir.used, g_dir.entered, g_dir.none ? " (NO ROOM)" : "", g_dir.found, g_dir.missed, g_dir.rounds);
        log("files: places %s, in a file %ld, in no file %ld%s, passes %ld (slowest %.0f ms, most %.0f us in a frame, frames cut by time %ld) | who needs whom: %s (%u links) | "
            "held for him: own root %ld, through a file that needs it %ld (not loaded here %ld, deepest %d, search cut %ld), none %ld, too big %ld, biggest %.1f MB | "
            "asked %ld, arrived %ld (slowest %.0f ms), given up %ld, waited %ld, no room %ld, most at once %d, let go %ld | file and number give back: the same %ld, another %ld, nothing %ld%s, held file failed %ld",
            pl.dead ? "OFF (FAULT OR BYTES DIFFER)" : "on", pl.placed, pl.placeless, nofile,
            pl.passes, pl.slowest_pass, pl.most_us, pl.cut_by_time, fl.dead ? "OFF (FAULT OR BYTES DIFFER)" : fl.parents.phase == 3 ? "ready" : fl.parents.phase < 0 ? "NO MEMORY" : "being made",
            fl.parents.total, fl.own, fl.above, fl.above_unloaded, fl.deepest, fl.cut, fl.none, fl.too_big, static_cast<double>(fl.biggest) / 1048576.0, fl.asked, fl.arrived, fl.slowest,
            fl.gave_up, fl.waited, fl.no_room, fl.most, fl.let_go, fl.same, fl.another, fl.absent, absent, fl.cover_failed);
        LogSync(log);
        LogSounds(log);
        log("sync: his things by the place he told: taken %ld, no place told yet %ld, no room to wait %ld, given up while waiting %ld, places of his pushed out %ld", g_files.from_place, g_load.no_place, g_files.coming_full,
            g_files.coming_dropped, g_his_filed.pushed_out);
        const Known& kn = g_known;
        const PlacesFile& pf = g_places_file;
        log("known places: %d (seen in this session %ld, from the file %ld, forgotten %ld, made room %ld, no room %ld) | named with a known place: placed at once %ld, the place was old %ld | "
            "his things by a place of my own %ld, my own place was old %ld, asked anew by his %ld | file: %s, written %ld times%s",
            kn.count, kn.learned, kn.from_file, kn.forgotten, kn.pushed_out, kn.no_room, pl.at_once, pl.known_wrong, ld.own_place, fl.own_wrong, fl.replaced,
            pf.dead ? "OFF (FAULT)" : pf.state == 2 ? "read at the start" : pf.state == 3 ? "there but not usable, it is written anew" : pf.state == 1 ? "none yet" : "not looked for",
            pf.writes, pf.write_failed ? ", A WRITE FAILED" : "");
        const Snow& sn = g_snow;
        char owners[200] = {};
        for (int i = 0; i < kOwners && sn.owner_n[i]; ++i) {
            char one[32];
            _snprintf_s(one, _TRUNCATE, "%s%X x%lld", i ? ", " : "", sn.owner_type[i], sn.owner_n[i]);
            strncat_s(owners, one, _TRUNCATE);
        }
        log("snow: stamps %s | from animation: Sam %lld (snow %lld, tar %lld), him %lld, someone else %lld (snow %lld, tar %lld), targets seen %lX, unreadable %ld | "
            "positions: Sam %lld, him %lld, someone else %lld | someone else is: %s%s | parts %s (read %d times): Sam's body look %d parts, snow %d, tar %d (targets %X), "
            "his look is Sam's: %s | all held looks %d, parts %d, snow %d, tar %d (targets %X), not parts %d",
            sn.dead ? "OFF (FAULT OR BYTES DIFFER)" : "counted", sn.n[0][0], sn.snow[0], sn.tar[0], sn.n[0][1], sn.n[0][2], sn.snow[2], sn.tar[2], sn.flags, sn.unread,
            sn.n[1][0], sn.n[1][1], sn.n[1][2], owners[0] ? owners : "nobody", sn.more_owners ? " and more" : "", sn.parts_dead ? "OFF AFTER A FAULT" : "read", sn.censuses,
            sn.sam.parts, sn.sam.snow, sn.sam.tar, sn.sam.flags, sn.same_look < 0 ? "he is not there" : sn.same_look ? "yes" : "NO", sn.all.looks, sn.all.parts,
            sn.all.snow, sn.all.tar, sn.all.flags, sn.all.odd);
        char kinds[400] = {};
        for (int k = 1; k < kKinds; ++k) {
            char one[48];
            const Kind kk = static_cast<Kind>(k);
            if (kk == Kind::Model || kk == Kind::Art || kk == Kind::BodyVariant) _snprintf_s(one, _TRUNCATE, "%s%s fixed", k > 1 ? ", " : "", KindName(kk));
            else _snprintf_s(one, _TRUNCATE, "%s%s %X (+%ld other)", k > 1 ? ", " : "", KindName(kk), ld.kind[k].first, ld.kind[k].others);
            strncat_s(kinds, one, _TRUNCATE);
        }
        log("loader kinds: %s | census: body variants %d, loaded %d, test load %s", kinds, ld.variants, ld.variants_loaded,
            ld.test_state == 0 ? "not made" : ld.test_state == 1 ? "waiting" : ld.test_state == 2 ? "ARRIVED" : ld.test_state == 3 ? "GAVE UP" : "was loaded already");
        log("places 3: building odradek effects made for him %ld, shown %ld frames%s | wet footprints made for him %ld, failed %ld%s", g_places.odradek_on,
            g_places.odradek_frames, g_places.odradek_dead ? " OFF AFTER A FAULT" : "", g_wet.made, g_wet.failed, g_wet.dead ? " OFF (FAULT OR BYTES DIFFER)" : "");
        log("weather: dirt pictures copied %d, of another size %d, layers he lacks %d | wear, tan and sweat set %d times, parts added %d, %.1f m/s in the grass%s%s", g_paint.copies, g_paint.odd, g_paint.lone, g_wear.values,
            g_wear.added, g_wear.speed, g_wear.dead ? " | WEAR OFF AFTER A FAULT" : "", g_paint.dead ? " | DIRT OFF AFTER A FAULT" : "");
        static bool known[kContactKinds] = {};
        for (int i = 0; i < kContactKinds; ++i)
            if (const ContactKind& c = g_steps.contact[i]; c.particles && c.from && !known[i]) known[i] = true, log("contacts: particles %08lX come from the call at %lX", c.particles, c.from);
        log("sounds: noted %ld, different %d, lost %ld%s | loops started %ld stopped %ld | lights known %d, %s, not on this PC %d", g_ears.written, g_ears.count, g_ears.lost,
            g_ears.deaf ? " LISTENER OFF AFTER A FAULT" : "", g_ears.started, g_ears.stopped, g_lights.count, g_lights.no_room ? "SOME HAD NO ROOM" : "all have room", g_lights.unknown);
        static char missing[1024], told[1024];
        if (const int n = MissingOnHim(missing, sizeof(missing)); strcmp(missing, told)) strcpy_s(told, missing), log("effects: %d kinds of particles only on me so far:%s", n, missing);
        TellMissingOnHim();
        last_time = now, last_ticks = t, last_poses = p, last_cost = tc, last_rec = rc;
    }
}

}
