#pragma once

constexpr int kHfPeople = 32, kHfAttacks = 16;
struct HfPc {
    PlWorld w;
    People people;
    HarmState harm;
    BYTE part[kHfPeople][0x1900];
    BYTE own[kHfPeople][0x200], low[kHfPeople][0x300];
    BYTE life[kHfPeople][0x100], model[kHfPeople][0x60];
    BYTE sam[0x400], gun[0x400], copy[0x400], copys_gun[0x400], enemy_gun[0x400];
    BYTE attack[kHfAttacks][0x120], *row[kHfAttacks], table[0x40];
    int attacks;
    double sam_x;
    bool asleep;
    struct { void* what; uint64_t bits; } link[kHfPeople];
    BYTE res[kHfPeople][0x28], rule[kHfPeople][0x40], rep[kHfPeople][0x40];
    bool hidden[kHfPeople];
    int frame;
};
static struct { int n; BYTE* part; uint64_t who, flags; uint16_t attack; float way[3]; } g_hf_told;
static void HfRemember(BYTE* part, BYTE* r, int zero) {
    if (zero) return;
    ++g_hf_told.n, g_hf_told.part = part, g_hf_told.who = Rd<uint64_t>(r, 0xB0), g_hf_told.flags = Rd<uint64_t>(r, 0xA0), g_hf_told.attack = Rd<uint16_t>(r, 0xA8), memcpy(g_hf_told.way, r + 0x50, 12);
}
static BYTE g_hf_last[0x100];
static int g_hf_worked = 0;
static void* HfZero() { return nullptr; }
static bool HfYes() { return true; }
static BYTE* HfFirst(BYTE* part, int*) { return Rd<BYTE*>(part, 0x68); }
static void HfTake(BYTE* part, BYTE* r) {
    memcpy(g_hf_last, r, 0x100), ++g_hf_worked;
    BYTE* const l = Rd<BYTE*>(part, 0x168);
    const float a = Rd<float>(l, 0x34) - Rd<float>(r, 0), b = Rd<float>(l, 0x5C) - Rd<float>(r, 4);
    memcpy(l + 0x34, &a, 4), memcpy(l + 0x5C, &b, 4);
}
static void* HfRoom(size_t n) {
    void* const p = malloc(n);
    return p ? memset(p, 0xCD, n) : p;
}
static void HfFree(void* p) { free(p); }
static void HfEmpty(BYTE* list, void* records) { free(records), Put(list, 0, 0); }

static void PutF(BYTE* p, size_t at, float v) { memcpy(p + at, &v, 4); }
static float HfLife(const HfPc& pc, int i) { return Rd<float>(pc.life[i], 0x34); }
static float HfMind(const HfPc& pc, int i) { return Rd<float>(pc.life[i], 0x5C); }
static void HfUse(HfPc& pc) {
    PlUse(pc.w);
    SetGlobal(kWeaponSettings, pc.table);
    g_echo.sam_entity = pc.sam, g_body.entity = pc.copy;
}
static void HfAttack(HfPc& pc, int number, float life, float mind, uint64_t flags) {
    BYTE* const a = pc.attack[pc.attacks];
    const uint16_t n = static_cast<uint16_t>(number);
    memset(a, 0, 0x120), memcpy(a + 0x20, &n, 2), PutF(a, 0x38, life), PutF(a, 0x3C, mind), Put(a, 0x110, flags);
    pc.row[pc.attacks++] = a;
    memcpy(pc.table + 0x20, &pc.attacks, 4), Put(pc.table, 0x28, reinterpret_cast<uint64_t>(pc.row));
}
static int HfAdd(HfPc& pc, uint32_t name, uint64_t spot, double x, int type, int counter, float yaw) {
    HfUse(pc);
    const int i = PlAdd(pc.w, name, spot, x, type, counter), joints = 60;
    BYTE *const p = pc.part[i], *const b = pc.w.body[i], *const l = pc.life[i];
    memset(p, 0, 0x1900), memset(l, 0, 0x100);
    Put(p, 0, reinterpret_cast<uint64_t>(g_echo.base + kBanditHarm)), Put(p, 0x48, reinterpret_cast<uint64_t>(b)), Put(p, 0x168, reinterpret_cast<uint64_t>(l));
    memset(pc.low[i], 0, 0x300), Put(p, 0xA00, reinterpret_cast<uint64_t>(pc.own[i])), Put(pc.own[i], 0x1F0, reinterpret_cast<uint64_t>(pc.low[i]));
    l[0x28] = l[0x50] = 1, PutF(l, 0x34, 100), PutF(l, 0x38, 100), PutF(l, 0x5C, 100), PutF(l, 0x60, 100);
    const float limit = 1e30f;
    memset(pc.rule[i], 0, sizeof(pc.rule[i])), memcpy(pc.rule[i] + 0x24, &limit, 4), Put(pc.res[i], 0x20, reinterpret_cast<uint64_t>(pc.rule[i])), pc.link[i] = {pc.res[i], 1ull << 59}, pc.hidden[i] = false;
    Put(b, 0x68, reinterpret_cast<uint64_t>(&pc.link[i])), Put(b, 0x70, reinterpret_cast<uint64_t>(pc.rep[i])), Put(b, 0x98, 0x10);
    PutF(b, 0x10C, cosf(yaw)), PutF(b, 0x110, sinf(yaw)), Put(b, 0xC8, reinterpret_cast<uint64_t>(pc.model[i])), memcpy(pc.model[i] + 0x58, &joints, 4);
    return i;
}
static bool g_hf_no_way = false;
constexpr uint64_t kHfSam = 5, kHfHim = 6, kHfNobody = ~0ull;
static void HfHit(HfPc& pc, int i, int attack, float life, float mind, uint64_t who, BYTE* by, uint64_t flags = 0) {
    HfUse(pc);
    alignas(32) BYTE r[0x100];
    Call<void*>(kHarmNew, static_cast<void*>(r));
    const uint16_t n = static_cast<uint16_t>(attack);
    const int joint = 7, turn = 3;
    PutF(r, 0, life), PutF(r, 4, mind), PutF(r, 8, 11), r[0x19] = 4, memcpy(r + 0x1C, &joint, 4), memcpy(r + 0x74, &turn, 4), memcpy(r + 0xA8, &n, 2), Put(r, 0xA0, flags);
    PutD(r, 0x20, Rd<double>(pc.w.body[i], 0xE8) + 0.25), PutD(r, 0x28, 50.5), PutD(r, 0x30, 11.25);
    PutF(r, 0x50, g_hf_no_way ? 0 : 0.6f), PutF(r, 0x54, g_hf_no_way ? 0 : 0.8f), PutF(r, 0x60, 1), PutF(r, 0x70, 77);
    PutD(r, 0xD8, pc.sam_x), PutD(r, 0xE0, 50), PutD(r, 0xE8, 10);
    Put(r, 0xB0, who), Put(r, 0xB8, by ? reinterpret_cast<uint64_t>(by + 0x20) : 0), r[0xFA] = 1;
    Call<void>(kHarmAdd, static_cast<void*>(pc.part[i] + 0x60), static_cast<const void*>(r));
}
static uint64_t HfBits(const HfPc& pc, int i) { return Rd<uint64_t>(pc.w.body[i], 0x98); }
static void HfSet(HfPc& pc, int i, int bit, bool on) { Put(pc.w.body[i], 0x98, (HfBits(pc, i) & ~(1ull << bit)) | (on ? 1ull << bit : 0)); }
static bool HfSteps(HfPc& pc, int i) {
    BYTE* const b = pc.w.body[i];
    const uint64_t bits = HfBits(pc, i);
    if (!pc.hidden[i]) memcpy(pc.rep[i] + 0x2C, &pc.frame, 4);
    if (!(bits & 0x40) && (bits & 0x8000000010) != 0x10) return false;
    const double camera[3] = {pc.sam_x, 50, 12};
    if (Call<bool>(0x1B14C0, b, pc.frame, static_cast<const double*>(camera))) return HfSet(pc, i, 13, true), false;
    Put(b, 0x98, bits & ~0x2070ull);
    if (bits & 1 << 9 && !(bits & 0x2800000000)) return false;
    return HfSet(pc, i, 4, true), true;
}
static float g_hf_step = 0;
static BYTE* g_hf_ran = nullptr;
static void HfRan(BYTE* part, float step) { g_hf_ran = part, g_hf_step = step, Call<void>(kHarmRun, part, step); }

static void HarmRehearsal(BYTE* img) {
    NearPage page;
    const uint64_t code_was = Rd<uint64_t>(img, kHarmRun);
    bool ready = page.Allocate(img, 0x10000000);
    PrepareHarm(page), ready = ready && g_harm.on;
    bool off = true;
    for (uint32_t at : {kHarmRun + 7, 0x18AEEDCu, kHarmAdd + 1, 0xBAFA64u, kAttackOf + 9, 0x18AD14Au, 0x1A444A6u, 0x1A4458Fu, 0x18AF8E9u, 0x1A4536Du, 0x18B3688u, 0x18B369Au, 0x18B36CBu, 0x1A45036u, kBanditHarm + 0x250, kMustUpdate + 4, 0x13160Fu, 0x1B14D0u,
                        kRemembers + 3, kRemember + 6, kBanditHarm + 0x380, kBanditHarm + 0x388}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, PrepareHarm(page), off = off && !g_harm.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(ready && off, "harm: the game's code is as it was read; one byte that differs, and only this part stays off");
    const bool apart_was = g_want_apart;
    page.used = 0, PrepareHarm(page), page.Seal();
    g_want_apart = false, OpenHarm();
    const bool alone = !g_harm.on && Rd<uint64_t>(img, kHarmRun) == code_was;
    page.used = 0;
    DWORD rw;
    VirtualProtect(page.mem, NearPage::kSize, PAGE_READWRITE, &rw);
    PrepareHarm(page), page.Seal(), g_want_apart = true, OpenHarm();
    const bool in = g_harm.on && Rd<uint64_t>(img, kHarmRun) != code_was;
    CloseHarm(), g_want_apart = apart_was;
    Check(alone && in && Rd<uint64_t>(img, kHarmRun) == code_was, "harm: its hook goes in and out again, and never goes in without another PC");

    const uint32_t stands[] = {0xA19D0, 0xA0D10, kFindComponent, 0x18B72C0};
    BYTE keep[4][14];
    for (int i = 0; i < 4; ++i) memcpy(keep[i], img + stands[i], 14);
    StandIn(0xA19D0, reinterpret_cast<const void*>(&HfRoom)), StandIn(0xA0D10, reinterpret_cast<const void*>(&HfFree)), StandIn(kFindComponent, reinterpret_cast<const void*>(&PlPart)), StandIn(0x18B72C0, reinterpret_cast<const void*>(&HfEmpty));
    const struct { uint32_t at; const void* fn; } goes[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
        {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}, {0x2C17720, reinterpret_cast<const void*>(static_cast<float (*)(float, float)>(&atan2f))},
        {0x2C17738, reinterpret_cast<const void*>(static_cast<float (*)(float, float)>(&fmodf))}};
    void* kept[8];
    for (int i = 0; i < 5; ++i) kept[i] = Rd<void*>(img, goes[i].at), SetGlobal(goes[i].at, goes[i].fn);
    const uint32_t globals[] = {kNpcManager, 0x623DEB0, kWeaponSettings};
    for (int i = 0; i < 3; ++i) kept[5 + i] = Rd<void*>(img, globals[i]);
    void *const sam_was = g_echo.sam_entity, *const body_was = g_body.entity;
    static void* slots[194];
    memcpy(slots, img + kBanditHarm, sizeof(slots));
    VirtualProtect(img + kBanditHarm, sizeof(slots), PAGE_READWRITE, &rw);
    for (int i = 0; i < 194; ++i) Put(img + kBanditHarm, i * 8, reinterpret_cast<uint64_t>(&HfZero));
    Put(img + kBanditHarm, 0xF0, reinterpret_cast<uint64_t>(&HfFirst)), Put(img + kBanditHarm, 0xF8, reinterpret_cast<uint64_t>(&HfYes)), Put(img + kBanditHarm, 0x250, reinterpret_cast<uint64_t>(&HfTake));
    Put(img + kBanditHarm, 0x380, reinterpret_cast<uint64_t>(img + kRemembers)), Put(img + kBanditHarm, 0x388, reinterpret_cast<uint64_t>(&HfRemember));

    static HfPc host, guest;
    HfPc* const pc[2] = {&host, &guest};
    static Tables out[2], in_[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    for (int i = 0; i < 2; ++i)
        for (int k = 0; k < 19; ++k)
            for (Table* t : {&out[i].table[k], &in_[i].table[k]}) t->first = empty, t->stride = 8, t->slots = 1, t->live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
    bool wired = true;
    for (int i = 0; i < 2; ++i) {
        out[i].tables = in_[i].tables = 19;
        SetHarmTableAt(&out[i], pc[i]->harm.mine, &pc[i]->harm), SetHarmTableAt(&in_[i], pc[1 - i]->harm.his, &pc[1 - i]->harm);
        wired = OpenTables(&out[i]) && OpenTables(&in_[i]) && out[i].tables == 20 && in_[i].tables == 20 && wired;
        OpenCourier(&way[i]), OpenCourier(&back[i]);
    }
    LONG64 now = 3000 * g_echo.freq;
    bool open = true, sound = true, plays = true, paused = false;
    int losing = 4;
    const auto one = [&](HfPc& p, double him) {
        HfUse(p);
        p.frame += !p.asleep;
        for (int i = 0; i < p.w.count && !p.asleep; ++i) {
            if (!HfSteps(p, i)) continue;
            HarmGiven what;
            const int n = p.harm.running ? HarmBefore(p.harm, p.part[i], &what) : 0;
            Call<void>(kHarmRun, static_cast<BYTE*>(p.part[i]), 0.016f);
            if (n) HarmAfter(p.harm, p.part[i], what, n);
        }
        PeopleIn n = {};
        n.world = n.tells = true, n.now = now, n.area = 200, n.me[0] = p.sam_x, n.me[1] = 50, n.him[0] = him, n.him[1] = 50;
        PeopleStep(p.people, n);
        p.harm.his_id = kHfHim, p.harm.me[0] = static_cast<float>(p.sam_x), p.harm.me[1] = 50, p.harm.me[2] = 10;
        HarmStep(p.harm, p.people.mine, {plays, now, paused, &p == &host ? kHisSam : 0});
    };
    const auto run = [&](int steps) {
        for (int s = 0; s < steps; ++s) {
            now += g_echo.freq / 60;
            one(host, guest.sam_x), one(guest, host.sam_x);
            for (int i = 0; i < 2 && open; ++i) {
                SendTables(&out[i], &way[i]);
                static BYTE packet[4096];
                const int n = PutParcels(&way[i], now, g_echo.freq / 10, packet, sizeof(packet));
                static int missed[2];
                if (!losing || PkAny() % losing || missed[i] == 3) missed[i] = 0, sound = GetParcels(&back[i], packet, n, false, true) >= 0 && sound;
                else ++missed[i];
                while (const Parcel* q = NextParcel(&back[i])) sound = TakeParcel(&in_[i], q->data, q->bytes, 0) && sound, Opened(&back[i]);
                const int a = PutParcels(&back[i], now, g_echo.freq / 10, packet, sizeof(packet));
                GetParcels(&way[i], packet, a, true, false);
            }
        }
    };
    const auto near_to = [](float a, float b) { return fabsf(a - b) < 0.01f; };
    int counter = 10;
    const auto both = [&](uint32_t name, uint64_t spot, double x, int type, int* h, int* g) {
        *h = HfAdd(host, name, spot, x, type, counter++, 0.3f), *g = HfAdd(guest, name, spot, x + 2, type, 500 + counter++, -2.1f);
    };
    for (HfPc* p : pc) {
        PlFresh(p->w);
        Put(p->sam, 0x320, kHfSam), Put(p->copy, 0x320, kHfHim), Put(p->gun, 0x80, reinterpret_cast<uint64_t>(p->sam)), Put(p->copys_gun, 0x80, reinterpret_cast<uint64_t>(p->copy));
        HfAttack(*p, 0x10, 30, 10, 1ull << 8), HfAttack(*p, 0x11, 0, 50, 0), HfAttack(*p, 0x12, 5, 0, 1ull << 16), HfAttack(*p, 0x13, 2, 0, 1ull << 21), HfAttack(*p, 0x26C, 0, 20, 0);
        HfAttack(*p, 0x8D, 0, 0, 0), HfAttack(*p, 0x7A, 0, 5, 1ull << 21), HfAttack(*p, 0x15, 0, 0, 0);
    }
    HfAttack(host, 0x14, 30, 0, 0);
    for (HfPc* p : pc) HfAttack(*p, 0x16, 30, 0, 1ull << 15), HfAttack(*p, 0x39, 30, 0, 0);
    host.sam_x = 1000, guest.sam_x = 1040;
    int h[8], g[8];
    HfAdd(guest, 0x9000, 0xF000, 1060, 5, 499, 0);
    for (int i = 0; i < 8; ++i) both(0x1000 + i, 0xA000 + i, 1010 + i * 3, i == 7 ? 3 : 5, &h[i], &g[i]);
    run(60);

    HfHit(host, h[0], 0x10, 30, 10, kHfSam, host.gun);
    g_hf_worked = 0;
    run(1);
    const bool mine_first = g_hf_worked >= 1 && near_to(HfLife(host, h[0]), 70);
    run(120);
    Check(wired && sound && mine_first && near_to(HfLife(host, h[0]), 70) && near_to(HfMind(host, h[0]), 90) && near_to(HfLife(guest, g[0]), 70) && near_to(HfMind(guest, g[0]), 90) &&
              guest.harm.given == 1 && host.harm.sent == 1 && g_hf_worked == 2,
          "harm: what I hit takes the same damage on the other PC, once, over a line that loses one packet in four");
    Check(!guest.harm.sent && !guest.harm.seen && !host.harm.got && !host.harm.given, "harm: a hit the mod has put in is never told back");
    float others = 0;
    for (int i = 0; i < guest.w.count; ++i) others += i == g[0] ? 0 : 200 - HfLife(guest, i) - HfMind(guest, i);
    const float front[4] = {Rd<float>(guest.w.body[g[0]], 0x10C), Rd<float>(guest.w.body[g[0]], 0x110), 0, 0}, dir[4] = {0.6f, 0.8f, 0, 0};
    alignas(16) float game_front[4], game_dir[4];
    memcpy(game_front, front, 16), memcpy(game_dir, dir, 16);
    const float angle = Call<float>(0x18B46A0, static_cast<const float*>(game_front), static_cast<const float*>(game_dir));
    const BYTE* const r = g_hf_last;
    Check(others == 0 && Rd<uint64_t>(r, 0xB0) == kHfNobody && !Rd<uint64_t>(r, 0xB8) && Rd<uint16_t>(r, 0xA8) == 0x10 && Rd<uint64_t>(r, 0xA0) == 1ull << 8 && r[0xFA] == 1,
          "harm: only that one person is hit there, by nobody, with that PC's own attack of the number");
    Check(fabs(Rd<double>(r, 0x20) - 1012.25) < 0.01 && fabs(Rd<double>(r, 0x28) - 50.5) < 0.01 && fabs(Rd<double>(r, 0x30) - 11.25) < 0.01 && Rd<double>(r, 0xD8) == 1000 && near_to(Rd<float>(r, 0x50), 0.6f) &&
              near_to(Rd<float>(r, 0x60), 1) && Rd<int>(r, 0x1C) == 7 && r[0x19] == 4 && Rd<int>(r, 0x74) == 3 && near_to(Rd<float>(r, 8), 11),
          "harm: the hit sits where it sat on the first PC, seen from the person, with its direction and its part of the body");
    Check(fabsf(Rd<float>(r, 0x70) - angle) < 0.05f && fabsf(angle) > 1 && fabsf(angle - 77) > 1, "harm: from which side it came is worked out for how he stands there, as the game's own code does it");
    HfHit(host, h[1], 0x10, 10, 0, kHfSam, host.gun), HfHit(guest, g[1], 0x10, 20, 0, kHfSam, guest.gun);
    run(120);
    Check(near_to(HfLife(host, h[1]), 70) && near_to(HfLife(guest, g[1]), 70), "harm: both hit the same one at once: he has taken both on both PCs");

    {
        int k[2];
        both(0x5000, 0xE000, 1015, 5, &k[0], &k[1]);
        run(60);
        BYTE *const there = host.part[k[0]], *const here = guest.part[k[1]];
        g_hf_told = {};
        HfHit(guest, k[1], 0x10, 10, 0, kHfSam, guest.gun);
        run(1);
        const bool own = g_hf_told.n == 1 && g_hf_told.part == here && g_hf_told.who == kHfSam;
        run(60);
        Check(own && g_hf_told.n == 2 && g_hf_told.part == there && g_hf_told.who == kHisSam && g_hf_told.attack == 0x10 && near_to(g_hf_told.way[0], 0.6f) && near_to(g_hf_told.way[1], 0.8f) &&
                  Rd<uint64_t>(g_hf_last, 0xB0) == kHfNobody && near_to(HfLife(host, k[0]), 90) && host.harm.remembered >= 1,
              "harm: a hit of his alarms the person, who remembers that it was HE, once and from where it came; and it still is nobody's hit, so no kill of his is mine");
        g_hf_told = {};
        HfHit(guest, k[1], 0x16, 10, 0, kHfSam, guest.gun, 1ull << 15);
        run(60);
        Check(g_hf_told.n == 2 && g_hf_told.who == kHisSam && !(g_hf_told.flags >> 15 & 1) && Rd<uint64_t>(g_hf_last, 0xA0) == 1ull << 15,
              "harm: of an attack that tells where the attacker is they are not told: for any player's id the game would name the place of the real Sam");
        g_hf_told = {}, g_hf_no_way = true;
        HfHit(guest, k[1], 0x10, 10, 0, kHfSam, guest.gun);
        g_hf_no_way = false;
        run(60);
        Check(g_hf_told.n == 2 && g_hf_told.who == kHisSam && g_hf_told.way[0] < -0.9f && !host.harm.no_way, "harm: a hit without a direction gets the one from where he stood, or they would search on the wrong side");
        g_hf_told = {};
        HfHit(guest, k[1], 0x39, 10, 0, kHfSam, guest.gun);
        run(60);
        Check(!g_hf_told.n && host.harm.not_remembered == 1 && near_to(HfLife(host, k[0]), 60), "harm: what the game's own rule does not count as an attack alarms nobody, but it hits");
        g_hf_told = {};
        HfHit(host, k[0], 0x10, 10, 0, kHfSam, host.gun);
        run(60);
        Check(g_hf_told.n == 1 && g_hf_told.part == there && g_hf_told.who == kHfSam && !guest.harm.remembered && near_to(HfLife(guest, k[1]), 50), "harm: on the PC that does not decide for the enemies nobody is alarmed by it");
    }

    {
        int k[2];
        both(0x5001, 0xE001, 1018, 5, &k[0], &k[1]);
        run(60);
        const auto hit = [&](int steps) { HfHit(host, k[0], 0x10, 5, 0, kHfSam, host.gun), run(steps); };
        guest.rule[k[1]][0x30] = 1, guest.hidden[k[1]] = true;
        run(10);
        const bool left_out = HfBits(guest, k[1]) >> 13 & 1;
        const int asked = guest.harm.asked, skipping = guest.harm.skipping, late = guest.harm.late;
        hit(60);
        Check(left_out && near_to(HfLife(guest, k[1]), 95) && guest.harm.late == late, "harm: a hit on one whom his camera does not see arrives all the same");
        const bool once = guest.harm.asked == asked + 1 && guest.harm.skipping == skipping + 1;
        run(30);
        Check(once && HfBits(guest, k[1]) >> 13 & 1 && !(HfBits(guest, k[1]) >> 6 & 1) && guest.harm.asked == asked + 1, "harm: and once it is given the game leaves him out again as it likes");
        guest.rule[k[1]][0x30] = 0, guest.hidden[k[1]] = false;
        const float near_only = 5;
        memcpy(guest.rule[k[1]] + 0x24, &near_only, 4);
        run(10);
        hit(60);
        Check(near_to(HfLife(guest, k[1]), 90) && guest.harm.late == late, "harm: a hit on one who is too far from his camera arrives all the same");
        HfSet(guest, k[1], 9, true);
        const int people_asked = guest.harm.asked;
        hit(240);
        Check(near_to(HfLife(guest, k[1]), 90) && guest.harm.late_by[kLateAsleep] == 1 && HfBits(guest, k[1]) >> 9 & 1 && !(HfBits(guest, k[1]) >> 6 & 1) && guest.harm.asked == people_asked && guest.harm.late_bits >> 9 & 1 &&
                  guest.harm.late_me > 15 && guest.harm.late_me < 25,
              "harm: one whom the game has put to sleep is not woken for it; the hit is dropped, and the log can say why and how far he was");
        HfSet(guest, k[1], 9, false), HfSet(guest, k[1], 4, true), HfSet(guest, k[1], 39, true);
        hit(240);
        const bool held = guest.harm.late_by[kLateHeld] == 1 && !(HfBits(guest, k[1]) >> 6 & 1);
        HfSet(guest, k[1], 39, false);
        guest.w.low[k[1]][0x68] |= 4;
        hit(240);
        Check(held && guest.harm.late_by[kLateHeld] == 2 && !(HfBits(guest, k[1]) >> 6 & 1) && near_to(HfLife(guest, k[1]), 90), "harm: nor is one moved who is held, or whom a scene has");
        guest.w.low[k[1]][0x68] = 0;
        PlGone(guest.w, k[1]);
        Check(guest.harm.late == late + 3 && !guest.harm.late_by[kLateOther] && !guest.harm.late_by[kLateSkipped], "harm: no hit came too late without a reason");
    }

    const int told = host.harm.sent;
    const uint64_t enemy = PlId(host.w, h[3]);
    const LONG copys = host.harm.copys;
    HfHit(host, h[2], 0x10, 5, 0, enemy, host.enemy_gun), HfHit(host, h[2], 0x10, 5, 0, kHfNobody, nullptr), HfHit(host, h[2], 0x10, 5, 0, enemy, nullptr);
    HfHit(host, h[2], 0x10, 5, 0, kHfHim, nullptr), HfHit(host, h[2], 0x10, 5, 0, kHfSam, host.copys_gun), HfHit(host, h[2], 0x10, 5, 0, kHfNobody, host.copy);
    run(60);
    Check(host.harm.sent == told && near_to(HfLife(guest, g[2]), 100) && host.harm.copys == copys + 3 && near_to(HfLife(host, h[2]), 70),
          "harm: a hit of an enemy, of nobody or of his copy is not mine: nothing of it crosses, and the game does with it what it did");
    HfHit(host, h[2], 0x10, 5, 0, kHfNobody, host.gun);
    run(60);
    Check(host.harm.sent == told + 1 && near_to(HfLife(guest, g[2]), 95), "harm: a thing of mine whose hit names no attacker is mine");

    int x[2], y[2], z[2], nameless[2], area[2];
    x[0] = HfAdd(host, 0, 0xB000, 1020, 5, counter++, 0), x[1] = HfAdd(guest, 0, 0xB000, 1020, 5, counter++, 0);
    nameless[0] = HfAdd(host, 0x2001, 0, 1020, 5, counter++, 0), nameless[1] = HfAdd(guest, 0x2001, 0, 1020, 5, counter++, 0);
    y[0] = HfAdd(host, 0x2002, 0xB002, 1021, 5, counter++, 0), y[1] = HfAdd(host, 0x2002, 0xB002, 1022, 5, counter++, 0);
    const int y_there = HfAdd(guest, 0x2002, 0xB002, 1021, 5, counter++, 0);
    z[0] = HfAdd(host, 0x2003, 0xB003, 1023, 5, counter++, 0);
    const int z_a = HfAdd(guest, 0x2003, 0xB003, 1023, 5, counter++, 0), z_b = HfAdd(guest, 0x2003, 0xB003, 1024, 5, counter++, 0);
    const int only = HfAdd(host, 0x2004, 0xB004, 1025, 5, counter++, 0), spot = HfAdd(host, 0x2005, 0xB005, 1026, 5, counter++, 0), kind = HfAdd(host, 0x2006, 0xB006, 1027, 5, counter++, 0);
    const int spot_there = HfAdd(guest, 0x2005, 0xB105, 1026, 5, counter++, 0), kind_there = HfAdd(guest, 0x2006, 0xB006, 1027, 3, counter++, 0);
    area[0] = 0, area[1] = 0, (void)area;
    run(60);
    for (int i : {x[0], nameless[0], y[0], z[0], only, spot, kind}) HfHit(host, i, 0x10, 10, 0, kHfSam, host.gun);
    run(120);
    bool untouched = true;
    for (int i : {x[1], nameless[1], y_there, z_a, z_b, spot_there, kind_there}) untouched = untouched && near_to(HfLife(guest, i), 100);
    Check(untouched && host.harm.no_name == 2 && host.harm.twice == 1, "harm: one without a name or a spot, and one whose name two have, is not told");
    Check(untouched && guest.harm.his_twice == 1 && guest.harm.missing == 1 && guest.harm.other_spot == 1 && guest.harm.wrong_kind == 1,
          "harm: twice there, not there, the same name on another spot, or somebody else by kind: nobody is hit, and each is counted");
    CalledSo how;
    const Person* const p2 = PersonOfId(host.people.mine, PlId(host.w, h[2]));
    Check(p2 && PersonCalled(host.people.mine, p2->name, p2->spot, p2->kind, 200, &how) == p2 && !PersonCalled(host.people.mine, p2->name, p2->spot, p2->kind, 201, &how) && how == CalledSo::Nobody,
          "harm: the same name in another area is somebody else");

    PutF(guest.life[g[3]], 0x34, 0), PutF(host.life[h[4]], 0x34, -1), PutF(guest.life[g[5]], 0x5C, 0);
    const int before = host.harm.sent;
    HfHit(host, h[3], 0x10, 10, 0, kHfSam, host.gun), HfHit(host, h[4], 0x10, 10, 0, kHfSam, host.gun), HfHit(host, h[5], 0x10, 10, 0, kHfSam, host.gun);
    run(60);
    Check(guest.harm.given_dead == 1 && near_to(HfLife(guest, g[3]), 0) && host.harm.was_dead == 1 && near_to(HfLife(guest, g[4]), 100) && host.harm.sent == before + 2, "harm: a dead one is not hit again, on either PC");
    Check(near_to(HfLife(guest, g[5]), 90), "harm: one who lies there senseless still takes a hit, as he does from the game itself");

    PutF(guest.life[g[6]], 0x34, 250), PutF(guest.life[g[6]], 0x38, 250);
    HfHit(host, h[6], 0x10, 101, 0, kHfSam, host.gun);
    run(60);
    Check(HfLife(host, h[6]) <= 0 && near_to(HfLife(guest, g[6]), 1) && HfMind(guest, g[6]) <= 0, "harm: who is killed here falls down senseless there, however much he has: a dead man is never put into the other world");
    {
        int k[2], rod[2];
        both(0x3010, 0xC010, 1036, 5, &k[0], &k[1]), both(0x3011, 0xC011, 1037, 5, &rod[0], &rod[1]);
        PutF(host.life[k[0]], 0x34, 1000);
        run(60);
        for (int i = 0; i < 3; ++i) HfHit(host, k[0], 0x10, 60, 0, kHfSam, host.gun), HfHit(guest, k[1], 0x12, 5, 0, kHfSam, guest.gun);
        run(60);
        Check(near_to(HfLife(host, k[0]), 1000 - 180 - 15) && near_to(HfLife(guest, k[1]), 1) && HfMind(guest, k[1]) <= 0, "harm: several hits that together are more than he has do not kill him there either");
        for (HfPc* p : pc) HfAttack(*p, 0x164, 5, 10, 0);
        const uint32_t sleeps = 1u << 18;
        memcpy(guest.low[rod[1]] + 0x2DC, &sleeps, 4);
        HfHit(host, rod[0], 0x164, 5, 10, kHfSam, host.gun);
        run(60);
        const bool spared = near_to(HfLife(guest, rod[1]), 100) && near_to(HfMind(guest, rod[1]), 90) && near_to(HfLife(host, rod[0]), 95);
        memset(guest.low[rod[1]] + 0x2DC, 0, 4);
        HfHit(host, rod[0], 0x164, 5, 10, kHfSam, host.gun);
        run(60);
        Check(spared && near_to(HfLife(guest, rod[1]), 95), "harm: a rod takes no life from one who sleeps there (and some from one who is awake)");
        guest.asleep = paused = true;
        HfHit(host, rod[0], 0x10, 1, 10, kHfSam, host.gun), run(40);
        HfHit(host, rod[0], 0x164, 5, 10, kHfSam, host.gun), run(40);
        guest.asleep = paused = false;
        run(30);
        Check(near_to(HfLife(guest, rod[1]), 94) && near_to(HfMind(guest, rod[1]), 60), "harm: nor from one whom the hit just before it may have put to sleep: a rod takes no life from one who sleeps there: the game would kill him with it at once");
    }
    int a[2], b[2], c[2], d[2], e[2];
    both(0x3000, 0xC000, 1030, 5, &a[0], &a[1]), both(0x3001, 0xC001, 1031, 5, &b[0], &b[1]), both(0x3002, 0xC002, 1032, 5, &c[0], &c[1]), both(0x3003, 0xC003, 1033, 5, &d[0], &d[1]);
    both(0x3004, 0xC004, 1034, 5, &e[0], &e[1]);
    run(60);
    for (HfPc* p : pc)
        for (int i = 0; i < p->w.count; ++i) PutF(p->life[i], 0x38, 1000), PutF(p->life[i], 0x60, 1000), PutF(p->life[i], 0x34, 1000), PutF(p->life[i], 0x5C, 1000);
    HfHit(host, a[0], 0x10, 241, 0, kHfSam, host.gun), HfHit(host, b[0], 0x15, 1, 0, kHfSam, host.gun), HfHit(host, c[0], 0x15, 1001, 0, kHfSam, host.gun);
    HfHit(host, d[0], 0x14, 30, 0, kHfSam, host.gun), HfHit(host, e[0], 0x10, 239, 0, kHfSam, host.gun);
    run(60);
    Check(guest.harm.too_much == 3 && near_to(HfLife(guest, a[1]), 1000) && near_to(HfLife(guest, b[1]), 1000) && near_to(HfLife(guest, c[1]), 1000), "harm: more than that attack can do is refused");
    Check(guest.harm.unknown == 1 && near_to(HfLife(guest, d[1]), 1000), "harm: an attack his game does not have is refused");
    Check(near_to(HfLife(guest, e[1]), 761) && fabsf(guest.harm.highest - 239 / 30.0f) < 0.01f && guest.harm.highest_attack == 0x10, "harm: how far it went above the table is kept for the log");
    host.sam_x = 2000;
    HfHit(host, a[0], 0x10, 30, 0, kHfSam, host.gun);
    host.sam_x = 1000;
    run(60);
    Check(guest.harm.too_far == 1 && near_to(HfLife(guest, a[1]), 1000), "harm: from impossibly far away nobody is hit");

    PutF(guest.life[a[1]], 0x34, 1000), PutF(host.life[a[0]], 0x34, 1000);
    int lines = host.harm.sent;
    LONG given = guest.harm.given;
    for (int i = 0; i < 120; ++i) HfHit(host, a[0], 0x13, 0.5f, 0, kHfSam, host.gun, 1ull << 21), run(1);
    run(300);
    for (int more = 0; more < 10 && guest.harm.given - given != host.harm.sent - lines; ++more) run(30);
    Check(near_to(HfLife(host, a[0]), 940) && near_to(HfLife(guest, a[1]), 940) && host.harm.sent - lines <= 6 && guest.harm.given - given == host.harm.sent - lines, "harm: two seconds of fire are a handful of lines, and not one point of damage is lost");
    lines = host.harm.sent, PutF(host.life[c[0]], 0x34, 1000);
    for (int i = 0; i < 12; ++i) HfHit(host, b[0], 0x10, 30, 1, kHfSam, host.gun), HfHit(host, c[0], 0x10, 10, 0, kHfSam, host.gun), run(1);
    run(60);
    Check(near_to(HfLife(guest, b[1]), 1000 - 360) && near_to(HfMind(guest, b[1]), 988) && near_to(HfLife(guest, c[1]), 1000 - 120) && host.harm.sent - lines <= 6, "harm: quick shots at two people are gathered for each of them");
    HfHit(host, d[0], 0x12, 300, 0, kHfSam, host.gun, 1ull << 16);
    run(60);
    Check(near_to(HfLife(guest, d[1]), 700), "harm: the pellets of one shot, which the game has put together, cross as one hit");
    const float gas = HfMind(guest, e[1]);
    HfHit(host, e[0], 0x7A, 0, 5, kHfSam, host.gun);
    run(2);
    const uint16_t gas_number = 0x7A;
    host.part[e[0]][0x8CA] = 1, memcpy(host.part[e[0]] + 0x878, &gas_number, 2);
    for (int i = 0; i < 30; ++i) HfHit(host, e[0], 0x7A, 0, 0.2f, kHfSam, nullptr), run(1);
    host.part[e[0]][0x8CA] = 0;
    run(60);
    Check(near_to(HfMind(guest, e[1]), gas - 5) && host.harm.lasting == 30, "harm: gas that goes on by itself is told once; his game goes on with it");

    lines = host.harm.sent;
    for (int n : {0x23B, 0x23C, 0x240, 0x260, 0x284, 0x285, 0x2E0, 0x2FB, 0x5F, 0x337}) HfHit(host, a[0], n, 1, 1, kHfSam, host.gun);
    HfHit(host, a[0], 0x10, 0, 0, kHfSam, host.gun);
    run(60);
    Check(host.harm.sent == lines && host.harm.not_across == 10 && host.harm.no_damage == 1, "harm: aiming, a torch, and what does no damage are not told");
    HfHit(host, a[0], 0x23D, 0, 0, kHfSam, host.gun);
    run(60);
    Check(host.harm.sent == lines + 1 && host.harm.not_across == 10 && host.harm.no_damage == 1, "harm: running into him does no damage and is told all the same");
    HfHit(host, a[0], 0x23F, 0, 20, kHfSam, host.gun);
    run(60);
    const bool punch = Rd<uint16_t>(g_hf_last, 0xA8) == kPunch;
    HfHit(host, a[0], 0x8D, 0, 0, kHfSam, host.gun);
    run(60);
    Check(punch && host.harm.sent == lines + 3 && Rd<uint16_t>(g_hf_last, 0xA8) == 0x8D && near_to(HfMind(guest, a[1]), 980), "harm: a move for two arrives as a punch that does the same; a bola ties him up there too");

    const auto joint = [&](int j, int room) {
        Harm t = {};
        t.id = PlId(guest.w, g[2]), t.attack = 0x10, t.hits = 1, t.life = 1, t.part = j;
        HfUse(guest), memcpy(guest.model[g[2]] + 0x58, &room, 4);
        guest.harm.shared.in[0] = t, guest.harm.shared.ins = 1;
        const int n = HarmBefore(guest.harm, guest.part[g[2]]);
        Call<void>(kHarmRun, static_cast<BYTE*>(guest.part[g[2]]), 0.016f);
        return n == 1 ? Rd<int>(g_hf_last, 0x1C) : -9;
    };
    Check(joint(59, 60) == 59 && joint(60, 60) == -1 && joint(5, 5) == -1 && joint(-1, 60) == -1 && joint(3, 0) == -1, "harm: a joint his model does not have is none: the game would look it up without asking");

    static BYTE sams_part[0x1900], sams_life[0x100];
    memcpy(sams_part, guest.part[g[2]], sizeof(sams_part)), memcpy(sams_life, guest.life[g[2]], sizeof(sams_life));
    Put(sams_part, 0, reinterpret_cast<uint64_t>(img + 0x3358248)), Put(sams_part, 0x48, reinterpret_cast<uint64_t>(guest.sam)), Put(sams_part, 0x168, reinterpret_cast<uint64_t>(sams_life));
    Harm forged = {};
    forged.id = kHfSam, forged.attack = 0x10, forged.hits = 1, forged.life = 50;
    guest.harm.shared.in[0] = forged, guest.harm.shared.ins = 1;
    HfUse(guest);
    const bool never = !HarmBefore(guest.harm, sams_part) && !Rd<int>(sams_part, 0x60) && guest.harm.shared.ins == 1;
    guest.harm.shared.ins = 0;
    const LONG seen = guest.harm.seen;
    BYTE* const one_hit = static_cast<BYTE*>(calloc(1, 0x100));
    one_hit[0xFA] = 1, Put(one_hit, 0xB0, kHfSam);
    const int single = 1;
    memcpy(sams_part + 0x60, &single, 4), Put(sams_part, 0x68, reinterpret_cast<uint64_t>(one_hit));
    HarmBefore(guest.harm, sams_part);
    free(one_hit);
    Check(never && guest.harm.seen == seen && guest.harm.kinds == 1 && guest.harm.other_kind[0] == 0x3358248, "harm: whoever is no bandit is never hit and never told, so no player either; my hits on them are counted by kind");

    {
        static BYTE thrown[0x400];
        const auto dice = g_pk_seed;
        for (HfPc* p : pc) HfAttack(*p, 0x292, 0, 12, 0);
        run(30);
        const float mind_host = HfMind(host, h[5]), mind_guest = HfMind(guest, g[5]);
        const LONG host_seen = host.harm.seen;
        HfHit(guest, g[5], 0x292, 0, 12, kHfSam, thrown), run(120);
        Check(near_to(HfMind(guest, g[5]), mind_guest - 12) && near_to(HfMind(host, h[5]), mind_host - 12) && host.harm.seen == host_seen, "harm: a case the guest throws hits the same enemy on the PC that decides for him, once");
        HfHit(host, h[5], 0x292, 0, 12, kHfHim, thrown), run(60);
        Check(near_to(HfMind(guest, g[5]), mind_guest - 12), "harm: a hit in the other Sam's name is not told on");
        g_pk_seed = dice;
    }

    guest.asleep = true;
    const int late_before = guest.harm.late;
    const float life_was = HfLife(guest, g[2]);
    HfHit(host, h[2], 0x10, 30, 0, kHfSam, host.gun);
    run(60);
    const bool waits = guest.harm.shared.ins == 1 && guest.harm.late == late_before;
    run(180);
    const bool dropped = !guest.harm.shared.ins && guest.harm.late == late_before + 1;
    guest.asleep = false;
    run(30);
    Check(waits && dropped && near_to(HfLife(guest, g[2]), life_was), "harm: a hit on one who is not updated waits three seconds and is then dropped, not given late");
    {
        guest.asleep = paused = true;
        const float l = HfLife(guest, g[1]);
        const int late_was = guest.harm.late;
        const int asked_was = guest.harm.asked;
        HfHit(host, h[1], 0x10, 30, 0, kHfSam, host.gun);
        run(400);
        Check(guest.harm.asked == asked_was && !(HfBits(guest, g[1]) >> 6 & 1), "harm: while his game stands still nobody is asked to step");
        guest.asleep = paused = false;
        run(30);
        Check(near_to(HfLife(guest, g[1]), l - 30) && guest.harm.late == late_was, "harm: a hit that comes while his game is paused waits until it goes on");
    }
    plays = false;
    run(2);
    const LONG noted = host.harm.seen;
    const float host_was = HfLife(host, h[2]);
    HfHit(host, h[2], 0x10, 30, 0, kHfSam, host.gun);
    run(60);
    const bool quiet = host.harm.seen == noted && !host.harm.running && !host.harm.shared.outs && near_to(HfLife(host, h[2]), host_was - 30);
    plays = true;
    run(60);
    Check(quiet && near_to(HfLife(guest, g[2]), life_was), "harm: with nobody there nothing is noted, my game hits as ever, and nothing of it is told later");
    guest.asleep = true;
    HfHit(host, h[2], 0x10, 30, 0, kHfSam, host.gun);
    run(60), plays = false, run(1), guest.asleep = false, plays = true, run(30);
    Check(near_to(HfLife(guest, g[2]), life_was) && !guest.harm.shared.ins, "harm: what still waits when the other one goes is dropped");
    open = false;
    HfHit(host, h[2], 0x10, 30, 0, kHfSam, host.gun);
    run(30);
    for (int i = 0; i < 2; ++i) ForgetTables(&out[i], false), ForgetTables(&in_[i], true), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
    open = true;
    run(60);
    const bool old = near_to(HfLife(guest, g[2]), life_was);
    HfHit(host, h[2], 0x10, 30, 0, kHfSam, host.gun);
    run(60);
    Check(old && near_to(HfLife(guest, g[2]), life_was - 30) && sound, "harm: after a new meeting only what happens from then on is told");

    const LONG full = host.harm.full;
    for (int i = 0; i < 40; ++i) HfHit(host, h[2], 0x10, 1, 0, kHfSam, host.gun);
    run(60);
    Check(host.harm.full == full + 8 && near_to(HfLife(guest, g[2]), life_was - 30 - 32), "harm: more hits in one step than there is room for: the rest is counted, and nothing breaks");
    for (int i = 0; i < 200; ++i) {
        host.harm.mine[host.harm.count % kHarmSlots] = {};
        ++host.harm.count;
    }
    const LONG refused = guest.harm.refused;
    run(30);
    Check(sound && guest.harm.refused == refused && out[0].skipped >= 200 && !guest.harm.lost, "harm: a list that ran over is skipped, not told twice");

    Harm good = {};
    good.name = 1, good.spot.lo = 1, good.kind = 1 | 6 << 8, good.area = 200, good.attack = 0x10, good.hits = 1, good.life = 5, good.dir[0] = 1, good.part = -1;
    int through = 0;
    const auto bad = [&](auto change) { Harm t = good; change(t), through += GoodHarm(t); };
    bad([](Harm& t) { t.name = 0; }), bad([](Harm& t) { t.spot = {}; }), bad([](Harm& t) { t.kind = 0; }), bad([](Harm& t) { t.kind = 1 | 9 << 8; }), bad([](Harm& t) { t.attack = 0; });
    bad([](Harm& t) { t.attack = 0x23B; }), bad([](Harm& t) { t.attack = 0x9999; }), bad([](Harm& t) { t.hits = 0; }), bad([](Harm& t) { t.hits = 999; }), bad([](Harm& t) { t.life = -5; });
    bad([](Harm& t) { t.life = NAN; }), bad([](Harm& t) { t.mind = INFINITY; }), bad([](Harm& t) { t.life = 0; }), bad([](Harm& t) { t.all = 9; }), bad([](Harm& t) { t.dir[0] = 40; });
    bad([](Harm& t) { t.shove[1] = NAN; }), bad([](Harm& t) { t.place[2] = 60; }), bad([](Harm& t) { t.from[0] = NAN; }), bad([](Harm& t) { t.part = -7; }), bad([](Harm& t) { t.marks = 9 << 8; });
    bad([](Harm& t) { t.force[3] = INFINITY; });
    Check(GoodHarm(good) && !through, "harm: a line that makes no sense is refused");
    const float then = HfLife(guest, g[2]);
    HfUse(host);
    const Person* const p1 = PersonOfId(host.people.mine, PlId(host.w, h[2]));
    Harm real = good;
    if (p1) real.name = p1->name, real.spot = p1->spot, real.kind = p1->kind;
    real.from[0] = 1000, real.from[1] = 50;
    for (int i = 0; i < 3; ++i) {
        Harm t = real;
        if (i == 1) t.life = NAN;
        host.harm.mine[host.harm.count % kHarmSlots] = t, ++host.harm.count;
    }
    run(60);
    Check(sound && guest.harm.refused == refused + 1 && near_to(HfLife(guest, g[2]), then - 10), "harm: one line that makes no sense does not stop those before and after it");

    const auto kept_original = g_harm_hook.call_original;
    HfUse(guest);
    g_harm_hook.call_original = reinterpret_cast<void*>(&HfRan);
    g_harm.dead = 0, g_harm.running = 0;
    const LONG hook_seen = g_harm.seen;
    HfHit(guest, g[2], 0x10, 1, 0, kHfSam, guest.gun);
    HarmRunHook(guest.part[g[2]], 0.25f);
    const bool passes = g_hf_ran == guest.part[g[2]] && g_hf_step == 0.25f && g_harm.seen == hook_seen;
    g_harm.running = 1;
    Harm last = {};
    last.id = PlId(guest.w, g[2]), last.attack = 0x10, last.hits = 1, last.all = 2, last.part = -1;
    g_harm.shared.in[0] = last, g_harm.shared.ins = 1;
    HfHit(guest, g[2], 0x10, 1, 0, kHfSam, guest.gun);
    HarmRunHook(guest.part[g[2]], 0.5f);
    Check(passes && g_harm.seen == hook_seen + 1 && g_harm.given == 1 && g_harm.downed == 1 && g_hf_step == 0.5f && !Rd<int>(guest.part[g[2]], 0x60),
          "harm: the hook hands on what it was given; it notes and gives only while the other one is there");
    {
        g_harm.as = static_cast<LONG64>(kHisSam), g_harm.shared.in[0] = last, g_harm.shared.ins = 1, g_harm_hook.call_original = reinterpret_cast<void*>(&HfRan);
        g_hf_told = {}, HarmRunHook(guest.part[g[2]], 0.5f);
        const bool told_him = g_hf_told.n == 1 && g_hf_told.who == kHisSam && g_harm.remembered == 1;
        Put(img + kBanditHarm, 0x388, reinterpret_cast<uint64_t>(+[](BYTE*, BYTE*, int) { *reinterpret_cast<volatile int*>(0x10) = 1; })), g_harm.shared.in[0] = last, g_harm.shared.ins = 1;
        const LONG given_was = g_harm.given;
        HarmRunHook(guest.part[g[2]], 0.5f);
        const bool only_that = g_harm.alarm_dead == 1 && !g_harm.dead && g_harm.given == given_was + 1;
        g_harm.shared.in[0] = last, g_harm.shared.ins = 1, HarmRunHook(guest.part[g[2]], 0.5f);
        Check(told_him && only_that && g_harm.given == given_was + 2, "harm: a fault while they are told of it switches only that off; his hits go on");
        Put(img + kBanditHarm, 0x388, reinterpret_cast<uint64_t>(&HfRemember));
        static char text[2][1100];
        static int lines_out;
        const auto log_was = g_log_now;
        g_log_now = [](const char* form, ...) { va_list a; va_start(a, form), _vsnprintf_s(text[lines_out++ == 2], 1100, _TRUNCATE, form, a), va_end(a); };
        LogHarm(), g_log_now = log_was;
        Check(lines_out == 3 && strstr(text[1], "ALARM OFF AFTER A FAULT") && strstr(text[1], "remember him") && strlen(text[1]) < 800 && strlen(text[0]) < 800, "harm: the log says how his hits came in, and who was told of them");
    }
    static Line line;
    Line* const play_was = g_net.play;
    const auto line_was = line.state;
    const bool two_was = g_two_pcs, open_was = g_pair.open, apart = g_apart;
    BYTE* const model_was = reinterpret_cast<BYTE*>(g_echo.sam_model);
    const LONG64 bits_was = g_echo.s.bits0;
    const bool people_was = g_people.on, leaving_was = g_body.leaving;
    static BYTE some_model[8];
    line.state = LineState::Open, line.ready = true, g_net.play = &line, g_pair.open = true, g_echo.sam_model = reinterpret_cast<decltype(g_echo.sam_model)>(some_model), g_echo.s.bits0 = 0;
    g_people.on = true, g_body.leaving = false, g_harm.on = true, g_leave.phase = LeavePhase::Idle;
    const auto runs = [&](bool world) { return HarmStep(world), g_harm.running != 0; };
    g_two_pcs = true;
    const bool yes = runs(true), outside = runs(false);
    runs(true), g_leave.phase = LeavePhase::Clear;
    const bool while_leaving = runs(true);
    g_leave.phase = LeavePhase::Idle, runs(true), line.state = LineState::Calling;
    const bool no_line = runs(true);
    line.state = LineState::Open, runs(true), g_echo.s.bits0 = 1ll << 3;
    const bool in_scene = runs(true);
    g_echo.s.bits0 = 0, runs(true), g_two_pcs = false, g_apart = true;
    const bool one_pc = runs(true);
    g_two_pcs = true, g_apart = apart;
    Check(yes && !outside && !while_leaving && !no_line && !in_scene && !one_pc && g_harm.his_id == kHfHim,
          "harm: only with a second PC on the line, in the world, and never from the moment Disconnect is pressed; with one PC never");
    runs(true);
    static BYTE broken[0x1900];
    Put(broken, 0x48, 0x10), g_hf_ran = nullptr;
    g_harm_hook.call_original = reinterpret_cast<void*>(+[](BYTE* p, float s) { g_hf_ran = p, g_hf_step = s; });
    HarmRunHook(broken, 0.125f);
    const bool fenced = g_harm.dead == 1 && g_hf_ran == broken && g_hf_step == 0.125f && !g_people.dead;
    g_hf_ran = nullptr, HarmRunHook(guest.part[g[2]], 0.25f);
    Check(fenced && g_hf_ran && !runs(true), "harm: a fault in it switches only this off; the game's own step still runs, then and after");

    g_harm = {}, g_harm_hook.call_original = kept_original;
    line.state = line_was, g_net.play = play_was, g_pair.open = open_was, g_two_pcs = two_was, g_apart = apart, g_echo.s.bits0 = bits_was, g_people.on = people_was, g_body.leaving = leaving_was;
    g_echo.sam_model = reinterpret_cast<decltype(g_echo.sam_model)>(model_was);
    g_echo.sam_entity = static_cast<decltype(g_echo.sam_entity)>(sam_was), g_body.entity = static_cast<BYTE*>(body_was);
    for (int i = 0; i < 194; ++i) Put(img + kBanditHarm, i * 8, reinterpret_cast<uint64_t>(slots[i]));
    for (int i = 0; i < 4; ++i) PutBack(img + stands[i], keep[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(globals[i], kept[5 + i]);
    for (int i = 0; i < 5; ++i) SetGlobal(goes[i].at, kept[i]);
}
