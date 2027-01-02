#include <nmmintrin.h>
#include <stdio.h>

#define DS2COOP_TEST_PROGRAM
#include "../src/echo_test.h"
#include "only_here.h"

using namespace ds2coop;

static int g_bad = 0;
static void Check(bool ok, const char* what) {
    static const char* const echo[] = {"without a coop.txt", "what is recorded and what he plays", "the two ends", "every moment he shows", "his items are mine", "where a thing I name", "his outfit comes",
                                       "an id that names", "what kind of thing", "while the game takes no steps", "after the line broke", "what I lost", "after the new meeting", "the log says how",
                                       "before coop.txt was read", "a coop.txt that says alone"};
    for (const char* e : echo)
        if (kIsRelease && !strncmp(what, "apart: ", 7) && !strncmp(what + 7, e, strlen(e))) {
            if (ok) ++g_bad;
            return void(printf("%s  release: not in this kind: %s\n", ok ? "FAIL" : "ok  ", what));
        }
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_bad;
}

static Detour g_d;
static int g_hits = 0;
static uint64_t TestHook(uint64_t a) {
    ++g_hits;
    return reinterpret_cast<uint64_t (*)(uint64_t)>(g_d.call_original)(a) + 1000;
}

static char g_calls[512];
static void Note(const char* c) { strcat_s(g_calls, c); }
static bool Calls(const char* want) {
    const bool same = strcmp(g_calls, want) == 0;
    if (!same) printf("      wanted [%s] got [%s]\n", want, g_calls);
    g_calls[0] = 0;
    return same;
}
alignas(16) static BYTE g_ent[0x800], g_mover[0x200], g_model[0x3E0], g_ejoints[kJoints * kJointBytes], g_res[0x40], g_sam[0x5800], g_part[0x80], g_art[0x40], g_em[0x40];
alignas(16) static BYTE g_mc_sam[0x2EB0], g_mc_echo[0x2EB0], g_table[0x10];
alignas(16) static BYTE g_boots[0x800], g_bootpart[0x100], g_sambootent[0x400], g_sambootpart[0x100], g_equip[0x400], g_equipres[0x400], g_bootres[0x40], g_imp[0x40], g_inst[0x400];
static BYTE* g_img;
static void Put(void* p, size_t off, uint64_t v) { memcpy(static_cast<BYTE*>(p) + off, &v, 8); }
static void PutD(void* p, size_t off, double v) { memcpy(static_cast<BYTE*>(p) + off, &v, 8); }
static void* FakeGuid(void* out) { return Put(out, 0, 0x1122334455667788), Put(out, 8, 0x99AABBCCDDEEFF00), Note("guid "), out; }
static BYTE* FakeCreate(void* res, const void* at, const void* guid) {
    if (res == g_bootres) return memset(g_boots, 0, sizeof(g_boots)), memcpy(g_boots + 0x10, guid, 16), g_boots[0x22F] = 1, Note("bootscreate "), g_boots;
    memset(g_ent, 0, sizeof(g_ent));
    Put(g_ent, 0, reinterpret_cast<uint64_t>(g_img + kAkukanVtable));
    memcpy(g_ent + 0x10, guid, 16);
    Put(g_ent, 0xC0, reinterpret_cast<uint64_t>(g_mover));
    Put(g_ent, 0xC8, reinterpret_cast<uint64_t>(g_model));
    Put(g_ent, 0x7D0, reinterpret_cast<uint64_t>(g_mc_echo));
    memcpy(g_ent + 0xE8, at, 0x40);
    return Note(res == g_res ? "create " : "create-WRONG "), g_ent;
}
static void FakeInit(BYTE* e, void* a, uint8_t b, uint8_t c, uint8_t d) { if (e == g_boots) return Note(!a && !b && c == 2 && d == 0xFF ? "bootsinit " : "bootsinit-WRONG ");
    Note(e == g_ent && e[0x22E] == 1 && !a && !b && c == 2 && d == 0xFF ? "init " : "init-WRONG "); }
static uint8_t FakeAdd(void*, BYTE* e, uint32_t no_collision) { if (e == g_boots) return Note(no_collision == 1 ? "bootsadd " : "bootsadd-WRONG "), uint8_t{1};
    return Note(e == g_ent && no_collision == 1 ? "add " : "add-WRONG "), uint8_t{1}; }
static void FakeShow(BYTE* e, uint8_t v) { Note(e != g_ent ? "show-WRONG " : v == 1 ? "show " : "hide "); }
static void FakeDrop(BYTE* mc) { Note(mc == g_mc_echo ? "drop " : "drop-WRONG "); }
static void FakeType(BYTE* mc, uint8_t t) { Note(mc == g_mc_echo && t == 3 && g_ent[0x7C8] == 3 ? "type " : "type-WRONG "); }
static uint8_t FakeTell(BYTE* e, void* p) { return Note(e == g_ent && p && Rd<BYTE*>(g_mc_echo, 0x2E18) == g_table ? "tell " : "tell-WRONG "), uint8_t{1}; }
static void FakeRemove(void* em, BYTE* e, uint32_t a, uint32_t b) { if (e == g_boots) return Note(em == g_em && a == 0 && b == 1 ? "bootsremove " : "bootsremove-WRONG ");
    Note(em == g_em && e == g_ent && a == 0 && b == 1 ? "remove " : "remove-WRONG "); }
static void FakeWeak(WeakPtr* w, BYTE* target) {
    if (!target && !w->target) return;
    w->target = target, Note(target == g_ent + 0x20 ? "weak " : target == g_boots + 0x20 ? "bootsweak " : "weak-WRONG ");
}
static BYTE* g_capsule_of = nullptr;
static void* g_capsule = nullptr;
static void* FakeFind(BYTE* list, const BYTE* type) {
    const uint32_t t = static_cast<uint32_t>(type - g_echo.base);
    if (t == kTypeCapsule && g_capsule_of && list == g_capsule_of + 0xA0) return g_capsule;
    if (list == g_sam + 0xA0 && t == kTypeEquipment) return g_equip;
    if (list == g_sambootent + 0xA0 && t == kTypeBoots) return g_sambootpart;
    if (list == g_boots + 0xA0 && t == kTypeBoots) return g_bootpart;
    if (t == kTypeShaderValues || t == kTypeSeenFrom || t == kTypeSounds || t == kTypePaint || t == kTypeFade || t == kTypeController || t == kTypePlayerPart || t == kTypeArtParts || t == kTypeGrass || t == kTypeSoftShadow || t == kTypeStencil || t == kTypeCapsule) return nullptr;
    return Note("find-WRONG "), nullptr;
}
static void FakeParent(BYTE* child, BYTE* parent, int mode) { Note(child == g_boots && parent == g_ent && mode == 1 ? "parent " : "parent-WRONG "); }
static void FakeFlag(BYTE* e, uint8_t v) { Note(e == g_boots && v == 1 ? "flag " : "flag-WRONG "); }
static void FakeShadow(BYTE* e, uint8_t on, uint8_t children) { g_ent[0x22F] = g_boots[0x22F] = 1, Note(e == g_ent && on && children == 1 ? "shadow " : "shadow-WRONG "); }
static BYTE* g_sh_list[8];
alignas(32) static BYTE g_rep[0x180], g_actor[0x80];
static int& ShCount() { return *reinterpret_cast<int*>(g_img + kShadowCount); }
static void FakeShadowList(void*, BYTE* e) { g_sh_list[ShCount()++] = e; }
static float g_step_x = 0;
static bool g_step_ok = false, g_recording = false;
static void FakePlace(const float* pos, const float* normal, const float*, void* ground, int body, BYTE* d) {
    if (g_recording) return;
    g_step_x = pos[0];
    g_step_ok = normal[2] == 1.0f && !ground && body == -1 && Rd<uint32_t>(d, 0xA0) == 0xFFFFFFFF && Rd<uint32_t>(d, 0xA4) == 0xFF00FFFF && Rd<uint16_t>(d, 0xA8) == 0x100;
    d[0xD3] = 9;
}
alignas(16) static BYTE g_foot_mat[0x40], g_ground_mat[0x40];
static void FakeLetGo(BYTE* r) { InterlockedDecrement(reinterpret_cast<volatile LONG*>(r + 8)); }
static void* FakeStart(void* manager, const BYTE* d) {
    if (d[0xD3] != 9) return nullptr;
    const bool ok = g_step_ok && manager == g_imp && Rd<void*>(d, 0) == g_foot_mat && Rd<void*>(d, 8) == g_ground_mat && Rd<float>(d, 0x84) == 0.5f && d[0xA5] == 0x41 && !d[0xD0];
    return Note(ok ? "step " : "step-WRONG "), g_inst;
}
static void FakeMatrices(BYTE* pose, int from, int count) { Note(pose == g_model + 0xD0 && from == 0 && count == kJoints ? "matrices " : "matrices-WRONG "); }
static void FakeBounds(BYTE* pose, BYTE* a, BYTE* b) { Note(pose == g_model + 0xD0 && a == g_model + 0x328 && b == g_model + 0x300 ? "bounds " : "bounds-WRONG "); }
static void FakeSuit(BYTE* e, BYTE* art) { Note(e == g_ent && art == g_art ? "suit " : "suit-WRONG "); }
static void StandIn(uint32_t rva, const void* fn) {
    BYTE jump[14] = {0xFF, 0x25, 0, 0, 0, 0};
    memcpy(jump + 6, &fn, 8);
    DWORD old;
    VirtualProtect(g_img + rva, 14, PAGE_EXECUTE_READWRITE, &old);
    memcpy(g_img + rva, jump, 14);
    VirtualProtect(g_img + rva, 14, old, &old);
}
static void PutBack(BYTE* at, const BYTE* bytes, size_t n) {
    DWORD old;
    VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy(at, bytes, n);
    VirtualProtect(at, n, old, &old);
}
static void SetGlobal(uint32_t rva, const void* p) {
    DWORD old;
    VirtualProtect(g_img + rva, 8, PAGE_READWRITE, &old);
    Put(g_img + rva, 0, reinterpret_cast<uint64_t>(p));
}
static double MoverX() { return Rd<double>(g_mover, 0x60); }
static int g_guard_through = 0;
static uint64_t FakeHandler(void*, void*, void*, void*) { return ++g_guard_through, 7; }

#include "path_rehearsal.h"
#include "items_rehearsal.h"
#include "points_rehearsal.h"
#include "feet_rehearsal.h"
#include "solid_rehearsal.h"
#include "places_rehearsal.h"
#include "holo_rehearsal.h"
#include "structs_rehearsal.h"
#include "figures_rehearsal.h"
#include "stones_rehearsal.h"
#include "watch_rehearsal.h"
#include "load_rehearsal.h"
#include "files_rehearsal.h"
#include "filed_rehearsal.h"
#include "snow_rehearsal.h"
#include "pack_rehearsal.h"
#include "list_rehearsal.h"
#include "line_rehearsal.h"
#include "pretend_steam.h"
#include "pair_rehearsal.h"
#include "steam_calls_rehearsal.h"
#include "steam_wire_rehearsal.h"
#include "lines_rehearsal.h"
#include "streams_rehearsal.h"
#include "sky_rehearsal.h"
#include "build_rehearsal.h"
#include "kinds_rehearsal.h"
#include "standing_rehearsal.h"
#include "builds_rehearsal.h"
#include "print_rehearsal.h"
#include "ladder_rehearsal.h"
#include "people_rehearsal.h"
#include "puppets_rehearsal.h"
#include "present_rehearsal.h"
#include "lead_rehearsal.h"
#include "hurt_rehearsal.h"
#include "volley_rehearsal.h"
#include "title_rehearsal.h"
#include "names_rehearsal.h"
#include "join_rehearsal.h"
#include "enemy_rehearsal.h"
#include "noticed_rehearsal.h"
#include "magellan_rehearsal.h"
#include "ship_place_rehearsal.h"
#include "ship_land_rehearsal.h"
#include "ship_course_rehearsal.h"
#include "ship_together_rehearsal.h"
#include "intro_rehearsal.h"
#include "lan_rehearsal.h"
#include "menu_rehearsal.h"
#include "screen_rehearsal.h"
#include "steam_lobby_rehearsal.h"
#include "steam_door_rehearsal.h"
#include "saveguard_rehearsal.h"
#include "cargo_look_rehearsal.h"
#include "cargo_ledger_rehearsal.h"
#include "cargo_save_rehearsal.h"
#include "leave_rehearsal.h"
#include "savegate_rehearsal.h"
#include "savecopy_rehearsal.h"
#include "harm_rehearsal.h"
#include "lift_rehearsal.h"
#include "mapname_rehearsal.h"
#include "quakes_rehearsal.h"
#include "popup_rehearsal.h"
#include "roads_rehearsal.h"
#include "owner_rehearsal.h"
#include "grade_rehearsal.h"
#include "cargo_hands_rehearsal.h"
#include "cargo_found_rehearsal.h"
#include "cargo_mended_rehearsal.h"
#include "same_rehearsal.h"
#include "rope_rehearsal.h"
#include "doors_rehearsal.h"
#include "more_rehearsal.h"
#include "release_rehearsal.h"
#include "short_rehearsal.h"
#include "rides_rehearsal.h"
#include "ride_swap_rehearsal.h"
#include "ride_board_rehearsal.h"
#include "ride_life_rehearsal.h"
#include "ride_lend_rehearsal.h"
#include "lists_rehearsal.h"
#include "wire_rehearsal.h"
#include "cargo_outer_rehearsal.h"
#include "meet_rehearsal.h"
#include "session_rehearsal.h"

static void Rehearsal(BYTE* img) {
    g_img = img;
    static BYTE mgr[0x40], cfg[0x40];
    static BYTE* menu = static_cast<BYTE*>(VirtualAlloc(nullptr, 0xC8000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    const struct { uint32_t rva; const void* fn; } fakes[] = {
        {kFindComponent, reinterpret_cast<const void*>(&FakeFind)}, {kSetParent, reinterpret_cast<const void*>(&FakeParent)},
        {kGearFlag, reinterpret_cast<const void*>(&FakeFlag)},      {kCloseShadow, reinterpret_cast<const void*>(&FakeShadow)},
        {kNewGuid, reinterpret_cast<const void*>(&FakeGuid)},       {kCreateEntity, reinterpret_cast<const void*>(&FakeCreate)},
        {kInitEntity, reinterpret_cast<const void*>(&FakeInit)},    {kAddEntity, reinterpret_cast<const void*>(&FakeAdd)},
        {kShowEntity, reinterpret_cast<const void*>(&FakeShow)},    {kRemoveEntity, reinterpret_cast<const void*>(&FakeRemove)},
        {kSetWeak, reinterpret_cast<const void*>(&FakeWeak)},       {kBuildModelSpace, reinterpret_cast<const void*>(&FakeMatrices)},
        {kPoseBounds, reinterpret_cast<const void*>(&FakeBounds)},  {kSwapModel, reinterpret_cast<const void*>(&FakeSuit)},
        {kDropSuitParts, reinterpret_cast<const void*>(&FakeDrop)}, {kSetModelType, reinterpret_cast<const void*>(&FakeType)},
        {kTellChildren, reinterpret_cast<const void*>(&FakeTell)},  {kAddToShadowList, reinterpret_cast<const void*>(&FakeShadowList)},
        {kRelease, reinterpret_cast<const void*>(&FakeLetGo)}};
    CheckSharpShadow();
    Check(!g_sharp.dead, "sharp shadow: the game's list, its lock and what its drawing reads are where we expect them");
    for (auto& f : fakes) StandIn(f.rva, f.fn);
    DWORD rw;
    VirtualProtect(img + kShadowCount, 8, PAGE_READWRITE, &rw), VirtualProtect(img + kShadowLock, 8, PAGE_READWRITE, &rw);
    SetGlobal(kShadowList, g_sh_list), ShCount() = 0, Put(img + kShadowLock, 0, 0);
    for (int i = 0; i < 0x60; ++i) g_rep[0xA0 + i] = static_cast<BYTE>(i + 1), g_rep[0x140 + i % 0x20] = static_cast<BYTE>(0x80 + i % 0x20);
    Put(g_ent, 0x70, reinterpret_cast<uint64_t>(g_rep));
    Put(g_res, 0, reinterpret_cast<uint64_t>(img + kAkukanResourceVtable));
    Put(cfg, 0x28, reinterpret_cast<uint64_t>(g_res));
    Put(mgr, 8, reinterpret_cast<uint64_t>(cfg));
    Put(g_mover, 0, reinterpret_cast<uint64_t>(img + kFixedMoverVtable));
    Put(g_model, 0, reinterpret_cast<uint64_t>(img + kSkinnedModelVtable));
    Put(g_model, 0xD0 + 0x30, reinterpret_cast<uint64_t>(g_ejoints));
    Put(g_model, 0xD0 + 0x38, reinterpret_cast<uint64_t>(g_ejoints + sizeof(g_ejoints)));
    Put(g_part, 0, reinterpret_cast<uint64_t>(img + kArtPartsComponentVtable));
    Put(g_part, 0x30, reinterpret_cast<uint64_t>(g_art));
    Put(g_art, 0, reinterpret_cast<uint64_t>(img + kArtPartsResourceVtable));
    Put(g_sam, 0xD8, reinterpret_cast<uint64_t>(g_part));
    Put(g_sam, 0x5720, reinterpret_cast<uint64_t>(g_mc_sam));
    Put(g_mc_sam, 0, reinterpret_cast<uint64_t>(img + kModelControlVtable));
    Put(g_mc_echo, 0, reinterpret_cast<uint64_t>(img + kModelControlVtable));
    Put(g_mc_sam, 0x2E18, reinterpret_cast<uint64_t>(g_table));
    g_mc_sam[0x50] = 3, g_mc_sam[0x2E08] = 5, g_mc_sam[0x2E30] = 2;
    const float colour = 1.0f;
    memcpy(g_mc_sam + 0x2E20, &colour, 4);
    Put(g_equip, 0x30, reinterpret_cast<uint64_t>(g_equipres));
    Put(g_equip, 0xF8, reinterpret_cast<uint64_t>(g_sambootent + 0x20));
    Put(g_equipres, 0x48, reinterpret_cast<uint64_t>(g_bootres));
    for (int i = 0; i < 32; ++i) g_sambootpart[0x70 + i] = static_cast<BYTE>(i + 10);
    g_mc_sam[0x5E8] = 1, g_mc_sam[0x5F8] = 1;
    g_mc_echo[0x5E0] = 3, g_mc_echo[0x5E8] = 4;
    SetGlobal(kImpactManager, g_imp);
    const void *fake_place = reinterpret_cast<const void*>(&FakePlace), *fake_start = reinterpret_cast<const void*>(&FakeStart);
    const void *keep_place = g_echo.place_impact.call_original, *keep_start = g_echo.start_impact.call_original;
    memcpy(&g_echo.place_impact.call_original, &fake_place, 8);
    memcpy(&g_echo.start_impact.call_original, &fake_start, 8);
    void* const sam_before = g_echo.sam_entity;
    g_echo.sam_entity = g_sam;
    PutD(g_sam, 0xE8, 100.0);
    PutD(g_sam, 0xF0, 50.0);
    SetGlobal(kSubspaceMgr, mgr);
    SetGlobal(kEntityManager, g_em);
    SetGlobal(kMenuData, menu);
    g_echo.s.menu_sam_state = 2;
    g_echo.s.bits0 = 0xA00000000;

    const LONG64 now = Now(), f = g_echo.freq;
    for (int i = 0; i <= 500; ++i) {
        PoseRecord& r = g_echo.ring[i];
        memset(&r, 0, sizeof(r));
        r.qpc = now - 5 * f + i * f / 100;
        PutD(r.transform, 0, 200.0 + i * 0.01);
        const float a = i / 500.0f * 1.5f, rows[9] = {cosf(a), sinf(a), 0, -sinf(a), cosf(a), 0, 0, 0, 1};
        memcpy(r.transform + 24, rows, 36);
        float* q = reinterpret_cast<float*>(r.joints);
        for (int j = 0; j < kJoints; ++j) q[j * 12 + 3] = q[j * 12 + 8] = 1.0f;
        const float half = i / 500.0f * 0.78539816f, sign = i % 2 ? -1.0f : 1.0f;
        q[5 * 12 + 2] = sinf(half) * sign;
        q[5 * 12 + 3] = cosf(half) * sign;
    }
    g_echo.ring_count = 501;

    g_items.on = false;
    g_show.mode = kBeside;
    g_echo.sam_model = nullptr;
    g_calls[0] = 0;
    BodyStep(true, g_sam, true, false, false, false);
    Check(!g_body.entity && Calls(""), "F5 in the first 10 seconds: refused");
    g_echo.sam_model = g_sam;
    menu[0xC7250] = 1;
    BodyStep(true, g_sam, true, false, false, false);
    menu[0xC7250] = 0;
    Check(!g_body.entity && Calls(""), "F5 with the cargo menu open: refused");
    g_echo.s.bits0 |= 1ll << 6;
    BodyStep(true, g_sam, true, false, false, false);
    g_echo.s.bits0 = 0xA00000000;
    Check(!g_body.entity && Calls(""), "F5 in a cutscene: refused");

    g_echo.ring_count = 0;
    static volatile bool release = kIsRelease;
    if (release) {
        for (int i = 0; i < 300; ++i) BodyStep(true, g_sam, true, true, true, true);
        Check(!g_body.entity && !g_body.wanted && g_steps.on && g_show.mode == kBeside && Calls(""), "release: F5, F6, F7 and F9 in a calm world do nothing at all");
        return;
    }
    BodyStep(true, g_sam, true, false, false, false);
    Check(g_body.entity == g_ent && g_body.wanted && Calls("guid create weak init add hide "), "F5: made in the right order with the right values, still hidden");
    Check(MoverX() == 101.5, "he stands 1.5 m beside Sam");
    BodyStep(true, g_sam, false, false, false, false);
    BodyStep(true, g_sam, false, false, false, false);
    Check(Calls(""), "two steps later: still hidden");
    BodyStep(true, g_sam, false, false, false, false);
    Check(Calls("drop suit type tell show shadow ") && g_mc_echo[0x2E08] == 5 && g_mc_echo[0x2E30] == 2 && Rd<float>(g_mc_echo, 0x2E20) == 1.0f,
          "then dressed in the game's order, with Sam's suit, colour and hair, and shown");
    BodyStep(true, g_sam, false, false, false, false);
    BodyStep(true, g_sam, false, false, false, false);
    Check(Calls(""), "two more steps: no boots yet");
    BodyStep(true, g_sam, false, false, false, false);
    Check(Calls("guid bootscreate bootsweak bootsinit bootsadd parent flag shadow "), "then boots, in the game's order, and the shadow fix again");
    Check(!memcmp(g_bootpart + 0x70, g_sambootpart + 0x70, 32), "same boots, wear and dirt as Sam");
    {
        const uint64_t worn = Rd<uint64_t>(g_equip, 0xF8);
        Put(g_equip, 0xF8, 0);
        BYTE* recipe = nullptr;
        const bool none_worn = !SamBootsState(g_sam, &recipe) && recipe == g_bootres;
        Put(g_equip, 0xF8, worn);
        const Gear had = g_body.boots;
        const int tries = g_body.boots_tries;
        g_body.boots = Gear{}, g_body.boots_in = 0;
        KeepLook();
        const bool asked = g_body.boots_in == kBootsAfter && g_body.boots_tries == tries + 1;
        g_body.boots_in = 0, g_body.boots_tries = 3;
        KeepLook();
        const bool given_up = g_body.boots_in == 0;
        g_body.boots = had, g_body.boots_in = 0, g_body.boots_tries = tries;
        Check(none_worn && asked && given_up, "boots: the recipe is read whether or not my own Sam wears boots, and boots he puts on later are made then");
        static char calls_were[sizeof(g_calls)];
        memcpy(calls_were, g_calls, sizeof(g_calls));
        bool every_time = true;
        g_body.boots_tries = 0;
        for (int round = 0; round < 5; ++round) {
            g_body.boots = Gear{}, g_body.boots_in = 0;
            KeepLook();
            const bool asked_now = g_body.boots_in == kBootsAfter;
            g_body.boots_in = 0;
            if (asked_now) GiveBoots(g_sam);
            every_time = every_time && asked_now && g_body.boots.entity;
        }
        const bool counted_from_new = g_body.boots_tries == 0;
        g_body.boots = had, g_body.boots_in = 0, g_body.boots_tries = tries;
        memcpy(g_calls, calls_were, sizeof(g_calls));
        Check(every_time && counted_from_new, "boots: tries that ended with boots are not counted: the fifth late pair in one session is still made");
    }
    Check(g_mc_echo[0x5E0] == 2 && g_mc_echo[0x5E8] == 5 && g_mc_echo[0x5F0] == 0 && g_mc_echo[0x5F8] == 1, "bare feet hidden like on Sam, other bits untouched");
    g_sambootpart[0x71] = 72, g_mc_sam[0x5E8] = 0;
    Put(g_ent, 0x70, reinterpret_cast<uint64_t>(g_rep));
    g_ent[0x22F] = 0;
    BodyStep(true, g_sam, false, false, false, false);
    Check(g_bootpart[0x71] == 72 && g_mc_echo[0x5E8] == 4 && Calls("shadow "), "boots off: feet shown again; a sharp shadow mark that went away is set again");
    BodyStep(true, g_sam, false, false, false, false);
    Check(MoverX() == 101.5 && Calls(""), "standing: nothing else is called");
    Check(g_sharp.listed && ShCount() == 1 && g_sh_list[0] == g_sharp.entity && Rd<BYTE*>(g_sharp.entity, 0x70) == g_sharp.rep && g_sharp.listings == 1 && !g_sharp.dead &&
              !memcmp(g_sharp.rep + 0xA0, g_rep + 0xA0, 0x40) && !memcmp(g_sharp.rep + 0x140, g_rep + 0x140, 0x20),
          "sharp shadow: he is in the game's list once, as our stand-in with his own box and place");
    g_rep[0xA0] = 0x55, BodyStep(true, g_sam, false, false, false, false);
    Check(g_sharp.rep[0xA0] == 0x55 && ShCount() == 1 && g_sharp.listings == 1, "sharp shadow: his place follows him, and he is never in it twice");
    {
        const bool two_before = g_two_pcs;
        const double apart_before = g_pair.apart;
        const LONG listings_before = g_sharp.listings;
        g_two_pcs = true, g_pair.shadow_far = false, g_pair.apart = 300;
        KeepLook();
        const bool sh_out = !g_sharp.listed && ShCount() == 0;
        g_pair.apart = 18, KeepLook();
        const bool sh_not_yet = !g_sharp.listed;
        g_pair.apart = 5, KeepLook();
        const bool sh_back = g_sharp.listed && ShCount() == 1 && g_sh_list[0] == g_sharp.entity;
        BYTE keep_spot[24];
        memcpy(keep_spot, g_body.spot, 24);
        const auto stand = [&](double off) { const double x = Rd<double>(static_cast<BYTE*>(g_echo.sam_entity), 0xE8) + off; memcpy(g_body.spot, static_cast<BYTE*>(g_echo.sam_entity) + 0xE8, 24), PutD(g_body.spot, 0, x), KeepLook(); };
        g_two_pcs = false, g_pair.shadow_far = false, g_pair.apart = 300, stand(5);
        bool sh_one_pc = g_sharp.listed && ShCount() == 1;
        stand(60), sh_one_pc = sh_one_pc && !g_sharp.listed && ShCount() == 0;
        stand(18), sh_one_pc = sh_one_pc && !g_sharp.listed;
        stand(5), sh_one_pc = sh_one_pc && g_sharp.listed && ShCount() == 1;
        memcpy(g_body.spot, keep_spot, 24);
        g_two_pcs = two_before, g_pair.apart = apart_before, g_pair.shadow_far = false, g_sharp.listings = listings_before, g_calls[0] = 0;
        if (!(sh_out && sh_not_yet && sh_back && sh_one_pc)) printf("      (out %d, not yet %d, back %d, one PC %d)\n", sh_out, sh_not_yet, sh_back, sh_one_pc);
        Check(sh_out && sh_not_yet && sh_back && sh_one_pc, "sharp shadow: farther than 20 m from me he is not in the list (back under 17 m), with two PCs and with one");
    }

    g_echo.sam_entity = sam_before;

    const BYTE in[] = {0x48, 0x83, 0xEC, 0x28}, out[] = {0x48, 0x83, 0xC4, 0x28, 0xC3};
    DWORD old;
    VirtualProtect(img + 0xE8E000, 0x2000, PAGE_EXECUTE_READWRITE, &old);
    memcpy(img + kSamStepPlaced - 9, in, 4), memcpy(img + kSamStepPlaced, out, 5);
    memcpy(img + kSamStepStarted - 9, in, 4), memcpy(img + kSamStepStarted, out, 5);
    alignas(16) float at[4] = {300, 5, 1, 0}, up[4] = {0, 0, 1, 0}, ahead[4] = {1, 0, 0, 0};
    alignas(16) BYTE data[0xE0] = {};
    Put(g_foot_mat, 0, reinterpret_cast<uint64_t>(g_img + kMaterialType)), Put(g_foot_mat, 8, 1), Put(g_foot_mat, 0x10, 0xF0071), Put(g_foot_mat, 0x18, 0xF0072);
    Put(g_ground_mat, 0, reinterpret_cast<uint64_t>(g_img + kMaterialType)), Put(g_ground_mat, 8, 1), Put(g_ground_mat, 0x10, 0x6A0001), Put(g_ground_mat, 0x18, 0x6A0002);
    Put(data, 0, reinterpret_cast<uint64_t>(g_foot_mat));
    Put(data, 8, reinterpret_cast<uint64_t>(g_ground_mat));
    *reinterpret_cast<float*>(data + 0x84) = 0.5f, data[0xA5] = 0x41;
    auto sam_places = reinterpret_cast<void (*)(const float*, const float*, const float*, void*)>(img + kSamStepPlaced - 9);
    auto sam_starts = reinterpret_cast<void* (*)(void*, const BYTE*)>(img + kSamStepStarted - 9);
    g_recording = true;
    StartImpactHook(g_imp, data);
    Check(g_steps.written == 0, "another impact in the world is not taken for a step");
    const struct { const float* n; const float* d; } ud = {up, ahead};
    reinterpret_cast<void (*)(const float*, const float*, const float*, void*, int, void*)>(g_echo.place_impact.target)(at, ud.n, ud.d, nullptr, 0, nullptr);
    sam_starts(g_imp, data);
    Check(g_steps.written == 0, "a placement from somewhere else is not taken either");
    sam_places(at, ud.n, ud.d, nullptr);
    sam_starts(g_imp, data);
    Check(g_steps.written == 1 && g_steps.ring[0].pos[0] == 300 && g_steps.ring[0].ground == IdOf(g_ground_mat) && g_steps.ring[0].foot == IdOf(g_foot_mat) && !Addresses(&g_steps.ring[0], sizeof(Step)),
          "Sam's step is recorded, his foot and the ground by their ids, with no address in it");
    g_recording = false;
    g_calls[0] = 0;
    g_echo.ring_count = 501;
    double late0 = 0, late1 = 0;
    auto late = [&] { return static_cast<double>(Now() - now) / static_cast<double>(f); };
    auto timed_step = [&](bool f5, bool f6, bool f7, bool f9) {
        late0 = late();
        BodyStep(true, g_sam, f5, f6, f7, f9);
        late1 = late();
    };
    auto at_that_moment = [&](double got, double at_now, double per_second, double off) { return got > at_now + per_second * late0 - off && got < at_now + per_second * late1 + off; };
    timed_step(false, true, false, false);
    Check(g_show.mode == kFootsteps && at_that_moment(MoverX(), 202.0, 1.0, 0.05), "F6: exactly where Sam was 3 s ago");
    ForgetPath();
    for (int i = 0; i <= 500; ++i) WalkPath(g_echo.ring[i].transform, g_echo.ring[i].qpc);
    const double step_before = late0;
    timed_step(false, true, false, false);
    const double faded = (late1 - step_before) / kFadeTime;
    Check(g_show.mode == kBehind && fabs(MoverX() - 203.5) < 0.02 && g_show.w < 0.01 + faded, "F6 again: 1.5 m behind Sam on his path, and at first he shows what Sam does now");
    const float* live = reinterpret_cast<const float*>(g_body.mover + 0x60 + 24);
    const float turned = atan2f(live[1], live[0]);
    Check(turned < 1.5f + 0.01f && turned > 1.5f - 0.01f - 0.45f * static_cast<float>(faded > 1 ? 1 : faded), "...turned like Sam is now");
    for (int i = 0; i < 40; ++i) g_echo.stood_still = g_echo.stood_still - f / 100, BodyStep(true, g_sam, false, false, false, false);
    Check(g_show.on_track && g_show.w == 1 && fabs(static_cast<double>(g_show.live - g_show.track) / static_cast<double>(f) - 1.5) < 0.03, "a moment later he shows how Sam walked at that very spot (1.5 s ago)");
    Check(fabsf(atan2f(live[1], live[0]) - 0.7f * 1.5f) < 0.02f && fabs(MoverX() - 203.5) < 0.02, "...turned like Sam was there");
    const double stays = MoverX();
    g_echo.s.bits0 = 0xA00000000 | (1ll << 30);
    BodyStep(true, g_sam, true, true, true, true);
    Check(g_body.entity && MoverX() == stays && g_show.mode == kBehind && Calls(""), "paused: he stays with everything on, and no key does anything");
    g_echo.s.bits0 = 0xA00000000;
    g_echo.stood_still = 0, g_body.last = 0;
    timed_step(false, true, false, false);
    Check(g_show.mode == kBeside && at_that_moment(MoverX(), 203.5, 1.0, 0.05), "F6 again: 1.5 m beside that");
    const float* turn = reinterpret_cast<const float*>(g_body.mover + 0x60 + 24);
    const float now_a = atan2f(turn[1], turn[0]);
    Check(at_that_moment(now_a, 0.4 * 1.5, 0.3, 0.01) && fabsf(turn[0] * turn[0] + turn[1] * turn[1] - 1) < 1e-5f && fabsf(turn[0] * turn[3] + turn[1] * turn[4]) < 1e-5f && fabsf(turn[8] - 1) < 1e-5f,
          "he is turned like Sam 3 s ago, with a clean rotation");
    Check(Calls(""), "a step Sam made just now is not played yet");
    const LONG64 due = g_show.event;
    g_steps.ring[0].qpc = due;
    BodyStep(true, g_sam, false, false, false, false);
    Check(Calls("step ") && fabsf(g_step_x - 301.5f) < 0.02f && g_inst[2] == 1 && g_inst[3] == 1 && g_inst[0x241] == 1 && g_steps.written == 1, "3 s later it is played beside him, once, and not recorded again");
    BodyStep(true, g_sam, false, false, false, false);
    Check(Calls(""), "...and only once");
    g_steps.ring[1] = g_steps.ring[0], g_steps.ring[1].qpc = g_show.event, g_steps.ring[1].played = false, g_steps.ring[1].ground.lo ^= 1, g_steps.written = 2;
    const LONG unknown = g_steps.unknown;
    BodyStep(true, g_sam, false, false, false, false);
    BodyStep(true, g_sam, false, false, false, false);
    Check(Calls("") && !g_steps.ring[1].played && g_steps.unknown == unknown + 1,
          "a step on ground this PC does not have is not played and counted once; it stays to be tried again while its moment lasts (extras_rehearsal.h: it is played when the ground comes)");
    g_steps.ring[1].played = true;
    g_steps.ring[1] = g_steps.ring[0], g_steps.ring[1].qpc = g_show.event, g_steps.ring[1].played = false, g_steps.written = 2;
    BodyStep(true, g_sam, false, false, false, true);
    Check(Calls("") && g_steps.ring[1].played, "F9: footsteps off");
    BodyStep(true, g_sam, false, false, false, true);
    BodyStep(true, g_sam, false, false, true, false);
    BodyAnimated(g_model);
    Check(Calls("") && g_body.posed == 0, "F7: moves are not copied");
    timed_step(false, false, true, false);
    BodyAnimated(g_model);
    late1 = late();
    const float* q5 = reinterpret_cast<const float*>(g_ejoints) + 5 * 12;
    const float len = q5[0] * q5[0] + q5[1] * q5[1] + q5[2] * q5[2] + q5[3] * q5[3];
    const double want_from = sin((2.0 + late0) / 5.0 * 0.78539816), want_to = sin((2.0 + late1) / 5.0 * 0.78539816);
    Check(Calls("matrices ") && fabsf(q5[2]) > want_from - 0.005 && fabsf(q5[2]) < want_to + 0.005 && fabsf(len - 1) < 1e-5f && q5[8] == 1.0f, "F7 again: the joints are Sam's of 3 s ago");
    *reinterpret_cast<int*>(g_model + 0x358) = 1;
    BodyAnimated(g_model);
    Check(Calls("matrices bounds "), "bounds are refreshed when the game wants them");

    static BYTE ours[0x80], other[0x80];
    Put(ours, 0x48, reinterpret_cast<uint64_t>(g_ent));
    Put(other, 0x48, reinterpret_cast<uint64_t>(g_sam));
    const void* fake_handler = reinterpret_cast<const void*>(&FakeHandler);
    const void *keep_gear = g_echo.gear_guard.call_original, *keep_inv = g_echo.inventory_guard.call_original;
    memcpy(&g_echo.gear_guard.call_original, &fake_handler, 8);
    memcpy(&g_echo.inventory_guard.call_original, &g_echo.gear_guard.call_original, 8);
    GearGuardHook(ours, nullptr, nullptr, nullptr);
    InventoryGuardHook(ours, nullptr, nullptr, nullptr);
    const int for_ours = g_guard_through;
    const bool passes = GearGuardHook(other, nullptr, nullptr, nullptr) == 7 && InventoryGuardHook(other, nullptr, nullptr, nullptr) == 7;
    Check(for_ours == 0 && passes && g_guard_through == 2, "guards stop his gear updates and let Sam's through");

    g_sh_list[ShCount()++] = g_actor;
    menu[0xC7250] = 1;
    BodyStep(true, g_sam, false, false, false, false);
    menu[0xC7250] = 0;
    Check(!g_body.entity && !g_body_model && Calls("bootsremove remove "), "cargo menu opens: boots and body are removed at once");
    Check(!g_sharp.listed && ShCount() == 1 && g_sh_list[0] == g_actor, "sharp shadow: he leaves the list with his body, and nobody else is taken out");
    ShCount() = 0;
    g_body.weak.target = nullptr;
    for (int i = 0; i < 100; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && Calls(""), "while only his boots are still there: he does not come back");
    g_body.boots.weak.target = nullptr, g_body.weak.target = g_ent + 0x20;
    for (int i = 0; i < 100; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && Calls(""), "while the last one is still leaving: he does not come back");
    g_body.weak.target = nullptr;
    menu[0xC7250] = 1;
    for (int i = 0; i < 100; ++i) BodyStep(true, g_sam, false, false, false, false);
    menu[0xC7250] = 0;
    Check(!g_body.entity && Calls(""), "while the menu is open: he does not come back");
    for (int i = 0; i < kCalmSteps; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && Calls(""), "menu closed: not at once");
    BodyStep(true, g_sam, false, false, false, false);
    Check(g_body.entity == g_ent && g_body.wanted && Calls("guid create weak init add hide "), "...but half a second later, by himself");
    for (int i = 0; i < 3; ++i) BodyStep(true, g_sam, false, false, false, false);
    g_calls[0] = 0;
    Put(g_mc_sam, 0x2E18, reinterpret_cast<uint64_t>(g_table + 8));
    BodyStep(true, g_sam, false, false, false, false);
    Put(g_mc_sam, 0x2E18, reinterpret_cast<uint64_t>(g_table));
    Check(!g_body.entity && Calls("remove "), "Sam changes his suit: removed before anything points at freed data");
    g_body.weak.target = nullptr;
    for (int i = 0; i <= kCalmSteps; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(g_body.entity == g_ent, "and back by himself in the new suit");
    g_calls[0] = 0;
    BodyStep(true, g_sam, true, false, false, false);
    g_body.weak.target = nullptr;
    Check(!g_body.entity && Calls("remove "), "F5 again: removed");
    for (int i = 0; i < 200; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && Calls(""), "...and he stays away");
    {
        static BYTE held_suit[0x20];
        const int two_users = 2;
        memcpy(held_suit + 8, &two_users, 4);
        g_body.entity = g_ent, g_body.weak.target = g_body.boots.weak.target = nullptr;
        g_body.held[0] = held_suit, g_body.helds = 1;
        RemoveBody("a test: the game was first");
        if (!(!g_body.entity && !g_body.leaving && !g_body.helds && Rd<int>(held_suit, 8) == 1)) printf("      (entity %d, leaving %d, helds %d, users %d)\n", g_body.entity != nullptr, g_body.leaving, g_body.helds, Rd<int>(held_suit, 8));
        Check(!g_body.entity && !g_body.leaving && !g_body.helds && Rd<int>(held_suit, 8) == 1, "the game destroyed him first: what his outfit was held with is given back at once");
        g_body.helds = 0, g_calls[0] = 0;
    }

    const struct { bool world; bool sam; LONG64 bits; LONG state; const char* what; } ends[] = {
        {false, true, 0xA00000000, 2, "loading: removed"},
        {true, false, 0xA00000000, 2, "Sam gone: removed"},
        {true, true, 0xA00000000 | (1ll << 13), 2, "fast travel: removed"},
        {true, true, 0xA00000000, 1, "menu Sam manager changes: removed"}};
    for (auto& x : ends) {
        g_echo.s.bits0 = 0xA00000000, g_echo.s.menu_sam_state = 2, g_body.wanted = false;
        BodyStep(true, g_sam, true, false, false, false);
        g_calls[0] = 0;
        g_echo.s.bits0 = x.bits, g_echo.s.menu_sam_state = x.state;
        BodyStep(x.world, x.sam ? g_sam : nullptr, false, false, false, false);
        Check(!g_body.entity && Calls("remove "), x.what);
        g_body.weak.target = nullptr;
    }
    g_echo.s.bits0 = 0xA00000000, g_echo.s.menu_sam_state = 2, g_body.wanted = false;
    BodyStep(true, g_sam, true, false, false, false);
    for (int i = 0; i < 10; ++i) BodyStep(true, g_sam, false, false, false, false);
    g_calls[0] = 0;
    g_echo.s.bits0 = 0x200000001, g_echo.s.menu_sam_state = 5;
    for (int i = 0; i < 300; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(g_body.entity == g_ent && Calls(""), "facility terminal: the game's menu Sam shows up, he stays");
    g_echo.s.menu_sam_state = 2;
    BodyStep(true, g_sam, false, false, false, false);
    Check(g_body.entity == g_ent && !KeepsHisGear(), "facility terminal: and goes on when it is over");
    g_echo.s.bits0 = 0x200000001 | (1ll << 3), g_echo.s.menu_sam_state = 5, g_calls[0] = 0;
    BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && Calls("bootsremove remove "), "private room from there: removed as before");
    g_body.weak.target = g_body.boots.weak.target = nullptr;
    g_echo.s.bits0 = 0xA00000000, g_echo.s.menu_sam_state = 2, g_body.wanted = false;
    BodyStep(true, g_sam, true, false, false, false);
    g_calls[0] = 0;
    g_body.weak.target = nullptr;
    NoticeGone();
    const bool noticed = !g_body.entity && Calls("");
    BodyStep(true, g_sam, false, false, false, false);
    Check(noticed && !g_body.entity && Calls(""), "the game removed him itself: it is noticed before anything of the step uses him, and we only forget him");
    {
        g_body.wanted = false;
        g_body.boots_tries = 3;
        BodyStep(true, g_sam, true, false, false, false);
        const bool boots_count_new = g_body.boots_tries == 0;
        for (int i = 0; i < 7; ++i) BodyStep(true, g_sam, false, false, false, false);
        const bool there = g_body.entity == g_ent;
        g_calls[0] = 0;
        InterlockedExchange(&g_echo.off, 1);
        LeaveCleanly(), LeaveCleanly();
        const bool taken = !g_body.entity && Calls("bootsremove remove ");
        InterlockedExchange(&g_echo.off, 0), InterlockedExchange(&g_left_cleanly, 0);
        g_body.weak.target = g_body.boots.weak.target = nullptr;
        BodyStep(true, g_sam, false, false, false, false);
        Check(there && taken && !g_body.leaving, "a fault of the mod's own: when it switches itself off the other Sam is taken out of the world, once");
        Check(boots_count_new, "boots: a body made anew counts its late tries from the start");
        g_calls[0] = 0;
    }
    {
        void (*const log_was)(const char*, ...) = g_log_now;
        g_pr_lines = 0, g_log_now = PrHear;
        BYTE* const entity_was = g_body.entity;
        const auto target_was = g_body.weak.target;
        const bool listed_was = g_sharp.listed;
        g_sharp.listed = false;
        g_body.entity = reinterpret_cast<BYTE*>(0x1000), g_body.weak.target = g_body.entity + 0x20;
        g_fault_code = static_cast<LONG>(0xC0000094), g_fault_rva = 0x777;
        InterlockedExchange(&g_echo.off, 1), InterlockedExchange(&g_left_cleanly, 0);
        LeaveCleanly();
        const bool first_kept = g_fault_code == static_cast<LONG>(0xC0000094) && g_fault_rva == 0x777;
        const bool second_told = PrSaid("FAULT C0000005 at DS2.exe+") == 1 && PrSaid("while he was taken out after the first fault") == 1;
        const LONG heard_lines = g_pr_lines;
        g_body.entity = entity_was, g_body.weak.target = target_was, g_sharp.listed = listed_was;
        InterlockedExchange(&g_echo.off, 0), InterlockedExchange(&g_left_cleanly, 0);
        g_fault_code = 0, g_fault_rva = 0;
        g_log_now = log_was, g_pr_lines = 0;
        if (!(first_kept && second_told)) {
            printf("      (first kept %d, second told %d; %ld lines heard)\n", first_kept, second_told, heard_lines);
            for (int i = 0; i < heard_lines && i < 6; ++i) printf("      heard: %s\n", g_pr_said[i]);
        }
        Check(first_kept && second_told, "a fault of the mod's own: if taking him out faults too, the log still names the first fault and tells the second with its own place");
        g_calls[0] = 0;
    }
    {
        void (*const log_was)(const char*, ...) = g_log_now;
        g_pr_lines = 0, g_log_now = PrHear;
        EXCEPTION_RECORD first = {};
        first.ExceptionCode = 0xC0000094, first.ExceptionAddress = g_echo.base + 0x777;
        EXCEPTION_POINTERS told = {&first, nullptr};
        const LONG faults_was = g_echo.s.faults;
        const auto sam_model_was = g_echo.sam_model;
        const auto body_model_was = g_body_model;
        NoteFault(&told), OurFault();
        static volatile LONG part_dead = 0;
        Guarded(&part_dead, "a part that faults while leaving", [] { *reinterpret_cast<volatile int*>(static_cast<uintptr_t>(8)) = 1; });
        const bool newest = g_fault_code == static_cast<LONG>(0xC0000005) && part_dead == 1 && PrSaid("in: a part that faults while leaving") == 1;
        TellSwitchedOff(PrHear);
        const bool first_named = g_off_code == static_cast<LONG>(0xC0000094) && g_off_rva == 0x777 && PrSaid("FAULT C0000094 at DS2.exe+777. Test switched off; ") == 1;
        NoteFault(&told), OurFault();
        first.ExceptionCode = 0xC000001D, first.ExceptionAddress = g_echo.base + 0x999;
        NoteFault(&told), OurFault();
        TellSwitchedOff(PrHear);
        const bool still_first = g_off_code == static_cast<LONG>(0xC0000094) && g_off_rva == 0x777 && g_echo.s.faults == faults_was + 3 &&
                                 PrSaid("FAULT C0000094 at DS2.exe+777. Test switched off") == 2 && PrSaid("FAULT C000001D") == 0;
        InterlockedExchange(&g_echo.off, 0), InterlockedExchange(&g_off_noted, 0);
        g_echo.s.faults = faults_was, g_off_code = 0, g_off_rva = 0, g_fault_code = 0, g_fault_rva = 0;
        g_echo.sam_model = sam_model_was, g_body_model = body_model_was;
        g_log_now = log_was, g_pr_lines = 0;
        if (!(newest && first_named && still_first)) printf("      (newest %d, first named %d, still first %d)\n", newest, first_named, still_first);
        Check(newest && first_named && still_first, "a fault of the mod's own: a guarded part that faults while he is taken out does not change which fault the log names as the one that switched the test off");
        g_calls[0] = 0;
    }
    g_body.wanted = false;
    BodyStep(true, g_sam, true, false, false, false);
    for (int i = 0; i < 7; ++i) BodyStep(true, g_sam, false, false, false, false);
    g_calls[0] = 0;
    g_body.weak.target = nullptr;
    BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && g_body.leaving && Calls("bootsremove "), "...but his boots are taken away, never left standing alone");
    g_body.boots.weak.target = nullptr;
    g_steps.written += 3;
    BodyStep(false, nullptr, false, false, false, false);
    Check(g_steps.from == g_steps.written, "loading: recorded steps are forgotten");

    g_body.weak.target = g_body.boots.weak.target = nullptr;
    g_echo.s.bits0 = 0xA00000000, g_echo.s.menu_sam_state = 2, g_body.wanted = false;
    for (int i = 0; i < 3; ++i) BodyStep(true, g_sam, false, false, false, false);
    const int keep_mode = g_show.mode;
    const LONG64 keep_ring = g_echo.ring_count;
    const PairGlue keep_pair = g_pair;
    auto his_pose = [&](double x) {
        PoseRecord& r = g_echo.ring[g_echo.ring_count % kRing];
        memset(&r, 0, sizeof(r));
        r.qpc = Now();
        PutD(r.transform, 0, x);
        const float rows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        memcpy(r.transform + 24, rows, 36);
        float* q = reinterpret_cast<float*>(r.joints);
        for (int j = 0; j < kJoints; ++j) q[j * 12 + 3] = q[j * 12 + 8] = 1.0f;
        ++g_echo.ring_count;
    };
    g_two_pcs = true, g_show.mode = kPartner, g_pair = PairGlue{};
    g_echo.ring_count = 0, g_calls[0] = 0;
    his_pose(205), his_pose(205), his_pose(205);
    for (int i = 0; i < 100; ++i) BodyStep(true, g_sam, i == 60, false, false, false);
    Check(!g_body.entity && Calls(""), "two PCs: while his PC does not say that he is here there is no other Sam, and F5 does not make one");
    g_echo.ring_count = 0;
    g_pair.gone = Gone::No, g_pair.here_since = ToMicro(Now()) - 2 * kSecond;
    for (int i = 0; i < 100; ++i) BodyStep(true, g_sam, false, false, false, false);
    const int64_t wait1 = g_pair.next_try - ToMicro(Now());
    Check(!g_body.entity && Calls("") && g_pair.fails == 1 && wait1 > 2 * kSecond && wait1 <= 3 * kSecond, "two PCs: nothing is made before a pose of his has come; a try that failed is repeated 3 s later, not every step");
    g_pair.next_try = ToMicro(Now()) - 1;
    for (int i = 0; i < 3; ++i) BodyStep(true, g_sam, false, false, false, false);
    const int64_t wait2 = g_pair.next_try - ToMicro(Now());
    Check(!g_body.entity && g_pair.fails == 2 && wait2 > 5 * kSecond && wait2 <= 6 * kSecond, "two PCs: ...and later each time it fails");
    {
        const uint64_t model_was = Rd<uint64_t>(g_model, 0);
        const PairGlue pair_was = g_pair;
        const LONG64 ring_was = g_echo.ring_count;
        Put(g_model, 0, 0);
        his_pose(205), his_pose(205), his_pose(205);
        int tries = 0;
        for (int k = 0; k < 6; ++k) {
            g_pair.next_try = ToMicro(Now()) - 1;
            const int fails = g_pair.fails;
            for (int i = 0; i < 3; ++i) BodyStep(true, g_sam, false, false, false, false);
            tries += g_pair.fails != fails;
        }
        Put(g_model, 0, model_was);
        Check(!g_body.entity && tries == kLeftMost && g_left_behind == kLeftMost, "two PCs: a try that leaves a half-made body behind is given up after three: nothing piles up in the game");
        g_left_behind = 0, g_pair = pair_was, g_calls[0] = 0, g_body.weak.target = nullptr, g_echo.ring_count = ring_was;
    }
    his_pose(205), his_pose(205);
    g_pair.next_try = ToMicro(Now()) - 1;
    for (int i = 0; i < 3 && !g_body.entity; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(g_body.entity == g_ent && Calls("guid create weak init add hide ") && MoverX() == 205.0 && g_pair.made == 1 && !g_pair.fails && !g_pair.next_try,
          "two PCs: he comes by himself, at the place his own PC has him (not beside my Sam)");
    for (int i = 0; i < 20; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(g_body.entity == g_ent && Calls("") && !g_body.suit, "two PCs: he stays hidden until three moments of his are here");
    his_pose(205.5);
    BodyStep(true, g_sam, false, false, false, false), BodyStep(true, g_sam, false, false, false, false);
    Check(Calls("drop suit type tell show shadow ") && g_body.suit, "two PCs: then he is dressed and shown");
    for (int i = 0; i < 8; ++i) BodyStep(true, g_sam, false, false, false, false);
    double shift[3] = {9, 9, 9};
    const bool where = MoverX() == 205.5 && ShiftAt(Now(), shift) && !shift[0] && !shift[1] && !shift[2] && !g_show.push[0];
    Check(where, "two PCs: he stands where his own PC has him, and what he does happens where it happened");
    LinesInStep(his_pose);
    const LONG moves = g_body.copy_moves;
    const bool sounds = g_steps.on;
    g_calls[0] = 0;
    BodyStep(true, g_sam, true, true, true, true);
    Check(g_body.entity == g_ent && g_show.mode == kPartner && g_body.copy_moves == moves && g_steps.on == sounds && Calls(""), "two PCs: no key removes him, moves him elsewhere or switches his moves and sounds");
    g_pair.gone = Gone::Scene, g_pair.here_since = 0;
    BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && Calls("bootsremove remove "), "two PCs: he goes when his PC says that he is in a cutscene (or far away, or gone), and his boots with him");
    g_body.weak.target = g_body.boots.weak.target = nullptr;
    g_pair.gone = Gone::No, g_pair.here_since = ToMicro(Now());
    for (int i = 0; i < 100; ++i) BodyStep(true, g_sam, false, false, false, false);
    const bool not_at_once = !g_body.entity && Calls("");
    g_pair.here_since = ToMicro(Now()) - 2 * kSecond;
    for (int i = 0; i < 3 && !g_body.entity; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(not_at_once && g_body.entity == g_ent && g_pair.made == 2, "two PCs: he is back by himself once nothing has spoken against him for a second");
    g_pair.gone = Gone::NoLine, g_pair.here_since = 0;
    BodyStep(true, g_sam, false, false, false, false);
    g_body.weak.target = g_body.boots.weak.target = nullptr;
    for (int i = 0; i < 3; ++i) BodyStep(true, g_sam, false, false, false, false);
    Check(!g_body.entity && !g_body.leaving, "two PCs: the line is over: he goes");
    g_two_pcs = false, g_show.mode = keep_mode, g_pair = keep_pair, g_echo.ring_count = keep_ring, g_body.wanted = false, g_calls[0] = 0;
    memcpy(&g_echo.place_impact.call_original, &keep_place, 8);
    memcpy(&g_echo.start_impact.call_original, &keep_start, 8);
    memcpy(&g_echo.gear_guard.call_original, &keep_gear, 8);
    memcpy(&g_echo.inventory_guard.call_original, &keep_inv, 8);
}

static void DiceAgain() { g_pk_seed = 20261225; }
static bool Wanted(const char* name) {
    static char only[4096];
    static const DWORD n = GetEnvironmentVariableA("DS2_ONLY", only, sizeof(only));
    char part[80];
    sprintf_s(part, ",%s,", name);
    return !n || strstr(only, part);
}
int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    ds2coop::g_any_things = true, ds2coop::g_dir.none = true;
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* x) -> LONG {
        BYTE* at = static_cast<BYTE*>(x->ExceptionRecord->ExceptionAddress);
        printf("CRASH %08lX at %p (game image +%llX, test +%llX), address %llX, calls so far [%s]\n", x->ExceptionRecord->ExceptionCode, at,
               static_cast<unsigned long long>(at - g_echo.base), static_cast<unsigned long long>(at - reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr))),
               static_cast<unsigned long long>(x->ExceptionRecord->ExceptionInformation[1]), g_calls);
        {
            const uint64_t* const sp = reinterpret_cast<const uint64_t*>(x->ContextRecord->Rsp);
            const uint64_t mine = reinterpret_cast<uint64_t>(GetModuleHandleW(nullptr)), game = reinterpret_cast<uint64_t>(g_echo.base);
            for (int i = 0, n = 0; i < 400 && n < 24 && !IsBadReadPtr(sp + i, 8); ++i) {
                if (sp[i] > mine && sp[i] - mine < 0x800000) printf("  test+%llX", sp[i] - mine), ++n;
                else if (sp[i] > game && sp[i] - game < 0x2C00000) printf("  game+%llX", sp[i] - game), ++n;
            }
            printf("\n");
        }
        return EXCEPTION_EXECUTE_HANDLER;
    });
    const BYTE code[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8D, 0x41, 0x01, 0x48, 0x8B, 0xD8, 0x48, 0x8B, 0xC3, 0x48, 0x83, 0xC4, 0x60, 0x5B, 0xC3};
    BYTE* f = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!f) return 2;
    memcpy(f, code, sizeof(code));
    DWORD old;
    VirtualProtect(f, 0x1000, PAGE_EXECUTE_READ, &old);
    NearPage page;
    Check(page.Allocate(f, 0x1000), "near page");
    Check(g_d.Prepare(page, f, reinterpret_cast<const void*>(&TestHook), 6) && page.Seal(), "prepare");
    auto call = reinterpret_cast<uint64_t (*)(uint64_t)>(f);
    Check(call(5) == 6, "before: original runs");
    Check(g_d.Enable() && call(5) == 1006 && g_hits == 1, "hooked: our code runs, then the original");
    g_d.Disable();
    Check(call(5) == 6 && g_hits == 1 && memcmp(f, code, sizeof(code)) == 0, "unhooked: original bytes are back");

    if (argc > 1) {
        BYTE* img = reinterpret_cast<BYTE*>(LoadLibraryExW(argv[1], nullptr, DONT_RESOLVE_DLL_REFERENCES));
        if (!img) {
            printf("FAIL  could not map DS2.exe (%lu)\n", GetLastError());
            return 1;
        }
        auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(img + reinterpret_cast<IMAGE_DOS_HEADER*>(img)->e_lfanew);
        Check(nt->FileHeader.TimeDateStamp == 0x6A3DAE46, "known DS2.exe");
        BYTE* t = img + kAnimate;
        const uint64_t keep = Rd<uint64_t>(t, 0), keep_save = Rd<uint64_t>(img, kSaveQueue);
        Write8(t, keep ^ 1);
        Check(!InstallEcho(img, nt->OptionalHeader.SizeOfImage) && Rd<uint64_t>(img, kSaveQueue) == keep_save, "one unexpected byte: nothing is hooked");
        Write8(t, keep);
        const bool done = InstallEcho(img, nt->OptionalHeader.SizeOfImage);
        Check(done, done ? "all hooks installed" : g_echo.error);
        printf("      room for hooks: %d of %d taken\n", static_cast<int>(g_echo.page.used / 64), static_cast<int>(NearPage::kSize / 64));
        Check(g_echo.page.used + 128 * 64 <= NearPage::kSize, "room for 128 more hooks: a full page leaves whole features off (2026-12-24)");
        Check(g_thrown.on && g_hits_of.on && g_shots.on && g_stones.ready, "thrown things, bullets and loose things: the game's code is as read");
        Check(g_strikes.on, "strikes: the game's code for what thrown things, blasts and melee weapons hit is as read");
        Check(g_direct.on && g_direct.follow_on && g_thrower_known, "sounds made at a place: the game's code is as read");
        Check(g_streams.on, "end of a maser beam: the game's code is as read");
        Check(g_sky.on, "sky: the game's code for the clock step and the weather step is as read");
        Check(g_map.on, "map: the game's code for the icons and their text is as read");
        Check(g_happens.on, "world events: the game's code for quakes, rivers and sandstorms is as read");
        const struct { Detour* d; const void* hook; size_t stolen; const char* name; } all[] = {
            {&g_echo.save_queue, reinterpret_cast<const void*>(&SaveQueueHook), 5, "save function"},
            {&g_echo.unsave_mask, reinterpret_cast<const void*>(&UnsaveMaskHook), 6, "save-refuse function"},
            {&g_echo.animate, reinterpret_cast<const void*>(&AnimateHook), 6, "animate function"},
            {&g_echo.place_impact, reinterpret_cast<const void*>(&PlaceImpactHook), 5, "impact placement"},
            {&g_echo.start_impact, reinterpret_cast<const void*>(&StartImpactHook), 5, "impact start"},
            {&g_echo.feed_impact, reinterpret_cast<const void*>(&FeedImpactHook), 5, "impact update"},
            {&g_ears.play, reinterpret_cast<const void*>(&PlaySoundHook), 6, "sound start"},
            {&g_ears.talk, reinterpret_cast<const void*>(&StartTalkHook), 5, "voice start"},
            {&g_ears.over, reinterpret_cast<const void*>(&SoundOverHook), 10, "sound over"},
            {&g_direct.make, reinterpret_cast<const void*>(&SoundAtHook), 6, "sound made at a place"},
            {&g_direct.follow, reinterpret_cast<const void*>(&FollowSoundHook), 5, "following sound"},
            {&g_places.charge, reinterpret_cast<const void*>(&ChargeHook), 7, "something is charged"},
            {&g_thrown.launch, reinterpret_cast<const void*>(&LaunchHook), 6, "something is thrown"},
            {&g_thrown.bola, reinterpret_cast<const void*>(&BolaHook), 7, "rope of a bola gun"},
            {&g_strikes.touch[0], reinterpret_cast<const void*>(&ThrownTouchesHook<0>), 11, "a thrown thing touches something"},
            {&g_strikes.touch[1], reinterpret_cast<const void*>(&ThrownTouchesHook<1>), 11, "a thing that comes back touches something"},
            {&g_strikes.touch[2], reinterpret_cast<const void*>(&ThrownTouchesHook<2>), 7, "a catapult shell touches something"},
            {&g_strikes.weapon[0], reinterpret_cast<const void*>(&WeaponHitsHook<0>), 5, "hits of a melee weapon"},
            {&g_strikes.weapon[1], reinterpret_cast<const void*>(&WeaponHitsHook<1>), 5, "hits of a double weapon"},
            {&g_strikes.blast, reinterpret_cast<const void*>(&BlastDustHook), 11, "dust of a blast"},
            {&g_mounted.breaks, reinterpret_cast<const void*>(&BreaksHook), 6, "a part breaks off a melee weapon"},
            {&g_mounted.let_go, reinterpret_cast<const void*>(&LetGoHook), 6, "a part is let go and falls"},
            {&g_fx.a, reinterpret_cast<const void*>(&MoveFxHook<0>), 10, "move effect A"},
            {&g_fx.b, reinterpret_cast<const void*>(&MoveFxHook<1>), 10, "move effect B"},
            {&g_fx.make, reinterpret_cast<const void*>(&MakeParticlesHook), 5, "particle maker"},
            {&g_fx.thrown, reinterpret_cast<const void*>(&ThrownLinesHook), 5, "lines of a thrown thing"},
            {&g_points.find, reinterpret_cast<const void*>(&FindPointHook), 5, "named point search"},
            {&g_steps.water, reinterpret_cast<const void*>(&WaterOfMovesHook), 7, "water of animations"},
            {&g_steps.moves, reinterpret_cast<const void*>(&ContactOfMovesHook), 5, "contacts of animations"},
            {&g_steps.ripple, reinterpret_cast<const void*>(&RippleHook), 5, "rings on the water"},
            {&g_solid.walk, reinterpret_cast<const void*>(&WalkStepHook), 5, "walking step"},
            {&g_places.gate, reinterpret_cast<const void*>(&CountPeopleHook), 6, "people at a gate"},
            {&g_places.detector, reinterpret_cast<const void*>(&SomebodyHereHook), 5, "somebody at a building"},
            {&g_places.terminal, reinterpret_cast<const void*>(&TerminalHook), 6, "terminal of a structure"},
            {&g_streams.hit, reinterpret_cast<const void*>(&MaserHitHook), 5, "end of a maser beam"},
            {&g_sky.clock, reinterpret_cast<const void*>(&SkyClockHook), 13, "the game's clock step"},
            {&g_guard.writer, reinterpret_cast<const void*>(&BuildWriterHook), 5, "the writer of the buildings"},
            {&g_guard.sets, reinterpret_cast<const void*>(&WriteSetsHook), 6, "the writer of the disaster sets"},
            {&g_guard.part, reinterpret_cast<const void*>(&FillPartHook), 5, "the record of what hangs on a building"},
            {&g_materials.writer, reinterpret_cast<const void*>(&MaterialsOutHook), 5, "the writer of the raw materials"},
            {&g_materials.info, reinterpret_cast<const void*>(&BuildInfoHook), 5, "is there a building of this number"},
            {&g_cargo_gate.writer, reinterpret_cast<const void*>(&CargoWriterHook), 5, "the writer of the cargo"},
            {&g_cargo_gate.record, reinterpret_cast<const void*>(&CargoRecordHook), 5, "what a save keeps of one place for cargo"},
            {&g_cargo_owner.name, reinterpret_cast<const void*>(&MadeUpNameHook), 9, "is a name made up"},
            {&g_grades.profile, reinterpret_cast<const void*>(&ProfileOfHook), 6, "the profile of a player"},
            {&g_grades.copy, reinterpret_cast<const void*>(&ProfileCopyHook), 5, "the numbers of a player's profile"},
            {&g_grades.bridge, reinterpret_cast<const void*>(&BridgeFindHook), 5, "the connection with a player"},
            {&g_cargo_owner.whose, reinterpret_cast<const void*>(&AsksWhoseHook), 5, "whose is the thing one looks at"},
            {&g_lost_hook.step, reinterpret_cast<const void*>(&LostStepHook), 7, "the step of a generator of lost cargo"},
            {&g_found_hooks.take, reinterpret_cast<const void*>(&FoundTakeHook), 5, "a crystal or plant is taken"},
            {&g_found_hooks.draw, reinterpret_cast<const void*>(&FoundDrawHook), 9, "the draw for a wild crystal"},
            {&g_cargo_owner.off, reinterpret_cast<const void*>(&OwnerOffHook), 13, "a pick-up takes the owner off"},
            {&g_same.shell, reinterpret_cast<const void*>(&CatapultShellHook), 10, "the maker of a catapult's shell"},
            {&g_sky.weather, reinterpret_cast<const void*>(&SkyWeatherHook), 9, "the game's weather step"},
            {&g_map.fill, reinterpret_cast<const void*>(&MapFillHook), 5, "the map's list of icons"},
            {&g_map.slot, reinterpret_cast<const void*>(&MapSlotHook), 5, "the map's drawing of an icon"},
            {&g_hurt.hook[0], reinterpret_cast<const void*>(&BlowHook), 7, "a blow looks for whom it hits"},
            {&g_hurt.hook[1], reinterpret_cast<const void*>(&BlastHook), 7, "a blast looks for whom it hits"},
            {&g_hurt.hook[2], reinterpret_cast<const void*>(&SweepHook), 5, "a swept blow looks for whom it hits"},
            {&g_hurt.hook[3], reinterpret_cast<const void*>(&RodHook), 5, "a charge rod looks for whom it hits"},
            {&g_happens.near_start, reinterpret_cast<const void*>(&NearStartHook), 10, "start of a near earthquake"},
            {&g_happens.near_setup, reinterpret_cast<const void*>(&NearSetupHook), 9, "setup of a near earthquake"},
            {&g_happens.far_start, reinterpret_cast<const void*>(&FarStartHook), 10, "start of a far earthquake"},
            {&g_happens.far_setup, reinterpret_cast<const void*>(&FarSetupHook), 7, "setup of a far earthquake"},
            {&g_happens.storm, reinterpret_cast<const void*>(&StormHook), 10, "step of a sandstorm"},
            {&g_happens.river, reinterpret_cast<const void*>(&RiverHook), 9, "what a river asks"},
            {&g_wears.wear, reinterpret_cast<const void*>(&BuildLoseHook), 13, "a building loses strength"},
            {&g_wears.remove, reinterpret_cast<const void*>(&BuildDownHook), 6, "a building is taken down"},
            {&g_wears.gone, reinterpret_cast<const void*>(&BuildGoneHook), 8, "a building goes"},
            {&g_owners.usage, reinterpret_cast<const void*>(&UsageHook), 15, "the record of a building's use"},
            {&g_owners.accounts, reinterpret_cast<const void*>(&AccountsOutHook), 7, "the accounts go into a save"},
            {&g_owners.likes, reinterpret_cast<const void*>(&LikesOutHook), 6, "the likes go into a save"},
            {&g_noticed.place, reinterpret_cast<const void*>(&AimPlaceHook), 5, "where an enemy aims"},
            {&g_noticed.speed, reinterpret_cast<const void*>(&AimSpeedHook), 5, "how fast it moves"},
            {&g_noticed.who, reinterpret_cast<const void*>(&AimWhoHook), 6, "whom an enemy aims at"},
            {&g_noticed.noise, reinterpret_cast<const void*>(&NoiseHook), 6, "a noise of a weapon"},
            {&g_noticed.memory, reinterpret_cast<const void*>(&MemoryHook), 7, "an enemy remembers something"},
            {&g_ship.option, reinterpret_cast<const void*>(&ShipOptionHook), 13, "the option of the ship's look"},
            {&g_place.guid, reinterpret_cast<const void*>(&GuidOutHook), 8, "a guid goes into a save"},
            {&g_place.manager, reinterpret_cast<const void*>(&ShipOutHook), 5, "the ship's manager goes into a save"},
            {&g_place.record, reinterpret_cast<const void*>(&RecordOutHook), 5, "the record of a building for a save"},
            {&g_place.story, reinterpret_cast<const void*>(&StoryAsksHook), 6, "a script moves the ship"},
            {&g_land.step, reinterpret_cast<const void*>(&ShipStepHook), 13, "the step of the ship"},
            {&g_land.near_, reinterpret_cast<const void*>(&ShipNearHook), 15, "a player is near the ship"},
            {&g_land.far_, reinterpret_cast<const void*>(&ShipFarHook), 15, "the player is far from the ship"},
            {&g_course_hooks.yes, reinterpret_cast<const void*>(&CourseYesHook), 6, "the yes to a course of the ship"},
            {&g_course_hooks.no, reinterpret_cast<const void*>(&CourseNoHook), 6, "the no to a course of the ship"},
            {&g_course_hooks.page, reinterpret_cast<const void*>(&CoursePageHook), 6, "the menu's step of a course"},
            {&g_rope.hands, reinterpret_cast<const void*>(&RopeHandsHook), 8, "the hands on a rope"},
            {&g_rides.saved, reinterpret_cast<const void*>(&RideSavedHook), 6, "does a vehicle go into the save"},
            {&g_rides.board, reinterpret_cast<const void*>(&RideBoardHook), 10, "somebody gets into a vehicle"},
            {&g_rides.cargo, reinterpret_cast<const void*>(&BoardCargoHook), 5, "a Coffin Board gets its cargo"},
            {&g_ride_life.hit, reinterpret_cast<const void*>(&RideHitHook), 5, "a vehicle is hit"},
            {&g_echo.gear_guard, reinterpret_cast<const void*>(&GearGuardHook), 6, "gear update guard"},
            {&g_echo.inventory_guard, reinterpret_cast<const void*>(&InventoryGuardHook), 6, "inventory update guard"},
            {&g_echo.gear_update_guard, reinterpret_cast<const void*>(&GearUpdateGuardHook), 5, "first gear update guard"},
            {&g_echo.camera_guard, reinterpret_cast<const void*>(&CameraGuardHook), 6, "menu camera guard"}};
        for (auto& h : all) {
            const BYTE* p = h.d->target;
            const BYTE* stub = p + 5 + Rd<int32_t>(p, 1);
            const BYTE* tramp = static_cast<const BYTE*>(h.d->call_original);
            BYTE orig[8];
            memcpy(orig, &h.d->original8, 8);
            Check(p[0] == 0xE9 && stub[0] == 0xFF && stub[1] == 0x25 && Rd<const void*>(stub, 6) == h.hook, h.name);
            bool same = true;
            for (size_t k = 0; k < h.stolen; ++k) same = same && tramp[k] == (k < 8 ? orig[k] : p[k]);
            Check(same && Rd<const BYTE*>(tramp, h.stolen + 6) == p + h.stolen, "  ...and its way back to the original");
        }
        Check(Rd<const void*>(img, kTickSlot) == reinterpret_cast<const void*>(&TickHook), "tick slot");
        {
            constexpr uint32_t kMsgInit = 0x41D5220, kMsgUpdate = 0x41D52D0, kMsgPostUpdate = 0x41D45C0;
            const struct { uint32_t table; int rows; const char* name; } parts[] = {{0x4354AF0, 6, "menu camera"}, {0x4355390, 10, "menu gear"}, {0x4354EC0, 6, "menu inventory"}};
            int held = 0, found = 0;
            for (auto& p : parts) {
                const BYTE* row = img + p.table;
                if (Rd<BYTE*>(row, 0) != img + kMsgInit) found = -100;
                for (int n = 0; n < p.rows; ++n, row += 16) {
                    const BYTE *message = Rd<const BYTE*>(row, 0), *fn = Rd<const BYTE*>(row, 8);
                    if (message != img + kMsgUpdate && message != img + kMsgPostUpdate) continue;
                    ++found;
                    const auto hooked = [](const BYTE* at) { const BYTE* to = at + 5 + Rd<int32_t>(at, 1); return at[0] == 0xE9 && to[0] == 0xFF && to[1] == 0x25; };
                    if (fn[0] == 0xE9 && !hooked(fn)) fn = fn + 5 + Rd<int32_t>(fn, 1);
                    const bool ours = hooked(fn);
                    held += ours;
                    if (!ours) printf("      (%s: its update DS2.exe+%llX also runs on the copy)\n", p.name, static_cast<unsigned long long>(fn - img));
                }
            }
            Check(found == 4 && held == 4, "menu parts of the copy's body: all four updates of its menu camera, menu gear and menu inventory are held back by the mod");
        }
        {
            static BYTE part[0x400], body[0x200], sams[0x200];
            static int ran;
            const auto count = +[](void* self, void*, void*, void*) -> uint64_t { ++ran; return Rd<uint64_t>(self, 0x48); };
            struct { Detour* d; Handler hook; } four[] = {{&g_echo.gear_guard, &GearGuardHook}, {&g_echo.gear_update_guard, &GearUpdateGuardHook}, {&g_echo.inventory_guard, &InventoryGuardHook}, {&g_echo.camera_guard, &CameraGuardHook}};
            const auto keep_guarded = g_guarded;
            BYTE keep_guid[16];
            memcpy(keep_guid, g_body.guid, 16);
            memset(g_body.guid, 0x5A, 16), memset(body + 0x10, 0x5A, 16), memset(sams + 0x10, 0x5B, 16), g_guarded = body;
            const uint32_t follows = 2;
            memcpy(part + 0xF8, &follows, 4), *reinterpret_cast<const BYTE**>(part + 0x100) = reinterpret_cast<const BYTE*>(0x10000);
            int on_copy = 0, on_sam = 0;
            for (auto& g : four) {
                void* const keep_way = g.d->call_original;
                g.d->call_original = reinterpret_cast<decltype(g.d->call_original)>(count);
                *reinterpret_cast<BYTE**>(part + 0x48) = body, ran = 0;
                g.hook(part, nullptr, nullptr, nullptr), on_copy += ran;
                *reinterpret_cast<BYTE**>(part + 0x48) = sams, ran = 0;
                on_sam += g.hook(part, nullptr, nullptr, nullptr) == reinterpret_cast<uint64_t>(sams) && ran == 1;
                g.d->call_original = keep_way;
            }
            g_guarded = keep_guarded, memcpy(g_body.guid, keep_guid, 16);
            if (on_copy || on_sam != 4) printf("      (ran on the copy %d of 4 times, on the real one %d)\n", on_copy, on_sam);
            Check(!on_copy && on_sam == 4, "menu parts of the copy's body: none of the four runs on the copy, also not a menu camera that still follows cargo that is gone; on the real menu Sam all four run as ever");
        }
        const bool alone_was = g_saves_alone, together_was = g_saves_together;
        g_saves_alone = g_saves_together = false;
        reinterpret_cast<void (*)(void*, uint8_t, uint8_t, int)>(img + kSaveQueue)(nullptr, 4, 0, 0);
        Check(g_echo.s.saves_blocked == 1 && g_echo.s.last_save_type == 4, "a save request is blocked and counted");
        g_saves_alone = alone_was, g_saves_together = together_was;

        static BYTE model[0x3E0], entity[0x200], joints[kJoints * kJointBytes];
        for (int i = 0; i < kJoints; ++i) *reinterpret_cast<float*>(joints + i * kJointBytes + 12) = 1.0f;
        *reinterpret_cast<float*>(joints + kJointBytes + 0x18) = 0.97f;
        *reinterpret_cast<int*>(model + 0x230) = 1;
        BYTE* pose = model + 0xD0 + 0xB0;
        *reinterpret_cast<BYTE**>(pose + 0x30) = joints;
        *reinterpret_cast<BYTE**>(pose + 0x38) = joints + sizeof(joints);
        *reinterpret_cast<double*>(entity + 0xE8) = 809.87;
        g_echo.sam_entity = entity;
        Record(model, 0.01f);
        *reinterpret_cast<float*>(joints + 7 * kJointBytes) = 0.5f;
        Record(model, 0.01f);
        Check(g_echo.ring_count == 2 && g_echo.s.moved_joints == 1 && g_echo.s.hips_height > 0.96f && Rd<double>(g_echo.ring[1].transform, 0) == 809.87 &&
                  memcmp(g_echo.ring[1].joints, joints, sizeof(joints)) == 0, "recorder copies a pose");
        *reinterpret_cast<BYTE**>(pose + 0x38) = joints + 10 * kJointBytes;
        Record(model, 0.01f);
        Check(g_echo.ring_count == 2 && g_echo.s.pose_refused == 1, "recorder refuses a wrong joint count");
        if (Wanted("Pack")) DiceAgain(), PackRehearsal();
        if (Wanted("List")) DiceAgain(), ListRehearsal();
        if (Wanted("Line")) DiceAgain(), LineRehearsal();
        if (Wanted("Pair")) DiceAgain(), PairRehearsal();
        if (Wanted("SteamCalls")) DiceAgain(), SteamCallsRehearsal(img, argv[1]);
        if (Wanted("SteamWire")) DiceAgain(), SteamWireRehearsal();
        if (Wanted("Lan")) DiceAgain(), LanRehearsal();
        if (Wanted("Path")) DiceAgain(), PathRehearsal();
        if (Wanted("Clock")) DiceAgain(), ClockRehearsal(img);
        if (Wanted("Points")) DiceAgain(), PointsRehearsal(img);
        if (Wanted("Feet")) DiceAgain(), FeetRehearsal();
        if (Wanted("Solid")) DiceAgain(), SolidRehearsal(img);
        if (Wanted("Places")) DiceAgain(), PlacesRehearsal(img);
        if (Wanted("Holo")) DiceAgain(), HoloRehearsal(img);
        if (Wanted("Structs")) DiceAgain(), StructsRehearsal(img);
        if (Wanted("Figures")) DiceAgain(), FiguresRehearsal(img, argv[1]);
        if (Wanted("Stones")) DiceAgain(), StonesRehearsal(img);
        if (Wanted("Watch")) DiceAgain(), WatchRehearsal(img);
        Rehearsal(img);
        if (Wanted("Items")) DiceAgain(), ItemsRehearsal(img);
        if (Wanted("CargoLook")) DiceAgain(), CargoLookRehearsal(img);
        if (Wanted("Lines")) DiceAgain(), LinesRehearsal(img);
        PanelKeeps(img);
        if (Wanted("Load")) DiceAgain(), LoadRehearsal(img);
        if (Wanted("Files")) DiceAgain(), FilesRehearsal(img);
        if (Wanted("Filed")) DiceAgain(), FiledRehearsal(img);
        if (Wanted("Snow")) DiceAgain(), SnowRehearsal(img);
        if (Wanted("Streams")) DiceAgain(), StreamsRehearsal(img);
        if (Wanted("Sky")) DiceAgain(), SkyRehearsal(img);
        if (Wanted("Build")) DiceAgain(), BuildRehearsal(img);
        if (Wanted("Kinds")) DiceAgain(), KindsRehearsal(img);
        if (Wanted("Standing")) DiceAgain(), StandingRehearsal(img);
        if (Wanted("Builds")) DiceAgain(), BuildsRehearsal(img);
        if (Wanted("Print")) DiceAgain(), PrintRehearsal(img);
        if (Wanted("Ladder")) DiceAgain(), LadderRehearsal(img);
        if (Wanted("People")) DiceAgain(), PeopleRehearsal(img);
        if (Wanted("Puppets")) DiceAgain(), PuppetsRehearsal(img);
        if (Wanted("Present")) DiceAgain(), PresentRehearsal(img);
        if (Wanted("Lead")) DiceAgain(), LeadRehearsal(img);
        if (Wanted("Hurt")) DiceAgain(), HurtRehearsal(img);
        if (Wanted("Volley")) DiceAgain(), VolleyRehearsal(img);
        if (Wanted("Title")) DiceAgain(), TitleRehearsal(img);
        if (Wanted("Names")) DiceAgain(), NamesRehearsal(img);
        if (Wanted("Join")) DiceAgain(), JoinRehearsal(img);
        g_steam_online = false;
        if (Wanted("Menu")) DiceAgain(), MenuRehearsal(img);
        g_steam_online = kSteamOnline;
        g_steam_online = false;
        if (Wanted("Screen")) DiceAgain(), ScreenRehearsal(img);
        g_steam_online = kSteamOnline;
        if (Wanted("SteamLobby")) DiceAgain(), SteamLobbyRehearsal(img);
        g_steam_online = true;
        if (Wanted("Menu")) DiceAgain(), MenuRehearsal(img);
        g_steam_online = kSteamOnline;
        if (Wanted("SaveGuard")) DiceAgain(), SaveGuardRehearsal(img);
        if (Wanted("CargoLedger")) DiceAgain(), CargoLedgerRehearsal(img);
        if (Wanted("CargoSave")) DiceAgain(), CargoSaveRehearsal(img);
        if (Wanted("Leave")) DiceAgain(), LeaveRehearsal(img);
        if (Wanted("SaveGate")) DiceAgain(), SaveGateRehearsal(img);
        if (Wanted("Harm")) DiceAgain(), HarmRehearsal(img);
        if (Wanted("Lift")) DiceAgain(), LiftRehearsal(img);
        if (Wanted("Arrive")) DiceAgain(), ArriveRehearsal(img);
        if (Wanted("Mapname")) DiceAgain(), MapnameRehearsal(img);
        if (Wanted("Quakes")) DiceAgain(), QuakesRehearsal(img);
        if (Wanted("Popup")) DiceAgain(), PopupRehearsal(img);
        if (Wanted("Roads")) DiceAgain(), RoadsRehearsal(img);
        if (Wanted("Owners")) DiceAgain(), OwnersRehearsal(img), GradeRehearsal(img);
        if (Wanted("CargoHands")) DiceAgain(), CargoHandsRehearsal(img);
        if (Wanted("CargoFound")) DiceAgain(), CargoFoundRehearsal(img);
        if (Wanted("Same")) DiceAgain(), SameRehearsal(img);
        if (Wanted("Enemy")) DiceAgain(), EnemyRehearsal(img);
        if (Wanted("Noticed")) DiceAgain(), NoticedRehearsal(img);
        if (Wanted("Magellan")) DiceAgain(), MagellanRehearsal(img);
        if (Wanted("ShipPlace")) DiceAgain(), ShipPlaceRehearsal(img);
        if (Wanted("Land")) DiceAgain(), LandRehearsal(img);
        if (Wanted("ShipCourse")) DiceAgain(), ShipCourseRehearsal(img);
        if (Wanted("Meet")) DiceAgain(), MeetRehearsal(img);
        if (Wanted("Session")) DiceAgain(), SessionRehearsal(img);
        if (Wanted("ShipTogether")) DiceAgain(), ShipTogetherRehearsal(img);
        if (Wanted("Rope")) DiceAgain(), RopeRehearsal(img);
        if (Wanted("Doors")) DiceAgain(), DoorsRehearsal(img);
        if (Wanted("More")) DiceAgain(), MoreRehearsal();
        if (Wanted("Rides")) DiceAgain(), RidesRehearsal(img);
        if (Wanted("RideSwap")) DiceAgain(), RideSwapRehearsal(img);
        if (Wanted("RideBoard")) DiceAgain(), RideBoardRehearsal(img);
        if (Wanted("RideLife")) DiceAgain(), RideLifeRehearsal(img);
        if (Wanted("RideLend")) DiceAgain(), RideLendRehearsal(img);
        ListNumbersRehearsal();
        if (Wanted("Wire")) DiceAgain(), WireRehearsal();
        if (Wanted("CargoOuter")) DiceAgain(), CargoOuterRehearsal(img);
        if (Wanted("Intro")) DiceAgain(), IntroRehearsal(img);
        if (Wanted("Release")) DiceAgain(), ReleaseRehearsal();
        if (Wanted("ShortLog")) DiceAgain(), ShortLogRehearsal();
        if (Wanted("Versions")) DiceAgain(), VersionsRehearsal();
        if (Wanted("Last")) DiceAgain(), LastRehearsal();
    }
    printf(g_bad ? "%d FAILED\n" : "ALL OK\n", g_bad);
    return g_bad != 0;
}
