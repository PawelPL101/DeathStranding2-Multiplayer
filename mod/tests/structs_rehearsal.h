#pragma once

static BYTE g_st_player[0x800];
static int g_st_asked = 0, g_st_bent = 0;
static void StEven() {
    if ((reinterpret_cast<uintptr_t>(_AddressOfReturnAddress()) & 15) != 8) ++g_st_bent;
}
static const double* StSam() { return ++g_st_asked, StEven(), reinterpret_cast<const double*>(g_st_player + 0x650); }
static BYTE* StBody() { return ++g_st_asked, StEven(), g_st_player + 0x290; }
static const double* StNoSam() { return reinterpret_cast<const double*>(static_cast<uintptr_t>(0x3C0)); }
static BYTE* StNoBody() { return nullptr; }
static const double* StBroken() { return *reinterpret_cast<const double* volatile*>(static_cast<uintptr_t>(0x18)); }
static int g_st_greets = 0, g_st_refused = 0, g_st_marked_in = 0, g_st_blind = 0;
static const BYTE* g_st_greet_comp = nullptr;
static float g_st_apart = 0, g_st_flat = 0;
static void StPutF(void* p, size_t off, float v) { memcpy(static_cast<BYTE*>(p) + off, &v, 4); }
static char g_st_log[2048];
static void StLog(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(g_st_log, sizeof(g_st_log), fmt, a);
    va_end(a);
}
static bool StVoiceSaysNo() {
    const BYTE* st = Rd<const BYTE*>(g_img, kGameState);
    const uint64_t bits = Rd<uint64_t>(st, 0x160);
    return (bits & 0x80) || ((bits >> 10) & 1) || ((bits >> 15) & 1) || ((bits >> 14) & 1) || ((bits >> 18) & 1) || (Rd<BYTE>(st, 0x168) & 0x80) ||
           ((bits >> 54) & 1) || Rd<float>(g_img, 0x623F520) != 0;
}
static uint64_t g_st_seen = 0;
static const BYTE* g_st_record_at_take = nullptr;
static bool g_st_holds_at_take = false;
static bool StVoice(BYTE* c) {
    if (StVoiceSaysNo()) return false;
    Put(g_img, 0x623F518, reinterpret_cast<uint64_t>(c)), StPutF(g_img, 0x623F520, 3.0f), StPutF(c, 0xD0, 3.0f);
    g_st_record_at_take = g_his_voice_by, g_st_holds_at_take = HisVoiceHolds();
    return true;
}
static void StGreet(BYTE* c, float apart, float flat) {
    StEven();
    g_st_marked_in += t_in_search;
    g_st_greet_comp = c, g_st_apart = apart, g_st_flat = flat;
    uint64_t f = g_st_seen = Rd<uint64_t>(c, 0x58);
    if ((f & 0x48) || !Rd<uint64_t>(c, 0x80) || Rd<float>(c, 0xC0) != 0 || !(Rd<uint32_t>(c, 0x60) & ~2u)) return;
    f |= 0x40;
    const BYTE* res = Rd<const BYTE*>(c, 0x30);
    const float range = Rd<float>(res, 0x20) < 35.0f ? Rd<float>(res, 0x20) : 35.0f;
    if (f & 2) f |= 0x80;
    else if (!(f & 0x400) && Rd<uint32_t>(c, 0x60) == 1 && flat >= 3.0f && flat <= range && Rd<float>(c, 0xCC) == 0) {
        if (StVoice(c)) ++g_st_greets;
        else ++g_st_refused;
        if (!Rd<BYTE>(res, 0x3B)) f |= 0x400;
    }
    Put(c, 0x58, f);
}
static void StGreetBlind(BYTE*, float, float) { ++g_st_blind, g_st_marked_in += t_in_search; }
static BYTE g_st_other_holo[8];
static void StGreetRaced(BYTE* c, float apart, float flat) {
    StPutF(g_img, 0x623F520, 1.0f), Put(g_img, 0x623F518, reinterpret_cast<uint64_t>(g_st_other_holo));
    StGreet(c, apart, flat);
}
static void StGreetForgotten(BYTE* c, float apart, float flat) {
    ForgetHisVoiceWhenFree();
    StGreet(c, apart, flat);
}
static BYTE* g_st_open = nullptr;
static void StGreetOpens(BYTE* c, float apart, float flat) {
    DWORD prot;
    VirtualProtect(g_st_open, 0x1000, PAGE_READWRITE, &prot);
    StGreet(c, apart, flat);
}
static int g_st_replies = 0, g_st_replies_refused = 0;
static void StReply(BYTE* c, float dt) {
    const uint64_t f = Rd<uint64_t>(c, 0x58);
    if ((f & 8) && Rd<uint32_t>(c, 0x60)) Put(c, 0x58, f & ~0x10ull), StPutF(c, 0xC8, 100.0f);
    if (f & 4) return;
    const float due = Rd<float>(c, 0xC8);
    if (due == 0.5f && Rd<uint32_t>(c, 0x60)) {
        if (StVoice(c)) ++g_st_replies;
        else ++g_st_replies_refused;
        Put(c, 0x58, Rd<uint64_t>(c, 0x58) | 0x400), StPutF(c, 0xC8, 100.0f);
    } else if (due < 0.5f) {
        StPutF(c, 0xC8, due + dt < 0.5f ? due + dt : 0.5f);
    }
}
static void StCallOut(BYTE* c) {
    if (!(Rd<uint64_t>(c, 0x58) & 8) && Rd<float>(c, 0xD0) == 0) StPutF(c, 0xC8, 0.0f);
}

struct StRegs {
    uint64_t rbx, rax, r8, rdi;
    float a, b;
    const void* to;
    uint64_t out_rax, out_rdi, out_r8, flags;
    uint64_t out_rsp, out_r12;
    uint64_t r9, r10, r11;
    uint64_t out_r9, out_r10, out_r11;
};

static void StructsRehearsal(BYTE* img) {
    Structs& s = g_structs;
    bool all = true;
    for (int i = 0; i < kStructSpots; ++i) all = all && StructSpots(i)->ready;
    Check(all, "structures: the bytes of all five spots are as expected");
    auto target = [&](uint32_t call_at) { return img + call_at + 5 + Rd<int32_t>(img, call_at + 1); };
    const BYTE *aim = target(0x12CFE4A), *welcome = target(0x1B19071), *turn = target(0x1B17DEA), *zip = target(0x12D664F), *greet = target(0x1B19307);
    auto hook = [](const BYTE* stub, int at, auto fn) { return Rd<const void*>(stub, at) == reinterpret_cast<const void*>(fn); };
    Check(img[0x12CFE4A] == 0xE8 && img[0x1B19071] == 0xE8 && img[0x1B17DEA] == 0xE8 && img[0x12D664F] == 0xE8 && img[0x126783B] == 0x0F && img[0x1280860] == 0xC5 &&
              hook(aim, 31, &AimSearchHook) && Rd<const BYTE*>(aim, 23) == img + 0x12CFE8B &&
              hook(welcome, 31, &WelcomeSearchHook) && Rd<const BYTE*>(welcome, 23) == img + 0x1B190AB && hook(turn, 9, &WelcomeTurnHook) && hook(zip, 34, &ZiplineHeadHook) &&
              img[0x1B19307] == 0xE8 && hook(greet, 6, &GreetHook),
          "structures: every spot calls our piece of code, which knows its hook and its way back");

    BYTE* code = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    const BYTE in[] = {0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57,
                       0x48, 0x83, 0xEC, 0x30, 0xC5, 0xF8, 0x29, 0x7C, 0x24, 0x20,
                       0x49, 0x89, 0xCD, 0x49, 0x89, 0xE4,
                       0x49, 0x8B, 0x5D, 0x00, 0x49, 0x8B, 0x45, 0x08, 0x4D, 0x8B, 0x45, 0x10, 0x49, 0x8B, 0x7D, 0x18, 0x4D, 0x8B, 0x75, 0x28,
                       0xC4, 0xC1, 0x7A, 0x10, 0x7D, 0x20, 0xC4, 0xC1, 0x7A, 0x10, 0x45, 0x24,
                       0xC5, 0xF8, 0x2F, 0xF8,
                       0x41, 0xFF, 0xE6};
    const BYTE out[] = {0x9C, 0x59, 0x49, 0x89, 0x4D, 0x48,
                        0x49, 0x89, 0x45, 0x30, 0x49, 0x89, 0x7D, 0x38, 0x4D, 0x89, 0x45, 0x40, 0x49, 0x89, 0x65, 0x50, 0x4D, 0x89, 0x65, 0x58,
                        0x4C, 0x89, 0xE4, 0xC5, 0xF8, 0x28, 0x7C, 0x24, 0x20, 0x48, 0x83, 0xC4, 0x30,
                        0x41, 0x5F, 0x41, 0x5E, 0x41, 0x5D, 0x41, 0x5C, 0x5F, 0x5E, 0x5B, 0xC3};
    const BYTE call[] = {0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x30, 0xC5, 0xF8, 0x29, 0x7C, 0x24, 0x20,
                         0x49, 0x89, 0xCD,
                         0x49, 0x8B, 0x5D, 0x00, 0x49, 0x8B, 0x45, 0x08, 0x4D, 0x8B, 0x45, 0x10, 0x49, 0x8B, 0x7D, 0x18, 0x4D, 0x8B, 0x75, 0x28,
                         0x4D, 0x8B, 0x4D, 0x60, 0x4D, 0x8B, 0x55, 0x68, 0x4D, 0x8B, 0x5D, 0x70,
                         0xC4, 0xC1, 0x7A, 0x10, 0x45, 0x20, 0xC4, 0xC1, 0x7A, 0x10, 0x4D, 0x24,
                         0x49, 0x89, 0xE4, 0x41, 0xFF, 0xD6,
                         0x9C, 0x59, 0x49, 0x89, 0x4D, 0x48,
                         0x49, 0x89, 0x45, 0x30, 0x49, 0x89, 0x7D, 0x38, 0x4D, 0x89, 0x45, 0x40, 0x49, 0x89, 0x65, 0x50, 0x4D, 0x89, 0x65, 0x58,
                         0x4D, 0x89, 0x4D, 0x78, 0x4D, 0x89, 0x95, 0x80, 0x00, 0x00, 0x00, 0x4D, 0x89, 0x9D, 0x88, 0x00, 0x00, 0x00,
                         0x4C, 0x89, 0xE4, 0xC5, 0xF8, 0x28, 0x7C, 0x24, 0x20, 0x48, 0x83, 0xC4, 0x30,
                         0x41, 0x5F, 0x41, 0x5E, 0x41, 0x5D, 0x41, 0x5C, 0x5F, 0x5E, 0x5B, 0xC3};
    memcpy(code, in, sizeof(in)), memcpy(code + 0x80, out, sizeof(out)), memcpy(code + 0x100, call, sizeof(call));
    auto jump_in = reinterpret_cast<void (*)(StRegs*)>(code);
    auto call_in = reinterpret_cast<void (*)(StRegs*)>(code + 0x100);
    const uint32_t goes_on[] = {0x12CFE8B, 0x1B190AB, kSamPlace, kSamBody};
    BYTE keep[4][14];
    for (int i = 0; i < 4; ++i) memcpy(keep[i], img + goes_on[i], 14);
    for (int i = 0; i < 2; ++i) StandIn(goes_on[i], code + 0x80);
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StSam)), StandIn(kSamBody, reinterpret_cast<const void*>(&StBody));

    PutD(g_st_player, 0x650, 1010), PutD(g_st_player, 0x658, 2000), PutD(g_st_player, 0x660, 50);
    PutD(g_st_player, 0x578, 1010), PutD(g_st_player, 0x580, 2000), PutD(g_st_player, 0x588, 51.5);
    static BYTE comp[0x100], figure[0x200], wrecipe[0x40], body[0x200];
    Put(comp, 0x48, reinterpret_cast<uint64_t>(figure)), Put(comp, 0x30, reinterpret_cast<uint64_t>(wrecipe));
    PutD(figure, 0xE8, 1000), PutD(figure, 0xF0, 2000), PutD(figure, 0xF8, 50);
    alignas(16) BYTE place[0x40] = {};
    const float one_f = 1;
    memcpy(place + 0x18, &one_f, 4), memcpy(place + 0x28, &one_f, 4), memcpy(place + 0x38, &one_f, 4);
    auto him_at = [&](double x) { PutD(place, 0, x), PutD(place, 8, 2000), PutD(place, 16, 50), HeIsAt(place, body); };
    auto gone = [&] { HeIsAt(nullptr, body); };
    bool even = true;
    auto run = [&](StRegs& r, bool by_call) {
        r.out_rsp = 1, r.out_r12 = 2;
        by_call ? call_in(&r) : jump_in(&r);
        even = even && r.out_rsp == r.out_r12;
        return r;
    };

    auto ask = [&](const BYTE* at, bool by_call) {
        StRegs r{reinterpret_cast<uint64_t>(comp)};
        r.to = at, r.r8 = 0x8888, r.r9 = 0x9999, r.r10 = 0xAAAA, r.r11 = 0xBBBB;
        run(r, by_call);
        return r;
    };
    auto x_of = [](uint64_t p, int off) { return p > 0x10000 ? Rd<double>(reinterpret_cast<const BYTE*>(p), off) : -1.0; };
    comp[0xB2] = 1;
    gone();
    const bool a_sam = ask(img + 0x12CFE4A, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x650);
    him_at(1002);
    const StRegs a1 = ask(img + 0x12CFE4A, false);
    const bool a_him = x_of(a1.out_rax, 0) == 1002 && x_of(a1.out_rax, 8) == 2000 && x_of(a1.out_rax, 16) == 50 && s.aim_his == 1;
    him_at(1030);
    const bool a_sam_nearer = ask(img + 0x12CFE4A, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x650);
    him_at(990);
    const bool a_tie = ask(img + 0x12CFE4A, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x650);
    him_at(1002);
    comp[0xB2] = 0;
    const bool a_idle = x_of(ask(img + 0x12CFE4A, false).out_rax, 0) == 1002 && s.aim_his == 1;
    comp[0xB2] = 1;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StNoSam));
    const bool a_nobody = ask(img + 0x12CFE4A, false).out_rax == 0x3C0;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StSam));
    Check(a_sam && a_him && a_sam_nearer && a_tie && a_idle && a_nobody, "parts turning to the player: to him when he is nearer, else to Sam; no player: the game's own answer");

    gone();
    const bool w_sam = ask(img + 0x1B19071, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x578);
    him_at(1002);
    const StRegs w1 = ask(img + 0x1B19071, false);
    const bool w_him = x_of(w1.out_rax, 0) == 1002 && x_of(w1.out_rax, 16) == 51.5 && s.welcome_his == 1;
    wrecipe[0x38] = 1;
    const LONG on_buildings = s.welcome_for_buildings;
    ask(img + 0x1B19071, false);
    wrecipe[0x38] = 0;
    him_at(1030);
    const bool w_sam_nearer = ask(img + 0x1B19071, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x578);
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StNoSam));
    const bool w_nobody = ask(img + 0x1B19071, false).out_rax == 0x2E8;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StSam));
    gone();
    const bool b_sam = ask(turn, true).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x290);
    him_at(1002);
    const StRegs b1 = ask(turn, true);
    const bool b_him = x_of(b1.out_rax, 0x2E8) == 1002 && x_of(b1.out_rax, 0x2F0) == 2000 && x_of(b1.out_rax, 0x2F8) == 51.5 && s.welcome_turned_his == 1;
    StandIn(kSamBody, reinterpret_cast<const void*>(&StNoBody));
    const bool b_nobody = ask(turn, true).out_rax == 0;
    StandIn(kSamBody, reinterpret_cast<const void*>(&StBody));
    Check(w_sam && w_him && s.welcome_for_buildings == on_buildings + 1 && w_sam_nearer && w_nobody && b_sam && b_him && b_nobody,
          "welcome holograms: they greet and turn to him when he is nearer, at his height as Sam's; else Sam; no player: the game's own answer");

    gone();
    const StRegs z0 = ask(zip, true);
    him_at(1002);
    const StRegs z1 = ask(zip, true);
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StNoSam));
    const bool z_nobody = ask(zip, true).out_rax == 0;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StSam));
    Check(z0.out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x290) && x_of(z1.out_rax, 0x3C0) == 1002 && x_of(z1.out_rax, 0x3D0) == 50 && s.zip_his == 1 && z_nobody &&
              z1.out_r8 == 0x8888 && z1.out_r9 == 0x9999 && z1.out_r10 == 0xAAAA && z1.out_r11 == 0xBBBB,
          "zipline heads: they turn to him when he is nearer, else to Sam; the registers the game reads after are kept");

    const float ident[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, quarter[9] = {0, 1, 0, -1, 0, 0, 0, 0, 1}, half[9] = {-1, 0, 0, 0, -1, 0, 0, 0, 1};
    auto him_facing = [&](double x, const float* rows) { memcpy(place + 0x18, rows, 36), him_at(x), memcpy(place + 0x18, ident, 36); };
    auto close_to = [](double a, double b) { return fabs(a - b) < 1e-6; };
    memcpy(g_st_player + 0x650 + 0x18, ident, 36);
    PutD(g_st_player, 0x578, 1010.2);
    him_facing(1002, quarter);
    const StRegs h1 = ask(img + 0x1B19071, false);
    const bool h_turned = close_to(x_of(h1.out_rax, 0), 1002) && close_to(x_of(h1.out_rax, 8), 2000.2) && x_of(h1.out_rax, 16) == 51.5;
    him_facing(1010.1, half);
    const StRegs h2 = ask(img + 0x1B19071, false), h3 = ask(turn, true);
    const bool h_heads = close_to(x_of(h2.out_rax, 0), 1009.9) && close_to(x_of(h3.out_rax, 0x2E8), 1009.9);
    him_facing(1010.1, ident);
    const bool h_sam = ask(img + 0x1B19071, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x578);
    memset(g_st_player + 0x650 + 0x18, 0, 36), PutD(g_st_player, 0x578, 1010);
    Check(h_turned && h_heads && h_sam, "welcome holograms: his head is where Sam's is on Sam, turned with him; the nearer head wins, not the nearer body");

    auto greet_in = reinterpret_cast<void (*)(BYTE*, float, float)>(const_cast<BYTE*>(greet));
    BYTE greet_keep[14];
    memcpy(greet_keep, img + kGreet, 14);
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreet));
    static BYTE game_state[0x200];
    BYTE* const state_was = Global(kGameState);
    SetGlobal(kGameState, game_state);
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 1, StPutF(wrecipe, 0x20, 20.0f), Put(comp, 0x80, reinterpret_cast<uint64_t>(figure));
    static BYTE comp2[0x100], wrecipe2[0x40];
    memcpy(comp2, comp, sizeof(comp2)), memcpy(wrecipe2, wrecipe, sizeof(wrecipe2)), Put(comp2, 0x30, reinterpret_cast<uint64_t>(wrecipe2)), Put(comp2, 0x58, 0);
    auto search_for = [&](BYTE* c) {
        StRegs r{reinterpret_cast<uint64_t>(c)};
        r.to = img + 0x1B19071, r.r8 = 0x8888, r.r9 = 0x9999, r.r10 = 0xAAAA, r.r11 = 0xBBBB;
        run(r, false);
    };
    auto flags = [](const BYTE* c) { return Rd<uint64_t>(c, 0x58); };
    auto over = [&](BYTE* c) { Put(c, 0x58, flags(c) & ~0x40ull); };
    auto visit = [&](BYTE* c, float apart = 7.5f, float flat = 7.25f) { over(c), search_for(c), greet_in(c, apart, flat); };
    auto last_event = [] { return static_cast<const char*>(g_events[(g_events_written - 1) % kEvents]); };
    auto quiet = [&] { StPutF(img, kVoiceGate, 0.0f); };
    auto args_were = [&](const BYTE* c, float apart, float flat) { return g_st_greet_comp == c && g_st_apart == apart && g_st_flat == flat; };
    auto record = [] { return static_cast<const BYTE*>(g_his_voice_by); };
    auto forget = [] { g_his_voice_by = nullptr, g_his_line_at = nullptr; };
    constexpr uint64_t kWaved = 0x40, kSamMark = 0x400, kHisMark = 1ull << 32, kShownBit = 1;
    const int g0 = g_st_greets;
    const LONG him0 = s.greet_him, after0 = s.greet_him_after_sam, waves0 = s.greet_his, sam_after0 = s.greet_sam_after_him;
    gone(), quiet(), forget();
    Put(comp, 0x58, kShownBit);
    visit(comp);
    const bool sam_first = g_st_greets == g0 + 1 && flags(comp) == (kShownBit | kWaved | kSamMark) && args_were(comp, 7.5f, 7.25f) &&
                           Rd<const BYTE*>(img, kVoiceGateBy) == comp && Rd<float>(img, kVoiceGate) == 3.0f;
    quiet(), visit(comp);
    const bool sam_once = g_st_greets == g0 + 1;
    quiet(), him_at(1002), visit(comp, 9.5f, 9.25f);
    const bool him_later = g_st_greets == g0 + 2 && flags(comp) == (kShownBit | kWaved | kSamMark | kHisMark) && args_were(comp, 9.5f, 9.25f) &&
                           strstr(last_event(), "greeted him (Sam's greeting there was used before)") && record() == comp;
    quiet(), visit(comp, 9.75f, 9.5f);
    const bool him_once = g_st_greets == g0 + 2 && flags(comp) == (kShownBit | kWaved | kSamMark | kHisMark) && args_were(comp, 9.75f, 9.5f);
    Put(comp, 0x58, 0), quiet(), forget();
    visit(comp);
    const bool him_first = g_st_greets == g0 + 3 && flags(comp) == (kWaved | kHisMark) && strstr(last_event(), "greeted him (before Sam)") && record() == comp;
    quiet(), gone(), visit(comp);
    const bool sam_later = g_st_greets == g0 + 4 && flags(comp) == (kWaved | kSamMark | kHisMark) && !record() && strstr(last_event(), "greeted Sam after him");
    const bool counted = s.greet_him == him0 + 2 && s.greet_him_after_sam == after0 + 1 && s.greet_his == waves0 + 3 && s.greet_sam_after_him == sam_after0 + 1;
    Check(sam_first && sam_once && him_later && him_once && him_first && sam_later && counted && !g_st_marked_in && !t_in_search,
          "welcome holograms: each of the two is greeted once, whoever comes first, with his own distances; his greeting never changes Sam's mark");

    const int g1 = g_st_greets, refused1 = g_st_refused;
    const LONG held_him1 = s.greet_held_him, held_sam1 = s.greet_held_sam;
    Put(comp, 0x58, 0), quiet(), gone(), visit(comp);
    him_at(1002), visit(comp);
    const bool him_held = g_st_greets == g1 + 1 && flags(comp) == (kWaved | kSamMark) && s.greet_held_him == held_him1 + 1;
    search_for(comp), greet_in(comp, 7.5f, 7.25f);
    const bool once_a_wave = s.greet_held_him == held_him1 + 1 && flags(comp) == (kWaved | kSamMark);
    quiet(), visit(comp);
    const bool him_after = g_st_greets == g1 + 2 && flags(comp) == (kWaved | kSamMark | kHisMark);
    Put(comp, 0x58, 0), Put(comp2, 0x58, 0), quiet(), forget(), visit(comp);
    const bool his_voice = g_st_greets == g1 + 3 && record() == comp;
    gone(), visit(comp);
    const bool sam_held = flags(comp) == (kWaved | kHisMark) && s.greet_held_sam == held_sam1 + 1;
    visit(comp2);
    const bool sam_held_too = flags(comp2) == kWaved && s.greet_held_sam == held_sam1 + 2;
    quiet(), visit(comp), quiet(), visit(comp2);
    const bool sam_after = g_st_greets == g1 + 5 && flags(comp) == (kWaved | kSamMark | kHisMark) && flags(comp2) == (kWaved | kSamMark) &&
                           g_st_refused == refused1 && !record();
    Check(him_held && once_a_wave && him_after && his_voice && sam_held && sam_held_too && sam_after,
          "welcome holograms: coming together, the second greeting waits until the first one's 3 s are over, in either order and at other holograms too");
    const LONG held_him2 = s.greet_held_him, him2 = s.greet_him;
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreetRaced));
    Put(comp, 0x58, 0), quiet(), forget(), him_at(1002), visit(comp);
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreet));
    const bool raced = flags(comp) == kWaved && g_st_refused == refused1 + 1 && s.greet_held_him == held_him2 + 1 && s.greet_him == him2 && !record();
    quiet(), Put(img, kVoiceGateBy, uint64_t{0}), visit(comp);
    const bool then_greeted = flags(comp) == (kWaved | kHisMark) && s.greet_him == him2 + 1 && record() == comp;
    Check(raced && then_greeted, "welcome holograms: when the voice says no to his greeting after all (another one took it first), his greeting waits too");
    Put(comp, 0x58, kSamMark), quiet(), forget(), him_at(1002), StPutF(comp, 0xC0, 1.5f), visit(comp);
    const bool paused = g_st_seen == kSamMark && flags(comp) == kSamMark;
    StPutF(comp, 0xC0, 0.0f), Put(comp, 0x58, kSamMark | kWaved), search_for(comp), greet_in(comp, 7.5f, 7.25f);
    const bool playing = g_st_seen == (kSamMark | kWaved) && flags(comp) == (kSamMark | kWaved);
    Put(comp, 0x58, kSamMark | 8), search_for(comp), greet_in(comp, 7.5f, 7.25f);
    const bool someone_close = g_st_seen == (kSamMark | 8) && flags(comp) == (kSamMark | 8);
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 2, Put(comp, 0x58, kSamMark), search_for(comp), greet_in(comp, 7.5f, 7.25f);
    const bool not_up_yet = g_st_seen == kSamMark && flags(comp) == kSamMark;
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 1, Put(comp, 0x58, kSamMark | 2), search_for(comp), greet_in(comp, 7.5f, 7.25f);
    const bool gives_none = g_st_seen == (kSamMark | 2) && flags(comp) == (kSamMark | 2 | kWaved | 0x80);
    const int g4 = g_st_greets, refused4 = g_st_refused;
    Put(game_state, 0x160, 0xA00000000ull | (1ull << 9)), game_state[0x168] = 0x7F;
    Put(comp, 0x58, 0), quiet(), forget(), g_st_record_at_take = nullptr, g_st_holds_at_take = false, visit(comp);
    const bool goes_ahead = flags(comp) == (kWaved | kHisMark) && g_st_greets == g4 + 1 && g_st_refused == refused4 && record() == comp &&
                            g_st_record_at_take == MayTake(comp) && g_st_holds_at_take;
    memset(game_state, 0, sizeof(game_state)), quiet();
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreetForgotten));
    Put(comp, 0x58, 0), quiet(), forget(), g_st_record_at_take = nullptr, visit(comp);
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreet));
    const bool left_alone = flags(comp) == (kWaved | kHisMark) && g_st_record_at_take == MayTake(comp) && record() == comp;
    Put(comp, 0x58, 0), quiet(), forget(), g_his_voice_by = MayTake(comp2), visit(comp);
    const bool named_first = flags(comp) == (kWaved | kHisMark) && g_st_record_at_take == MayTake(comp2) && record() == comp;
    Put(comp, 0x58, 0), quiet(), forget(), g_his_voice_by = MayTake(comp2), visit(comp, 2.75f, 2.5f);
    const bool name_kept = flags(comp) == kWaved && record() == MayTake(comp2);
    quiet(), forget();
    Check(paused && playing && someone_close && not_up_yet && gives_none && goes_ahead && left_alone && named_first && name_kept,
          "welcome holograms: the marks change places only in a call that reads the mark; his record holds from the moment the voice takes the 3 s");
    const int refused3 = g_st_refused;

    const LONG held_sam3 = s.greet_held_sam;
    gone(), Put(comp, 0x58, 0), Put(img, kVoiceGateBy, reinterpret_cast<uint64_t>(comp2)), StPutF(img, kVoiceGate, 2.0f);
    visit(comp);
    const bool sam_as_game = flags(comp) == (kWaved | kSamMark) && g_st_refused == refused3 + 1;
    quiet(), him_at(1002), Put(comp, 0x58, 0), visit(comp);
    quiet(), gone(), visit(comp);
    Put(comp2, 0x58, 0), visit(comp2);
    const bool sam_own = !record() && flags(comp2) == (kWaved | kSamMark) && g_st_refused == refused3 + 2;
    quiet();
    bool states = true;
    int refused_now = g_st_refused;
    const int bits[] = {7, 10, 14, 15, 18, 54, 71};
    for (int bit : bits) {
        memset(game_state, 0, sizeof(game_state));
        game_state[0x160 + bit / 8] = static_cast<BYTE>(1 << (bit % 8));
        Put(comp, 0x58, 0), him_at(1002), visit(comp);
        const bool held = flags(comp) == kWaved && g_st_refused == refused_now;
        gone(), visit(comp);
        const bool sam_used = flags(comp) == (kWaved | kSamMark) && g_st_refused == refused_now + 1;
        memset(game_state, 0, sizeof(game_state));
        him_at(1002), visit(comp);
        const bool then = flags(comp) == (kWaved | kSamMark | kHisMark);
        quiet();
        states = states && held && sam_used && then;
        refused_now = g_st_refused;
    }
    SetGlobal(kGameState, nullptr);
    Put(comp, 0x58, 0), him_at(1002), visit(comp);
    const bool no_state = flags(comp) == kWaved;
    SetGlobal(kGameState, game_state), quiet();
    Put(comp, 0x58, 0), Put(comp2, 0x58, 0), forget(), him_at(1002), visit(comp);
    game_state[0x160] = 0x80, gone(), visit(comp2);
    const bool quiet_sam = flags(comp2) == (kWaved | kSamMark) && g_st_refused == refused_now + 1;
    const LONG sam_after6 = s.greet_sam_after_him;
    visit(comp);
    const bool quiet_here = flags(comp) == (kWaved | kSamMark | kHisMark) && g_st_refused == refused_now + 2 && s.greet_sam_after_him == sam_after6;
    memset(game_state, 0, sizeof(game_state)), quiet();
    Check(sam_as_game && sam_own && states && no_state && quiet_sam && quiet_here && s.greet_held_sam == held_sam3,
          "welcome holograms: Sam's greetings stay as the game makes them; in game states where the voice says no, only his greeting waits");
    const LONG held_him5 = s.greet_held_him, waves5 = s.greet_his;
    Put(comp, 0x58, 0), Put(img, kVoiceGateBy, reinterpret_cast<uint64_t>(comp2)), StPutF(img, kVoiceGate, 2.0f), forget(), him_at(1002);
    Put(comp, 0x80, 0), visit(comp);
    const bool no_wave = flags(comp) == 0 && s.greet_held_him == held_him5 && s.greet_his == waves5;
    Put(comp, 0x80, reinterpret_cast<uint64_t>(figure)), visit(comp, 3.25f, 2.75f);
    const bool too_close = flags(comp) == kWaved && s.greet_held_him == held_him5;
    over(comp), Put(comp, 0x58, 2), search_for(comp), greet_in(comp, 7.5f, 7.25f);
    const bool none_here = flags(comp) == (kWaved | 0x80 | 2) && s.greet_held_him == held_him5;
    Put(comp, 0x58, 0), visit(comp, 25.5f, 25.25f);
    const bool too_far = flags(comp) == kWaved && s.greet_held_him == held_him5;
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 3, Put(comp, 0x58, 0), visit(comp);
    const bool not_up = flags(comp) == kWaved && s.greet_held_him == held_him5;
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 1, StPutF(comp, 0xCC, 1.0f), Put(comp, 0x58, 0), visit(comp);
    const bool busy = flags(comp) == kWaved && s.greet_held_him == held_him5;
    StPutF(comp, 0xCC, 0.0f), Put(comp, 0x58, 0), visit(comp);
    Put(comp, 0x58, 0), visit(comp, 3.0f, 3.0f), Put(comp, 0x58, 0), visit(comp, 20.5f, 20.0f);
    const bool would = flags(comp) == kWaved && s.greet_held_him == held_him5 + 3 && s.greet_his == waves5;
    Put(comp, 0x58, kHisMark), visit(comp);
    const bool his_wave = flags(comp) == (kWaved | kHisMark) && s.greet_held_him == held_him5 + 3 && s.greet_his == waves5 + 1;
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 3, Put(comp, 0x58, 0), quiet(), visit(comp);
    const bool his_not_up = flags(comp) == kWaved && s.greet_his == waves5 + 2 && !record();
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 1, Put(comp, 0x58, 0), quiet(), visit(comp);
    const bool his_then = flags(comp) == (kWaved | kHisMark);
    const LONG sam_after5 = s.greet_sam_after_him;
    quiet(), Put(img, kVoiceGateBy, reinterpret_cast<uint64_t>(comp2)), StPutF(img, kVoiceGate, 2.0f), gone(), visit(comp);
    const bool sam_refused = flags(comp) == (kWaved | kSamMark | kHisMark) && s.greet_sam_after_him == sam_after5;
    quiet(), Put(img, kVoiceGateBy, reinterpret_cast<uint64_t>(comp)), Put(comp, 0x58, kHisMark), visit(comp, 2.75f, 2.5f);
    const bool sam_no_greeting = flags(comp) == (kWaved | kHisMark) && s.greet_sam_after_him == sam_after5;
    Check(no_wave && too_close && none_here && too_far && not_up && busy && would && his_wave && his_not_up && his_then && sam_refused &&
              sam_no_greeting,
          "welcome holograms: a held greeting is counted only where the game greets; Sam greeted after him only when the voice spoke");
    quiet(), forget();

    him_at(1002);
    Put(comp, 0x58, kSamMark), Put(comp2, 0x58, 0);
    search_for(comp), greet_in(comp2, 7.5f, 7.25f);
    const bool other = flags(comp2) == (kWaved | kSamMark) && flags(comp) == kSamMark;
    quiet(), greet_in(comp, 7.5f, 7.25f);
    const bool used = flags(comp) == (kWaved | kSamMark);
    Put(comp, 0x58, 0), quiet();
    search_for(comp);
    gone(), visit(comp);
    const bool left_early = flags(comp) == (kWaved | kSamMark);
    quiet(), him_at(1002), over(comp), search_for(comp);
    t_in_search = true;
    greet_in(comp, 7.5f, 7.25f);
    const bool marked_kept = t_in_search && g_st_marked_in == 1 && flags(comp) == (kWaved | kSamMark | kHisMark);
    t_in_search = false, g_st_marked_in = 0;
    wrecipe[0x3B] = 1;
    Put(comp, 0x58, 0), Put(comp2, 0x58, 0), quiet(), forget();
    const int g2 = g_st_greets, refused2 = g_st_refused;
    const LONG him3 = s.greet_him, held_sam2 = s.greet_held_sam, held_him3 = s.greet_held_him;
    visit(comp);
    const bool every_his = g_st_greets == g2 + 1 && flags(comp) == kWaved && record() == comp;
    gone(), visit(comp2);
    const bool every_held = flags(comp2) == kWaved && s.greet_held_sam == held_sam2 + 1;
    quiet(), visit(comp), him_at(1002), visit(comp);
    const bool every = every_his && every_held && g_st_greets == g2 + 2 && g_st_refused == refused2 + 1 && flags(comp) == kWaved && s.greet_him == him3 &&
                       s.greet_held_him == held_him3 && !record();
    quiet(), forget(), Put(comp2, 0x58, 0), visit(comp2);
    visit(comp);
    const bool every_kept = record() == comp2 && flags(comp) == kWaved && flags(comp2) == (kWaved | kHisMark);
    wrecipe[0x3B] = 0, quiet();
    Check(other && used && left_early && marked_kept && every && every_kept,
          "welcome holograms: his turn holds only for the hologram his search answered, in that same call; one set to greet every time greets both, uncounted");

    BYTE* locked = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    memcpy(locked, comp, sizeof(comp)), Put(locked, 0x58, kSamMark);
    him_at(1002);
    search_for(locked);
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreetBlind));
    DWORD prot;
    VirtualProtect(locked, 0x1000, PAGE_NOACCESS, &prot);
    const int blind0 = g_st_blind;
    greet_in(locked, 7.5f, 7.25f);
    VirtualProtect(locked, 0x1000, PAGE_READWRITE, &prot);
    const bool fault_read = s.greet_dead && g_st_blind == blind0 + 1 && flags(locked) == kSamMark && !s.welcome_dead;
    s.greet_dead = 0;
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreetOpens));
    g_st_open = locked;
    search_for(locked);
    VirtualProtect(locked, 0x1000, PAGE_READONLY, &prot);
    greet_in(locked, 7.5f, 7.25f);
    VirtualProtect(locked, 0x1000, PAGE_READWRITE, &prot);
    const bool fault_write = s.greet_dead && flags(locked) == (kWaved | kSamMark) && !s.welcome_dead;
    StandIn(kGreet, reinterpret_cast<const void*>(&StGreet));
    Put(comp, 0x58, kSamMark), quiet();
    const int g3 = g_st_greets;
    visit(comp);
    const bool off_sam = flags(comp) == (kWaved | kSamMark) && g_st_greets == g3;
    s.greet_dead = 0;
    VirtualFree(locked, 0, MEM_RELEASE);
    Check(fault_read && fault_write && off_sam && !g_st_marked_in,
          "welcome greetings: a fault where his mark is read or goes in switches off only that, and leaves the marks as they were; the game's own call still happens");

    auto update = [&](BYTE* c, float dt = 1 / 30.0f) { search_for(c), greet_in(c, 7.5f, 7.25f), StReply(c, dt); };
    auto due = [](const BYTE* c) { return Rd<float>(c, 0xC8); };
    *reinterpret_cast<uint32_t*>(comp + 0x60) = 1, *reinterpret_cast<uint32_t*>(comp2 + 0x60) = 1;
    const int replies0 = g_st_replies, rrefused0 = g_st_replies_refused;
    const LONG rheld0 = s.reply_held;
    Put(comp, 0x58, 0), Put(comp2, 0x58, kWaved), quiet(), forget(), him_at(1002), visit(comp);
    gone(), StPutF(comp2, 0xC8, 0.5f), update(comp2);
    const bool waits = due(comp2) == 0.5f && flags(comp2) == kWaved && g_st_replies == replies0 && g_st_replies_refused == rrefused0 &&
                       strstr(last_event(), "reply to Sam's call-out waited for his greeting");
    update(comp2);
    const bool still = due(comp2) == 0.5f && flags(comp2) == kWaved && s.reply_held == rheld0 + 2 && g_st_replies_refused == rrefused0;
    quiet(), update(comp2);
    const bool then = g_st_replies == replies0 + 1 && flags(comp2) == (kWaved | kSamMark) && due(comp2) == 100.0f &&
                      Rd<const BYTE*>(img, kVoiceGateBy) == comp2 && !record();
    quiet(), forget(), Put(comp, 0x58, kSamMark), StPutF(comp, 0xC8, 0.5f), him_at(1002);
    const int replies1 = g_st_replies, rrefused1 = g_st_replies_refused;
    update(comp);
    const bool same_update = flags(comp) == (kWaved | kSamMark | kHisMark) && due(comp) == 0.5f && record() == comp && g_st_replies == replies1 &&
                             g_st_replies_refused == rrefused1;
    quiet(), gone(), update(comp, 0.25f), update(comp, 0.25f);
    const bool counts_again = due(comp) == 0.5f && g_st_replies == replies1;
    update(comp, 0.25f);
    const bool then_sam = flags(comp) == (kWaved | kSamMark | kHisMark) && g_st_replies == replies1 + 1 && due(comp) == 100.0f;
    quiet(), forget(), Put(comp, 0x58, 0), gone(), visit(comp);
    Put(comp2, 0x58, kWaved), StPutF(comp2, 0xC8, 0.5f);
    const int rrefused2 = g_st_replies_refused;
    update(comp2);
    const bool as_game = flags(comp2) == (kWaved | kSamMark) && due(comp2) == 100.0f && g_st_replies_refused == rrefused2 + 1;
    const LONG held_sam4 = s.greet_held_sam;
    quiet(), forget(), Put(comp, 0x58, 0), him_at(1002), visit(comp);
    quiet(), gone(), search_for(comp);
    const bool idle = due(comp) == 100.0f && !g_his_line_at;
    StPutF(comp, 0xC8, 0.5f), search_for(comp), StReply(comp, 1 / 30.0f);
    Put(comp2, 0x58, 0), visit(comp2);
    const bool not_his = idle && !record() && Rd<const BYTE*>(img, kVoiceGateBy) == comp && flags(comp2) == (kWaved | kSamMark) && s.greet_held_sam == held_sam4;
    quiet(), forget(), Put(comp, 0x58, 0), him_at(1002), visit(comp);
    quiet(), gone(), over(comp), greet_in(comp, 7.5f, 7.25f);
    Put(comp2, 0x58, 0), greet_in(comp2, 7.5f, 7.25f);
    const bool not_his_either = !record() && flags(comp) == (kWaved | kSamMark | kHisMark) && flags(comp2) == (kWaved | kSamMark) && s.greet_held_sam == held_sam4;
    Check(waits && still && then && same_update && counts_again && then_sam && as_game && not_his && not_his_either,
          "welcome holograms: a reply to Sam's call-out that is due while his greeting holds the voice waits, and comes once it is free; Sam's own are as the game makes them");
    const int replies5 = g_st_replies, rrefused5 = g_st_replies_refused;
    quiet(), forget(), Put(comp, 0x58, kSamMark), StPutF(comp, 0xC8, 100.0f), StPutF(comp, 0xD0, 0.0f), him_at(1002), visit(comp);
    const bool not_deaf = record() == comp && Rd<float>(comp, 0xD0) == 0.0f && Rd<float>(img, kVoiceGate) == 3.0f;
    gone(), StCallOut(comp), StPutF(comp2, 0xC8, 100.0f);
    const bool started = due(comp) == 0.0f;
    for (int i = 0; i < 4; ++i) update(comp, 0.25f), HoldReply(comp2);
    const bool waited = due(comp) == 0.5f && g_st_replies == replies5 && g_st_replies_refused == rrefused5 && g_his_line_at == comp &&
                        due(comp2) == 100.0f;
    quiet(), update(comp, 0.25f);
    const bool anew = due(comp) == 0.25f && g_st_replies == replies5;
    update(comp, 0.25f), update(comp, 0.25f);
    const bool answered = g_st_replies == replies5 + 1 && flags(comp) == (kWaved | kSamMark | kHisMark) && due(comp) == 100.0f;
    quiet(), forget(), Put(comp, 0x58, 0), StPutF(comp, 0xD0, 1.25f), him_at(1002), visit(comp);
    const bool kept_spoke = record() == comp && Rd<float>(comp, 0xD0) == 1.25f;
    quiet(), StPutF(comp, 0xD0, 0.0f);
    Check(not_deaf && started && waited && anew && answered && kept_spoke,
          "welcome holograms: after his greeting the hologram still answers Sam's call-out, as if it had not greeted him, as long after his line as after Sam's");
    const int replies7 = g_st_replies, rrefused7 = g_st_replies_refused;
    quiet(), forget(), Put(comp, 0x58, kSamMark), StPutF(comp, 0xC8, 100.0f), him_at(1002), visit(comp);
    gone(), StCallOut(comp), update(comp, 0.25f), update(comp, 0.25f), update(comp, 0.25f);
    const bool held_here = due(comp) == 0.5f && g_his_line_at == comp && g_st_replies == replies7;
    quiet(), ForgetHisVoiceWhenFree(), Put(img, kVoiceGateBy, reinterpret_cast<uint64_t>(comp2)), StPutF(img, kVoiceGate, 3.0f);
    update(comp, 0.25f);
    const bool line_over = !g_his_line_at && due(comp) == 100.0f && g_st_replies == replies7 && g_st_replies_refused == rrefused7 + 1;
    StCallOut(comp), update(comp, 0.25f);
    quiet(), update(comp, 0.25f);
    const bool counts_on = due(comp) == 0.5f && g_st_replies == replies7;
    update(comp, 0.25f);
    const bool answered_later = g_st_replies == replies7 + 1 && due(comp) == 100.0f;
    quiet(), StPutF(comp, 0xD0, 0.0f);
    Check(held_here && line_over && counts_on && answered_later,
          "welcome holograms: his line is over when another hologram's voice takes the 3 s first; a later call-out there is answered as in the game");
    const LONG rheld6 = s.reply_held;
    const int rrefused6 = g_st_replies_refused;
    quiet(), forget(), Put(comp, 0x58, 0), him_at(1002), visit(comp);
    game_state[0x160] = 0x80, Put(comp2, 0x58, kWaved), StPutF(comp2, 0xC8, 0.5f), gone(), update(comp2);
    const bool quiet_reply = g_st_replies_refused == rrefused6 + 1 && due(comp2) == 100.0f && flags(comp2) == (kWaved | kSamMark) && s.reply_held == rheld6;
    memset(game_state, 0, sizeof(game_state));
    Put(comp2, 0x58, kWaved | 4), StPutF(comp2, 0xC8, 0.5f), update(comp2);
    const bool held_back = due(comp2) == 0.5f && s.reply_held == rheld6;
    Put(comp2, 0x58, kWaved | 8), StPutF(comp2, 0xC8, 0.5f), update(comp2);
    const bool near_stop = due(comp2) == 100.0f && s.reply_held == rheld6 && g_st_replies_refused == rrefused6 + 1;
    *reinterpret_cast<uint32_t*>(comp2 + 0x60) = 0, Put(comp2, 0x58, kWaved | kSamMark), StPutF(comp2, 0xC8, 0.5f), update(comp2);
    const bool hidden = due(comp2) == 0.5f && s.reply_held == rheld6;
    *reinterpret_cast<uint32_t*>(comp2 + 0x60) = 3, update(comp2);
    const bool counted_reply = due(comp2) == 0.5f && s.reply_held == rheld6 + 1 && flags(comp2) == (kWaved | kSamMark);
    *reinterpret_cast<uint32_t*>(comp2 + 0x60) = 1;
    Check(quiet_reply && held_back && near_stop && hidden && counted_reply,
          "welcome holograms: a reply waits only where his greeting alone keeps the voice; counted only where it would have been asked for");
    void (*const log_was)(const char*, ...) = g_log_now;
    g_log_now = StLog, LogStructs(), g_log_now = log_was;
    char want[256];
    snprintf(want, sizeof(want), "he was greeted %ld (where Sam's was used before %ld), Sam greeted after him %ld, greetings held (voice busy or game quiet): "
             "his %ld, Sam's %ld, updates a reply to Sam waited for his greeting %ld", static_cast<long>(s.greet_him), static_cast<long>(s.greet_him_after_sam),
             static_cast<long>(s.greet_sam_after_him), static_cast<long>(s.greet_held_him), static_cast<long>(s.greet_held_sam), static_cast<long>(s.reply_held));
    Check(strstr(g_st_log, "structures 2:") && strstr(g_st_log, want) && s.greet_him_after_sam != s.greet_sam_after_him,
          "welcome greetings: the log line gives each count in its place");
    quiet(), forget(), Put(comp, 0x58, 0), him_at(1002), visit(comp);
    StPutF(comp2, 0xC8, 0.5f);
    s.greet_dead = 1, HoldReply(comp2);
    const bool off_dead = due(comp2) == 0.5f;
    s.greet_dead = 0, s.greet.ready = false, HoldReply(comp2);
    const bool off_ready = due(comp2) == 0.5f;
    s.greet.ready = true, HoldReply(comp2);
    const bool on_again = Rd<uint32_t>(comp2, 0xC8) == 0x3EFFFFFF;
    BYTE* shut = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_NOACCESS));
    HoldReply(shut);
    const bool fault_reply = s.greet_dead && !s.welcome_dead;
    s.greet_dead = 0;
    VirtualFree(shut, 0, MEM_RELEASE);
    Check(off_dead && off_ready && on_again && fault_reply,
          "welcome holograms: replies wait only while the greetings are on; a fault there switches off only the greetings");
    memset(comp + 0x60, 0, 4), memset(comp2 + 0x60, 0, 4), StPutF(comp, 0xC8, 0.0f), StPutF(comp2, 0xC8, 0.0f), StPutF(comp, 0xD0, 0.0f);
    StPutF(comp2, 0xD0, 0.0f), StPutF(wrecipe, 0x20, 0.0f), Put(comp, 0x80, 0);
    Put(comp, 0x58, 0), Put(comp2, 0x58, 0), gone(), quiet();
    Put(img, kVoiceGateBy, uint64_t{0}), forget();
    SetGlobal(kGameState, state_was);
    PutBack(img + kGreet, greet_keep, 14);
    Check(even && g_st_asked > 0 && !g_st_bent, "structures: our pieces of code give the stack back as they found it, even on every call");

    him_at(1002);
    Put(comp, 0x48, 0x18);
    const bool fault_sam = ask(img + 0x12CFE4A, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x650) && s.aim_dead;
    Put(comp, 0x48, reinterpret_cast<uint64_t>(figure));
    const bool after = ask(img + 0x12CFE4A, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x650) && x_of(ask(zip, true).out_rax, 0x3C0) == 1002;
    s.aim_dead = 0;
    Put(comp, 0x30, 0x18);
    const bool fault_w = ask(img + 0x1B19071, false).out_rax == reinterpret_cast<uint64_t>(g_st_player + 0x578) && s.welcome_dead && !s.aim_dead;
    Put(comp, 0x30, reinterpret_cast<uint64_t>(wrecipe)), s.welcome_dead = 0;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StBroken));
    const bool fault_a = ask(img + 0x12CFE4A, false).out_rax == 0x3C0 && s.aim_dead && ask(zip, true).out_rax == 0 && s.zip_dead;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&StSam)), s.aim_dead = 0, s.zip_dead = 0;
    Check(fault_sam && after && fault_w && fault_a, "structures: a fault switches off only its own part, which then gives the game's own answer");
    gone();

    uint64_t ours[kStructSpots];
    for (int i = 0; i < kStructSpots; ++i) ours[i] = Rd<uint64_t>(img, StructSpots(i)->at);
    for (int i = 0; i < 4; ++i) PutBack(img + goes_on[i], keep[i], 14);
    CloseStructs();
    bool back = true, again = true;
    for (int i = 0; i < kStructSpots; ++i) back = back && !memcmp(img + StructSpots(i)->at, StructSpots(i)->was, 8);
    g_his_voice_by = comp, g_his_line_at = comp;
    again = OpenStructs() && !g_his_voice_by && !g_his_line_at;
    for (int i = 0; i < kStructSpots; ++i) again = again && Rd<uint64_t>(img, StructSpots(i)->at) == ours[i];
    Check(back && again, "structures: closing gives the game its bytes back");

    CloseStructs();
    const Structs kept = s;
    NearPage page;
    page.Allocate(img, 0x10000000);
    s = Structs{};
    bool whole = PrepareStructs(page) && page.used == kStructSpots * 64;
    for (int i = 0; i < kStructSpots; ++i) whole = whole && StructSpots(i)->ready;
    const uint32_t flips[][32] = {{0x12CFE4C, 0x12CFE52, 0x12CFE88, 0x12CFFB4, 0}, {0x1B19073, 0x1B19034, 0x1B190A8, 0x1B19144, 0},
                                 {0x1B17DEC, 0x1B17D80, 0x1B17DF3, 0, 0}, {0x12D6651, 0x12D6581, 0x12D6648, 0x12D6670, 0},
                                 {0x1B19309, 0x1B192FC, 0x1B196C1, 0x1B199A2, 0x1B199F2, 0x1B19C3E, 0x1B17581, 0x1B1A4B3, 0x1B1A50E, 0x1B19C14, 0x1B19C4C,
                                  0x1B19C86, 0x1B1B8C0, 0x1B19A45, 0x3461167, 0x1B196EC, 0x1B19724, 0x1B1973B, 0x1B199A6, 0x1B199D8, 0x3461AA2,
                                  0x3461FAE, 0x1B1A60D, 0x1B1A723, 0x1B18582, 0x1B1BA2C, 0x1B19B6A, 0x1B19C0E, 0x1B1975B, 0}};
    bool left = true;
    auto flip = [&](uint32_t at) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old);
        img[at] ^= 1;
        VirtualProtect(img + at, 1, old, &old);
    };
    for (int i = 0; i < kStructSpots; ++i)
        for (int k = 0; flips[i][k]; ++k) {
            const uint32_t at = flips[i][k];
            s = Structs{}, page.used = 0;
            flip(at);
            const int with = i == 1 ? 4 : i;
            bool only = PrepareStructs(page) && page.used == (kStructSpots - (with != i ? 2 : 1)) * 64 && !StructSpots(i)->ready &&
                        !strcmp(GreetState(s), i == 1 ? " OFF (WITH WELCOME HOLOGRAMS)" : i == 4 ? " OFF (BYTES DIFFER)" : "");
            for (int j = 0; j < kStructSpots; ++j) only = only && (j == i || j == with ? !StructSpots(j)->ready : StructSpots(j)->ready);
            left = left && only;
            flip(at);
        }
    for (uint32_t at : {kSamPlace + 3, kSamBody + 3}) {
        s = Structs{}, page.used = 0;
        flip(at);
        bool none = PrepareStructs(page) && page.used == 0;
        for (int j = 0; j < kStructSpots; ++j) none = none && !StructSpots(j)->ready;
        left = left && none;
        flip(at);
    }
    VirtualFree(page.mem, 0, MEM_RELEASE);
    s = kept;
    Check(whole && left && OpenStructs() && Rd<uint64_t>(img, s.aim.at) == ours[0], "structures: one byte that differs, and only that part stays as the game has it");
    VirtualFree(code, 0, MEM_RELEASE);
}
