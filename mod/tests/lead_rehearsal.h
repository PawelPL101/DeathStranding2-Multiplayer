#pragma once

constexpr int kLdMost = 32, kLdJoints = 160;
struct LdWorld : PlWorld {
    alignas(32) BYTE mover[kLdMost][0x10E0], brain[kLdMost][0x5600], model[kLdMost][0x3E0], mind[kLdMost][0x60], victim[kLdMost][0x60], order[kLdMost][0x5000], damage[kLdMost][0x100];
    float joint[kLdMost][2][kLdJoints * 12];
    int joints[kLdMost], teleports[kLdMost], plans[kLdMost], acts[kLdMost], steps[kLdMost], shots[kLdMost];
    bool plan[kLdMost], skips[kLdMost], down_pose[kLdMost];
    double goal[kLdMost][2], speed[kLdMost], phase[kLdMost];
    int seed;
};
static uint32_t LdAny() {
    static uint32_t v = 4711;
    return v = v * 1664525 + 1013904223, v >> 8;
}
static LdWorld *g_ld, g_ld_host, g_ld_guest;
static float g_ld_dt = 1 / 60.0f;
static uint64_t g_ld_mover_table[0x60], g_ld_order_table[0x40], g_ld_plugin_table[0x40], g_ld_damage_table[0x20], g_ld_plugin[2];
static int LdOf(const void* p, const void* first, size_t each) {
    const uintptr_t at = reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(first);
    return at < each * kLdMost ? static_cast<int>(at / each) : -1;
}
template <class T, size_t N> static int LdIn(const void* p, const T (&list)[kLdMost][N]) { return LdOf(p, list, sizeof(list[0])); }
static int LdBody(const void* p) { return LdOf(p, g_ld->body, sizeof(g_ld->body[0])); }
static void* LdPart(void* parts, const void* type) {
    const int i = LdBody(static_cast<BYTE*>(parts) - 0xA0);
    const uint32_t t = static_cast<uint32_t>(static_cast<const BYTE*>(type) - g_echo.base);
    if (i < 0) return nullptr;
    return t == kTypeNpcLow ? g_ld->low[i] : t == kTypeGroundMover ? g_ld->mover[i] : t == kTypeBrain ? g_ld->mind[i] : t == kTypeVictim ? g_ld->victim[i] : t == kTypeBanditDamage ? g_ld->damage[i] : nullptr;
}
static void LdPut(BYTE* body, const BYTE* to) { memcpy(body + 0xE8, to, 0x40); }
static void LdTeleport(BYTE* body, const BYTE* to, bool, bool) {
    const int i = LdBody(body);
    memcpy(body + 0xE8, to, 0x40), ++g_ld->teleports[i];
    memcpy(g_ld->mover[i] + 0xC38, to, 0x40);
    g_ld->plan[i] = false, g_ld->speed[i] = 0, g_ld->brain[i][0x20] = 1;
}
static bool LdYes(void*) { return true; }
static void* LdOrder(BYTE* mover) { return g_ld->order[LdIn(mover, g_ld->mover)]; }
static void LdFeet(void*, BYTE*, float) {}
static void LdNothing() {}
static void LdPlan(BYTE* brain) {
    const int i = LdIn(brain, g_ld->brain);
    ++g_ld->plans[i];
    if (g_ld->plan[i]) return;
    g_ld->plan[i] = true, g_ld->seed = g_ld->seed * 1103515245 + 12345;
    const double turn = (g_ld->seed >> 8 & 1023) * 0.00613;
    g_ld->goal[i][0] = Rd<double>(g_ld->body[i], 0xE8) + cos(turn) * 60, g_ld->goal[i][1] = Rd<double>(g_ld->body[i], 0xF0) + sin(turn) * 60;
}
static void LdSkills(BYTE* skills, float) {
    const int i = LdIn(skills - 0x4CF0, g_ld->brain);
    ++g_ld->acts[i], g_ld->shots[i] += g_ld->plan[i], g_ld->speed[i] = g_ld->plan[i] && !g_ld->down_pose[i] ? 1.6 : 0;
}
static void LdMoves(BYTE* mover, float dt) {
    const int i = LdIn(mover, g_ld->mover);
    BYTE* const body = g_ld->body[i];
    if (Rd<void*>(mover, 0xC30)) LdPut(body, mover + 0xC38);
    double d[2], len = 0;
    for (int k = 0; k < 2; ++k) d[k] = g_ld->goal[i][k] - Rd<double>(body, 0xE8 + k * 8), len += d[k] * d[k];
    len = sqrt(len);
    if (len < 1) g_ld->plan[i] = false;
    if (g_ld->speed[i] > 0 && len >= 1) {
        for (int k = 0; k < 2; ++k) PutD(body, 0xE8 + k * 8, Rd<double>(body, 0xE8 + k * 8) + d[k] / len * g_ld->speed[i] * dt);
        const float c = static_cast<float>(d[0] / len), s = static_cast<float>(d[1] / len), turn[9] = {c, s, 0, -s, c, 0, 0, 0, 1};
        memcpy(body + 0x100, turn, 36), g_ld->phase[i] += dt * 4;
    }
    if (Rd<void*>(mover, 0xC30)) memcpy(mover + 0xC38, body + 0xE8, 0x40);
    ++g_ld->steps[i];
}
static void LdJoint(const LdWorld& w, int i, int j, float* o) {
    const double a = w.down_pose[i] ? 1.2 + 0.01 * j : sin(w.phase[i] + j * 0.3) * 0.5 + 0.1;
    const float axis = j % 2 ? 0.6f : 0.0f;
    memset(o, 0, 48), o[0] = static_cast<float>(sin(a / 2)) * (1 - axis), o[1] = static_cast<float>(sin(a / 2)) * sqrtf(1 - (1 - axis) * (1 - axis)), o[3] = static_cast<float>(cos(a / 2));
    o[4] = j == 1 ? 0.0f : 0.07f + 0.001f * static_cast<float>(j), o[5] = -0.01f, o[6] = j == 1 ? w.down_pose[i] ? 0.15f : static_cast<float>(0.96 + 0.03 * sin(w.phase[i] * 2)) : 0.0f;
    o[8] = o[9] = o[10] = 1 + 0.001f * static_cast<float>(i);
}
static void LdGraph(BYTE* model, float dt) {
    const int i = LdIn(model, g_ld->model), n = g_ld->joints[i];
    float* const to = Rd<float*>(PoseOf(model), 0x30);
    for (int j = 0; j < n; ++j) LdJoint(*g_ld, i, j, to + j * 12);
    BYTE msg[0x40] = {};
    memcpy(msg + 0x20, &dt, 4);
    Call<void>(kMoverMoves, static_cast<void*>(g_ld->mover[i]), static_cast<void*>(msg));
}
static int g_ld_matrices = 0;
static void LdMatrices(BYTE*, int, int) { ++g_ld_matrices; }
static int LdAdd(LdWorld& w, uint32_t n, double x, double y, int type, int joints) {
    g_ld = &w;
    const int i = PlAdd(w, 0x100 + n, 0xA00 + n, x, type, 7 + static_cast<int>(n) + (&w == &g_ld_guest ? 500 : 0)), up = 1;
    BYTE* const b = w.body[i];
    const float turn[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, one = 1;
    PutD(b, 0xF0, y), memcpy(b + 0x100, turn, 36), Put(b, 0xC0, reinterpret_cast<uint64_t>(w.mover[i])), Put(b, 0xC8, reinterpret_cast<uint64_t>(w.model[i]));
    memcpy(w.low[i] + 0x2D8, &up, 4), Put(w.low[i], 0x48, reinterpret_cast<uint64_t>(b));
    static BYTE res[0x1000];
    Put(w.mover[i], 0, reinterpret_cast<uint64_t>(g_ld_mover_table)), Put(w.mover[i], 0x30, reinterpret_cast<uint64_t>(res)), Put(w.mover[i], 0x48, reinterpret_cast<uint64_t>(b)), w.mover[i][0x68] = 1;
    Put(w.mover[i], 0x60, reinterpret_cast<uint64_t>(g_ld_mover_table)), Put(w.mover[i], 0xC10, reinterpret_cast<uint64_t>(g_ld_plugin)), memcpy(w.mover[i] + 0xC38, b + 0xE8, 0x40), memcpy(w.mover[i] + 0xCC4, &one, 4);
    if (n % 2) Put(w.mover[i], 0xC30, 0x1234);
    Put(w.brain[i], 0, reinterpret_cast<uint64_t>(g_echo.base + kBrainVtable)), Put(w.brain[i], 0x4DD0, 1), Put(w.brain[i], 0x4D00, reinterpret_cast<uint64_t>(w.order[i])), Put(w.mind[i], 0x50, reinterpret_cast<uint64_t>(w.brain[i]));
    Put(w.order[i], 0, reinterpret_cast<uint64_t>(g_ld_order_table)), Put(w.order[i], 8, reinterpret_cast<uint64_t>(b));
    Put(w.model[i], 0, reinterpret_cast<uint64_t>(g_echo.base + kSkinnedModelVtable)), Put(w.model[i], 0x48, reinterpret_cast<uint64_t>(b));
    for (int k = 0; k < 2; ++k) Put(w.model[i], 0xD0 + k * 0xB0 + 0x30, reinterpret_cast<uint64_t>(w.joint[i][k])), Put(w.model[i], 0xD0 + k * 0xB0 + 0x38, reinterpret_cast<uint64_t>(w.joint[i][k] + joints * 12));
    Put(w.damage[i], 0, reinterpret_cast<uint64_t>(g_ld_damage_table)), Put(w.damage[i], 0x48, reinterpret_cast<uint64_t>(b));
    w.joints[i] = joints, w.phase[i] = n + (&w == &g_ld_guest ? 2.5 : 0);
    return i;
}
static void LdUpdate(LdWorld& w) {
    g_ld = &w, PlUse(w);
    BYTE msg[0x40] = {};
    memcpy(msg + 0x1C, &g_ld_dt, 4);
    for (int i = 0; i < w.count; ++i) {
        if (!w.row[i]) continue;
        Call<void>(kBrainPlans, static_cast<void*>(w.brain[i]), static_cast<void*>(msg));
        reinterpret_cast<void (*)(void*, float)>(g_echo.base + kBrainActs)(w.brain[i], g_ld_dt);
        if (w.skips[i]) continue;
        Call<void>(kMoverStep, static_cast<void*>(w.mover[i]), static_cast<void*>(msg));
        const int index = Rd<int>(w.model[i], 0x230) ^ 1;
        memcpy(w.model[i] + 0x230, &index, 4);
        AnimateHook(w.model[i], g_ld_dt);
    }
}
struct LdAir {
    BYTE data[1200];
    int bytes;
    LONG64 due;
};
static LdAir g_ld_air[2][512];
struct LdPast {
    LONG64 time;
    float at[kLdMost][3], phase[kLdMost];
};
static LdPast g_ld_past[256];
static float LdAngle(const float* a, const float* b) {
    const float d = fabsf(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]);
    return 2 * acosf(d > 1 ? 1 : d) * 57.3f;
}

static void ListsRehearsal() {
    static Tables all;
    memset(static_cast<void*>(&all), 0, sizeof(all));
    SetTables(&all, Played());
    const struct { const char* what; const void* first; } parts[] = {
        {"people", g_people.his}, {"names", g_names.his}, {"hits on them", g_harm.his}, {"hits on me", g_hurt.his}, {"poses", g_lead.his}, {"bones", g_lead.his_bones},
        {"owners", g_owners.his}, {"ship", g_ship.his}, {"rope", g_rope.his}, {"roads", g_roads.his}, {"events", g_happens.his}, {"enemies' shots", g_volleys.his}};
    bool every = all.tables <= kTables;
    for (const auto& p : parts) {
        int times = 0;
        for (int i = 0; i < all.tables; ++i) times += all.table[i].first == p.first;
        if (times != 1) printf("     (%s: %d lists)\n", p.what, times), every = false;
    }
    Check(every, "lists: every part has a list of its own on the line between the two PCs");
}

static void LeadRehearsal(BYTE* img) {
    ListsRehearsal();
    float worst_turn = 0, worst_way = 0, worst_bone = 0;
    const auto any = [] { return static_cast<float>(LdAny() % 20001) / 10000 - 1; };
    for (int n = 0; n < 20000; ++n) {
        float q[4] = {any(), any(), any(), any()}, r[4], t[9], back[4], p[3], s[3];
        const float len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
        if (len < 0.1f) continue;
        for (float& v : q) v /= len;
        UnpackTurn(PackTurn(q), r), worst_turn = LdAngle(q, r) > worst_turn ? LdAngle(q, r) : worst_turn;
        QuatToTurn(q, t), TurnToQuat(t, back), worst_way = LdAngle(q, back) > worst_way ? LdAngle(q, back) : worst_way;
        for (float& v : p) v = any() * (n % 2 ? 1.2f : 0.2f);
        UnpackBone(PackBone(p), s);
        for (int k = 0; k < 3; ++k) worst_bone = fabsf(p[k] - s[k]) > worst_bone ? fabsf(p[k] - s[k]) : worst_bone;
    }
    const float none[4] = {NAN, 0, 0, 1}, big[3] = {1e30f, NAN, 5};
    float r[4], b[3];
    UnpackTurn(PackTurn(none), r), UnpackBone(PackBone(big), b);
    if (worst_turn >= 0.35f || worst_way >= 0.15f || worst_bone >= 0.0014f) printf("      led: turn %.3f, way %.3f, bone %.5f\n", worst_turn, worst_way, worst_bone);
    Check(worst_turn < 0.35f && worst_way < 0.15f && worst_bone < 0.0014f && Finite(r[0]) && Finite(r[3]) && Finite(b[0]) && Finite(b[1]), "led: a turn comes over to a third of a degree and a joint's place to a millimetre and a half, and what is no number becomes one");
    bool finite = true;
    for (int n = 0; n < 5000; ++n) {
        const uint32_t w = LdAny() << 16 ^ LdAny();
        UnpackTurn(w, r), UnpackBone(w, b);
        for (float v : r) finite = finite && fabsf(v) <= 1.0001f;
        for (float v : b) finite = finite && fabsf(v) < 26;
    }
    LeadPose good = {};
    good.name = 5, good.what = 80 << 8, good.time = 9;
    int through = 0;
    const auto bad = [&](auto change) { LeadPose y = good; change(y), through += GoodLeadPose(y); };
    bad([](LeadPose& y) { y.at[1] = 200000000; }), bad([](LeadPose& y) { y.name = 0; }), bad([](LeadPose& y) { y.what = 80 << 8 | 7; }), bad([](LeadPose& y) { y.what = 0; }), bad([](LeadPose& y) { y.what = 5000 << 8; }), bad([](LeadPose& y) { y.time = 0; });
    bad([](LeadPose& y) { y.what |= 0x80; });
    LeadPose known_bits = good;
    known_bits.what |= kPoseRides | kPoseFalls | kPoseBound;
    Check(finite && GoodLeadPose(good) && GoodLeadPose(known_bits) && !through, "led: whatever words come, they are a turn and a place that a body can have; and what makes no sense is refused");

    PreparePeople(), PreparePuppets();
    NearPage page;
    bool ready = page.Allocate(img, 0x10000000);
    const uint64_t code_was = Rd<uint64_t>(img, kMoverStep);
    page.used = 0, PrepareLead(page), ready = ready && g_lead.on;
    bool off = true;
    for (uint32_t at : {kMoverStep + 11, 0x1CA3335u, kMoverMoves + 9, 0x1CA3AC4u, kBrainPlans + 12, 0x37BEE4u, kBrainActs + 12, 0x18BAAE7u, 0x1CB62E7u, 0x1CB62FEu, 0x81B769u, 0x7408F8u, 0x1CF7308u, 0x5774F4u, kBrainVtable + 0x29, kBrainVtable + 0xB1}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        page.used = 0, PrepareLead(page), off = off && !g_lead.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    Check(ready && off, "led: the game's code is as it was read; one byte that differs, and only this part stays off");
    const bool apart_was = g_want_apart;
    page.used = 0, PrepareLead(page), page.Seal(), g_want_apart = false, OpenLead();
    const bool alone = !g_lead.on && Rd<uint64_t>(img, kMoverStep) == code_was;
    DWORD rw;
    VirtualProtect(page.mem, NearPage::kSize, PAGE_READWRITE, &rw);
    page.used = 0, PrepareLead(page), page.Seal(), g_want_apart = true, OpenLead();
    Check(alone && g_lead.on && Rd<uint64_t>(img, kMoverStep) != code_was, "led: its hooks go in only with another PC");

    const struct { uint32_t at; const void* fn; } locks[] = {{0x2C173C0, reinterpret_cast<const void*>(&TryAcquireSRWLockExclusive)}, {0x2C173E8, reinterpret_cast<const void*>(&AcquireSRWLockExclusive)},
                                                            {0x2C173F0, reinterpret_cast<const void*>(&ReleaseSRWLockExclusive)}};
    const struct { uint32_t at; const void* fn; } stand[] = {
        {kFindComponent, reinterpret_cast<const void*>(&LdPart)}, {0x132740, reinterpret_cast<const void*>(&LdTeleport)}, {kPlaceEntity, reinterpret_cast<const void*>(&LdPut)},
        {kBuildModelSpace, reinterpret_cast<const void*>(&LdMatrices)}, {0x577540, reinterpret_cast<const void*>(&LdNothing)}, {0x577E00, reinterpret_cast<const void*>(&LdNothing)},
        {0x37B200, reinterpret_cast<const void*>(&LdNothing)}, {0x37B3F0, reinterpret_cast<const void*>(&LdNothing)}, {0x18BA7F0, reinterpret_cast<const void*>(&LdNothing)},
        {0x18BA8D0, reinterpret_cast<const void*>(&LdNothing)}, {0x18BAA50, reinterpret_cast<const void*>(&LdPlan)}, {0x576090, reinterpret_cast<const void*>(&LdNothing)},
        {0x18BC800, reinterpret_cast<const void*>(&LdNothing)}, {0x596E90, reinterpret_cast<const void*>(&LdSkills)}, {0x1618C0, reinterpret_cast<const void*>(&LdNothing)},
        {0x1CF6CF0, reinterpret_cast<const void*>(&LdNothing)}, {0x1CA3810, reinterpret_cast<const void*>(&LdNothing)}, {0x1CF70C0, reinterpret_cast<const void*>(&LdNothing)},
        {0x1CA3470, reinterpret_cast<const void*>(&LdNothing)}, {0x1CA3B30, reinterpret_cast<const void*>(&LdNothing)}, {0x1CA3DB0, reinterpret_cast<const void*>(&LdMoves)}};
    constexpr int kStands = static_cast<int>(ARRAYSIZE(stand));
    BYTE kept_locks[3][8], kept[2][8], code[kStands][14];
    memcpy(kept[0], img + kNpcManager, 8), memcpy(kept[1], img + 0x623DEB0, 8);
    for (int i = 0; i < 3; ++i) memcpy(kept_locks[i], img + locks[i].at, 8), SetGlobal(locks[i].at, locks[i].fn);
    for (int i = 0; i < kStands; ++i) memcpy(code[i], img + stand[i].at, 14), StandIn(stand[i].at, stand[i].fn);
    for (uint64_t& v : g_ld_mover_table) v = reinterpret_cast<uint64_t>(&LdYes);
    for (uint64_t& v : g_ld_order_table) v = reinterpret_cast<uint64_t>(&LdNothing);
    for (uint64_t& v : g_ld_plugin_table) v = reinterpret_cast<uint64_t>(&LdFeet);
    g_ld_mover_table[0x68 / 8] = reinterpret_cast<uint64_t>(img + 0x435C80), g_ld_mover_table[0x170 / 8] = reinterpret_cast<uint64_t>(&LdOrder), g_ld_plugin[0] = reinterpret_cast<uint64_t>(g_ld_plugin_table);
    void* const animate_was = g_echo.animate.call_original;
    g_echo.animate.call_original = reinterpret_cast<void*>(&LdGraph);

    LdWorld &host = g_ld_host, &guest = g_ld_guest;
    static People hp, gp;
    static Puppets hu, gu;
    static Lead hl;
    Lead& gl = g_lead;
    static Tables out[2], in[2];
    static Courier way[2], back[2];
    static BYTE empty[8];
    for (Tables* t : {&out[0], &out[1], &in[0], &in[1]})
        for (int k = 0; k < 19; ++k) {
            Table& e = t->table[k];
            e.first = empty, e.stride = 8, e.slots = 1, e.live = [](const Table&, const BYTE*, int, uint64_t* key) { return *key = 0, false; };
        }
    const auto wire = [&](Tables& t, People& p, bool his, Puppets& u, Lead& l) {
        t.tables = 17, SetPeopleTableAt(&t, his ? p.his : p.mine, &p), t.tables = 19, SetPuppetTableAt(&t, his ? u.his : u.mine, &u), SetLeadTableAt(&t, his ? l.his : l.mine, his ? l.his_bones : l.my_bones, &l);
        return t.tables == 28 && OpenTables(&t);
    };
    const bool wired = wire(out[0], hp, false, hu, hl) && wire(in[0], gp, true, gu, gl) && wire(out[1], gp, false, gu, gl) && wire(in[1], hp, true, hu, hl);
    for (int i = 0; i < 2; ++i) OpenCourier(&way[i]), OpenCourier(&back[i]);
    Check(wired, "led: lists 26 and 27 open, with the numbers before them that nobody uses");

    const LONG64 f = g_echo.freq, ahead = 777 * f;
    LONG64 now = 5000 * f, host_stood = 0;
    bool open = true, sound = true, world = true, leads = true, host_runs = true, calm = true, owners = false;
    double guest_x = 1040;
    int pasts = 0;
    memset(static_cast<void*>(g_ld_air), 0, sizeof(g_ld_air));
    const auto start = [&] {
        LeadIn stop = {};
        g_ld = &guest, LeadStep(gl, gp, stop);
        PlFresh(host), PlFresh(guest);
        for (LdWorld* w : {&host, &guest}) memset(static_cast<void*>(reinterpret_cast<BYTE*>(w) + sizeof(PlWorld)), 0, sizeof(LdWorld) - sizeof(PlWorld));
        host.seed = 11, guest.seed = 99, hp = {}, gp = {}, hu = {}, gu = {}, pasts = 0;
        Detour hooks[4];
        memcpy(static_cast<void*>(hooks), gl.hook, sizeof(hooks));
        static const Lead fresh;
        memcpy(static_cast<void*>(&hl), &fresh, sizeof(Lead)), memcpy(static_cast<void*>(&gl), &fresh, sizeof(Lead));
        memcpy(static_cast<void*>(gl.hook), hooks, sizeof(hooks)), gl.on = true;
        for (int i = 0; i < 2; ++i) ForgetTables(&out[i], false), ForgetTables(&in[i], true), ForgetCourier(&way[i]), ForgetCourier(&back[i]);
        memset(static_cast<void*>(g_ld_air), 0, sizeof(g_ld_air));
        open = world = leads = host_runs = calm = true, guest_x = 1040;
    };
    const auto one = [&](LdWorld& w, People& p, Puppets& u, Lead& l, double me, double him, bool host_side) {
        g_ld = &w, PlUse(w);
        const LONG64 mine = now + (host_side ? -host_stood : ahead);
        PeopleIn n = {};
        n.world = world, n.tells = true, n.plays = open, n.now = mine, n.area = 200, n.me[0] = me, n.me[1] = 50, n.him[0] = him, n.him[1] = 50;
        PeopleStep(p, n);
        LeadIn q = {};
        q.world = world && open, q.tells = host_side && leads, q.follows = !host_side && leads, q.sees = true, q.now = mine, q.calm = calm;
        memcpy(q.me, n.me, 24), memcpy(q.him, n.him, 24), q.cam[0] = me - 5, q.cam[1] = 50;
        q.me[2] = q.him[2] = q.cam[2] = 10;
        if (owners) q.tells = q.follows = leads, q.decides = !host_side, q.theirs = u.theirs;
        PuppetsStep(u, p, q);
        for (int i = 0; !host_side && i < w.count; ++i) SleepHere(w.damage[i]);
        if (!host_side) gl.ticked = Now();
        if (host_side || gl.on) LeadStep(l, p, q);
    };
    int lost_in = 4;
    const auto fly = [&](int side, const BYTE* p, int n) {
        if (n <= 0 || !(LdAny() % lost_in)) return;
        for (LdAir& a : g_ld_air[side])
            if (!a.bytes) return a.bytes = n, memcpy(a.data, p, static_cast<size_t>(n)), void(a.due = now + f * (30 + LdAny() % 30) / 1000);
    };
    struct Seen { int looks, led, off, near_by, far_off; double place, angle, jump, late; } seen = {};
    double before[kLdMost][2] = {}, when_before[kLdMost] = {};
    const auto look = [&] {
        for (int i = 0; i < guest.count; ++i) {
            const uint64_t id = PlId(guest, i);
            ++seen.looks;
            if (!Leads(id) || guest.skips[i]) { before[i][0] = 0; continue; }
            int there = -1;
            for (int k = 0; k < host.count; ++k) there = Rd<uint32_t>(host.low[k], 0x5C) == Rd<uint32_t>(guest.low[i], 0x5C) ? k : there;
            const Led* d = nullptr;
            for (const Led& x : gl.led) d = x.led && x.id == id ? &x : d;
            if (there < 0 || !d || d->w < 1 || now + ahead - d->led_since < f) continue;
            ++seen.led;
            const double x = Rd<double>(guest.body[i], 0xE8), y = Rd<double>(guest.body[i], 0xF0);
            double best = 1e9, turn = 0, late = 0;
            const float* const j = Rd<float*>(PoseOf(guest.model[i]), 0x30);
            for (int back_by = 0; back_by + 1 < pasts && back_by < 100; ++back_by) {
                const LdPast &a = g_ld_past[(pasts - 1 - back_by) % 256], &b2 = g_ld_past[(pasts - 2 - back_by) % 256];
                for (int part = 0; part < 4; ++part) {
                    const double w = part / 4.0, dx = a.at[there][0] * (1 - w) + b2.at[there][0] * w - x, dy = a.at[there][1] * (1 - w) + b2.at[there][1] * w - y;
                    LdWorld& z = host;
                    const double keep = z.phase[there];
                    z.phase[there] = a.phase[there] * (1 - w) + b2.phase[there] * w;
                    float o[12], most = 0;
                    for (int k : {0, 1, 7, 33}) LdJoint(z, there, k, o), most = LdAngle(o, j + k * 12) > most ? LdAngle(o, j + k * 12) : most;
                    z.phase[there] = keep;
                    const double sum = sqrt(dx * dx + dy * dy) + most * 0.01;
                    if (sum < best) best = sum, turn = most, late = static_cast<double>(now - a.time) / f + w / 60;
                }
            }
            const double place = best - turn * 0.01;
            seen.place = place > seen.place ? place : seen.place, seen.angle = turn > seen.angle ? turn : seen.angle, seen.late += late;
            const bool near_by = hypot(Rd<double>(host.body[there], 0xE8) - guest_x, Rd<double>(host.body[there], 0xF0) - 50) < 69;
            seen.near_by += near_by, (near_by ? seen.off : seen.far_off) += turn > 2.5;
            if (before[i][0]) {
                const double hop = sqrt((x - before[i][0]) * (x - before[i][0]) + (y - before[i][1]) * (y - before[i][1]));
                seen.jump = hop > seen.jump ? hop : seen.jump;
            }
            before[i][0] = x, before[i][1] = y, when_before[i] = late;
        }
    };
    const auto run = [&](double seconds) {
        for (int s = 0; s < static_cast<int>(seconds * 60 + 0.5); ++s) {
            now += f / 60;
            if (host_runs) {
                one(host, hp, hu, hl, 1000, guest_x, true), LdUpdate(host);
                LdPast& p = g_ld_past[pasts++ % 256];
                p.time = now;
                for (int i = 0; i < host.count; ++i) p.at[i][0] = static_cast<float>(Rd<double>(host.body[i], 0xE8)), p.at[i][1] = static_cast<float>(Rd<double>(host.body[i], 0xF0)), p.phase[i] = static_cast<float>(host.phase[i]);
            } else {
                host_stood += f / 60;
            }
            one(guest, gp, gu, gl, guest_x, 1000, false), LdUpdate(guest), look();
            for (int side = 0; side < 2 && open; ++side) {
                SendTables(&out[side], &way[side]);
                static BYTE packet[4096];
                for (int k = 0; k < 6; ++k) {
                    const int n = PutParcels(&way[side], now, f / 8, packet, 1149);
                    if (n <= 14) break;
                    fly(side, packet, n);
                }
                for (LdAir& a : g_ld_air[side])
                    if (a.bytes && a.due <= now) sound = GetParcels(&back[side], a.data, a.bytes, false, true) >= 0 && sound, a.bytes = 0;
                while (const Parcel* q = NextParcel(&back[side])) sound = TakeParcel(&in[side], q->data, q->bytes, side ? -ahead : ahead) && sound, Opened(&back[side]);
                const int a = PutParcels(&back[side], now, f / 8, packet, sizeof(packet));
                if (LdAny() % lost_in) GetParcels(&way[side], packet, a, true, false);
            }
        }
    };
    const auto x_of = [](LdWorld& w, int i) { return Rd<double>(w.body[i], 0xE8); };
    const auto far_apart = [&](int h, int g) { return hypot(x_of(host, h) - x_of(guest, g), Rd<double>(host.body[h], 0xF0) - Rd<double>(guest.body[g], 0xF0)); };
    const auto led = [&](int g) { return Leads(PlId(guest, g)); };
    int h[kLdMost], g[kLdMost];
    const auto camp = [&](int n) {
        start();
        for (int i = 0; i < n; ++i) h[i] = LdAdd(host, i, 1010 + i * 4, 40 + i % 5 * 5, i == 2 ? 3 : 5, i == 3 ? 150 : 90);
        for (int i = n - 1; i >= 0; --i) g[i] = LdAdd(guest, i, 1010 + i * 4 + (i % 3 == 0 ? 1.5 : i % 3 == 1 ? 0 : 9), 40 + i % 5 * 5, i == 2 ? 3 : 5, i == 3 ? 150 : 90);
    };
    const auto shots = [&] { int n = 0; for (int i = 0; i < guest.count; ++i) n += guest.shots[i]; return n; };

    camp(12), gl.on = false;
    run(20);
    double worst = 0;
    for (int i = 0; i < 12; ++i) worst = far_apart(h[i], g[i]) > worst ? far_apart(h[i], g[i]) : worst;
    printf("      led: without it the people of the two PCs are up to %.0f m apart after 20 s\n", worst);
    Check(worst > 20 && gu.same == 12, "led: in the pretend game each PC's people think for themselves, and without this part they part as in the real one");

    lost_in = 50;
    camp(12), run(20);
    const auto acted = [&] { int n = 0; for (int i = 0; i < guest.count; ++i) n += guest.acts[i] + guest.plans[i] + guest.steps[i]; return n; };
    const int shots5 = shots(), acted5 = acted(), begun = gl.taken;
    seen = {}, gl.apart = gl.moved = gl.wait = {};
    run(20);
    int all = 0;
    for (int i = 0; i < 12; ++i) all += led(g[i]);
    printf("      led: %d of 12 | place %.3f m, joints %.2f degrees at most (more than 2.5 in %.2f%%), biggest step %.3f m, shown %.0f ms late, %d looks nearer than 70 m | told apart %.2f m, at most %.2f | news %.0f ms, need %.0f ms\n", all, seen.place, seen.angle, 100.0 * seen.off / (seen.near_by + 1), seen.jump, seen.late * 1000 / (seen.led + 1), seen.near_by,
           gl.apart.Mean(), gl.apart.most, gl.wait.Mean() * 1000, gl.led[0].need * 1000);
    Check(sound && gl.now == 12 && all == 12 && begun == 12 && gl.taken == 12, "led: all twelve near the other player are led, begun once and never let go, over a line that loses one packet in fifty");
    Check(seen.led > 12000 && seen.near_by > 12000 && seen.place < 0.05 && seen.off * 20 < seen.near_by && seen.angle < 15, "led: each of them stands where the host's one stood a moment ago, to 5 cm, and in his pose, to 2.5 degrees in 19 of 20 looks nearer than 70 m");
    Check(seen.jump < 0.12 && seen.late < 0.5 * seen.led, "led: he walks smoothly between two messages, also after a lost packet (1.6 m in a second are 2.7 cm in a step), less than half a second late");
    Check(shots() == shots5 && acted() == acted5 && !gl.fought && gl.writes > 12000, "led: here his head makes no plan and does nothing, his feet take no step, and nothing in the game moves him against it");
    float own[12];
    LdJoint(guest, g[3], 140, own);
    Check(LdAngle(own, Rd<float*>(PoseOf(guest.model[g[3]]), 0x30) + 140 * 12) < 0.1f && fabsf(Rd<float*>(PoseOf(guest.model[g[5]]), 0x30)[8] - (1 + 0.001f * g[5])) < 1e-5f,
          "led: the last joints of somebody with 150 (his face) are left to his own game, and so is the size of each");

    camp(3), PutD(guest.body[g[1]], 0xE8, 1300), memcpy(guest.mover[g[1]] + 0xC38, guest.body[g[1]] + 0xE8, 0x40), PutD(host.body[h[0]], 0xE8, 1160), memcpy(host.mover[h[0]] + 0xC38, host.body[h[0]] + 0xE8, 0x40);
    PutD(guest.body[g[0]], 0xE8, 1160), memcpy(guest.mover[g[0]] + 0xC38, guest.body[g[0]] + 0xE8, 0x40);
    run(2);
    const bool waits = !led(g[1]) && gl.no[static_cast<int>(LeadNo::Waits)] == 2;
    run(3);
    if (!waits) printf("      led: waits %d, far %d, led %d\n", gl.no[static_cast<int>(LeadNo::Waits)], gl.no[static_cast<int>(LeadNo::Far)], gl.now);
    printf("      led: jumped %d seen %d, apart %.2f\n", gl.jumped, gl.jumped_seen, far_apart(h[1], g[1]));
    Check(waits && led(g[1]) && gl.jumped_seen >= 1 && far_apart(h[1], g[1]) < 1.5, "led: who would have to jump before my eyes waits three seconds to be out of sight, then jumps once");
    Check(led(g[0]), "led: 120 m from me he is led too (until build 63 that ended at 100 m)");
    camp(1), guest_x = 1005;
    PutD(host.body[h[0]], 0xE8, 1283), memcpy(host.mover[h[0]] + 0xC38, host.body[h[0]] + 0xE8, 0x40), PutD(guest.body[g[0]], 0xE8, 1283), memcpy(guest.mover[g[0]] + 0xC38, guest.body[g[0]] + 0xE8, 0x40);
    run(5);
    Check(!led(g[0]) && gl.no[static_cast<int>(LeadNo::Far)] == 1 && guest.plans[g[0]] > 200, "led: more than 265 m from me he lives his own life");

    camp(8), run(4);
    const int before_end[2] = {guest.teleports[g[0]], guest.teleports[g[1]]}, held_shots = shots();
    const double end_x[2] = {x_of(guest, g[0]), x_of(guest, g[1])}, end_y[2] = {Rd<double>(guest.body[g[0]], 0xF0), Rd<double>(guest.body[g[1]], 0xF0)};
    host_runs = false, run(1.1);
    const bool still_led = gl.now > 0;
    run(0.5);
    const double off0 = hypot(x_of(guest, g[0]) - end_x[0], Rd<double>(guest.body[g[0]], 0xF0) - end_y[0]), off1 = hypot(x_of(guest, g[1]) - end_x[1], Rd<double>(guest.body[g[1]], 0xF0) - end_y[1]);
    Check(still_led && !gl.now && gl.freed[static_cast<int>(LeadNo::NoNews)] == 8 && off0 < 1.5 && off1 < 1.5 && guest.teleports[g[0]] == before_end[0] + 1 && guest.teleports[g[1]] == before_end[1] + 1,
          "led: when nothing has come for a second (the host's game stands still) all are let go where they stand, each set down once by the game's own function");
    const double x0 = x_of(guest, g[0]);
    run(5);
    Check(shots() > held_shots + 1000 && fabs(x_of(guest, g[0]) - x0) + fabs(Rd<double>(guest.body[g[0]], 0xF0) - end_y[0]) > 2, "led: and they think and walk for themselves again; nobody stays frozen");
    host_runs = true, run(8), seen = {}, run(5);
    printf("      led: after a pause: %d led, place %.3f, step %.3f, late %.0f ms\n", gl.now, seen.place, seen.jump, seen.late * 1000 / (seen.led + 1));
    Check(gl.now == 8 && seen.place < 0.05 && seen.jump < 0.12, "led: when the host's game goes on, after standing still for seconds, they are led again, as smoothly as before");
    lost_in = 4, camp(12), run(5), seen = {}, run(20);
    printf("      led: one packet in four lost: %d led, begun %d, place %.3f, joints %.1f (%.1f%%), step %.3f, late %.0f ms, need %.0f ms\n", gl.now, gl.taken, seen.place, seen.angle, 100.0 * seen.off / (seen.near_by + 1), seen.jump, seen.late * 1000 / (seen.led + 1), gl.led[0].need * 1000);
    Check(gl.now >= 10 && gl.taken < 40 && seen.led > 9000 && seen.place < 3 && seen.jump < 0.3, "led: over a line that loses one packet in four they are led all the same, only later");
    lost_in = 50;

    int ends = 0;
    for (int way_out = 0; way_out < 4; ++way_out) {
        camp(4), run(4);
        const bool ready2 = gl.now == 4;
        if (way_out == 0) open = false;
        if (way_out == 1) world = false;
        if (way_out == 2) world = calm = false;
        if (way_out == 3) leads = false;
        const int teleports = guest.teleports[g[1]], acts = shots();
        run(0.05);
        const bool at_once = !gl.now && !gl.many && guest.teleports[g[1]] == teleports + (way_out == 2 ? 0 : 1);
        run(3);
        ends += ready2 && at_once && shots() > acts + 300;
    }
    Check(ends == 4, "led: when the line ends, I leave, a scene begins or nobody decides for me, all have their own life back in the same step; in a scene nothing of the game is called for it");

    camp(12), run(4);
    alignas(16) static BYTE other_mover[0x1000] = {};
    int teleports[12];
    for (int i = 0; i < 12; ++i) teleports[i] = guest.teleports[g[i]];
    guest.victim[g[0]][0x58] = 1, guest.low[g[1]][0x68] = 4, guest.mover[g[2]][0x68] = 0, Put(guest.body[g[3]], 0x98, 1ull << 9), Put(host.body[h[4]], 0xC0, reinterpret_cast<uint64_t>(other_mover)), PlGone(guest, g[5]);
    Put(guest.model[g[6]], 0xD0 + 0x38, reinterpret_cast<uint64_t>(guest.joint[g[6]][0] + 70 * 12)), Put(guest.model[g[6]], 0xD0 + 0xB0 + 0x38, reinterpret_cast<uint64_t>(guest.joint[g[6]][1] + 70 * 12)), guest.joints[g[6]] = 70;
    const double scene_x = x_of(guest, g[1]), scene_y = Rd<double>(guest.body[g[1]], 0xF0);
    run(1);
    const double snapped = hypot(x_of(guest, g[1]) - scene_x, Rd<double>(guest.body[g[1]], 0xF0) - scene_y);
    const auto freed = [&](LeadNo w) { return gl.freed[static_cast<int>(w)]; };
    int not_led = 0;
    for (int i = 0; i < 7; ++i) not_led += !led(g[i]);
    Check(not_led == 7 && gl.now == 5 && freed(LeadNo::MineDown) == 1 && !freed(LeadNo::Held) && freed(LeadNo::Scene) == 1 && freed(LeadNo::Riding) == 1 && freed(LeadNo::Aside) == 1 && freed(LeadNo::HisRides) == 1 && freed(LeadNo::Joints) == 1,
          "led: who is held, in a scene, riding on either PC, put aside, gone or of another build is let go, alone");
    Check(guest.teleports[g[0]] == teleports[0] && guest.teleports[g[1]] == teleports[1] && guest.teleports[g[2]] == teleports[2] && guest.teleports[g[6]] == teleports[6] + 1,
          "led: and whom my Sam or a scene has hold of is not torn out of it by being set down");
    printf("      led: a second after a scene took him he is %.2f m further\n", snapped);
    Check(snapped < 1.8, "led: nor does his mover put him back to where he was before he was led");
    guest.victim[g[0]][0x58] = 0, guest.low[g[1]][0x68] = 0, guest.mover[g[2]][0x68] = 1, Put(guest.body[g[3]], 0x98, 0), Put(host.body[h[4]], 0xC0, reinterpret_cast<uint64_t>(host.mover[h[4]]));
    run(5);
    Check(led(g[0]) && led(g[1]) && led(g[2]) && led(g[3]) && led(g[4]) && gl.now == 10, "led: and led again when that is over");

    guest.skips[g[7]] = true, run(3);
    const bool skipped = led(g[7]) && far_apart(h[7], g[7]) < 1;
    guest.skips[g[7]] = false;
    const int was_shown = guest.steps[g[8]];
    Put(guest.body[g[8]], 0x320, PlId(guest, g[8]) + 77);
    LdUpdate(guest);
    Check(skipped && guest.steps[g[8]] == was_shown, "led: somebody whose update the game leaves out stands in his place all the same");
    float theirs[12];
    LdJoint(guest, g[8], 7, theirs);
    Check(LdAngle(theirs, Rd<float*>(PoseOf(guest.model[g[8]]), 0x30) + 7 * 12) < 0.1f, "led: an address that belongs to another person by now is not written to");

    camp(6), g_puppets.dead = 0;
    static BYTE row_a[0x40], known[0x40];
    static BYTE* rows[1] = {row_a};
    const uint16_t sleeper = 49;
    const int count1 = 1;
    BYTE settings_was[8];
    memcpy(settings_was, img + kWeaponSettings, 8);
    memcpy(row_a + 0x20, &sleeper, 2), memcpy(known + 0x20, &count1, 4), Put(known, 0x28, reinterpret_cast<uint64_t>(rows)), SetGlobal(kWeaponSettings, known);
    BYTE hit_code[14];
    memcpy(hit_code, img + kHitPerson, 14);
    static int hits;
    hits = 0;
    StandIn(kHitPerson, reinterpret_cast<const void*>(static_cast<void (*)(BYTE*, uint32_t, bool, bool)>([](BYTE* part, uint32_t, bool, bool) {
                const int i = LdIn(part, g_ld->damage), down = 4;
                ++hits, g_ld->down_pose[i] = true, memcpy(g_ld->low[i] + 0x2D8, &down, 4);
            })));
    g_ld_damage_table[0x90 / 8] = reinterpret_cast<uint64_t>(img + kHitPerson);
    run(4);
    const int four = 4, one_up = 1;
    const int teleports_down = guest.teleports[g[1]];
    memcpy(host.low[h[1]] + 0x2D8, &four, 4), host.down_pose[h[1]] = true, run(0.6);
    float lies[12];
    LdJoint(host, h[1], 7, lies);
    const bool seen_down = !hits && led(g[1]) && LdAngle(lies, Rd<float*>(PoseOf(guest.model[g[1]]), 0x30) + 7 * 12) < 2;
    run(1.5);
    printf("      led: fall: seen %d, hits %d, led %d, freed %d, state %d, set down %d, apart %.2f\n", seen_down, hits, led(g[1]), freed(LeadNo::MineDown), Rd<int>(guest.low[g[1]], 0x2D8), guest.teleports[g[1]] - teleports_down, far_apart(h[1], g[1]));
    Check(seen_down && hits == 1 && led(g[1]) && !freed(LeadNo::MineDown) && Rd<int>(guest.low[g[1]], 0x2D8) == 4 && guest.teleports[g[1]] == teleports_down && far_apart(h[1], g[1]) < 0.3,
          "led: who falls there is seen lying here at once, falls here by the game's own hit within two seconds, and is led on while he falls");
    const auto carry = [&](double x) { PutD(host.body[h[1]], 0xE8, x), memcpy(host.mover[h[1]] + 0xC38, host.body[h[1]] + 0xE8, 0x40); };
    run(4);
    const bool led_on = led(g[1]);
    run(4);
    Check(led_on && !led(g[1]) && freed(LeadNo::MineDown) == 1 && far_apart(h[1], g[1]) < 0.3, "led: eight seconds after he fell, and not before, he lies there by himself, where he lies on the other PC");
    host.down_pose[h[1]] = guest.down_pose[g[1]] = true, carry(1100), run(6);
    printf("      led: carried away: laid down %d, apart %.2f\n", gl.fallen_placed, far_apart(h[1], g[1]));
    Check(gl.fallen_placed == 1 && far_apart(h[1], g[1]) < 0.3, "led: who lies on both PCs and was carried away there is laid down there here too, once he lies still");
    memcpy(host.low[h[1]] + 0x2D8, &one_up, 4), host.down_pose[h[1]] = false, run(2);
    const bool sleeps_on = !led(g[1]);
    memcpy(guest.low[g[1]] + 0x2D8, &one_up, 4), guest.down_pose[g[1]] = false, run(5);
    Check(sleeps_on && led(g[1]), "led: he is led again when he is up on both PCs");
    PutBack(img + kHitPerson, hit_code, 14), SetGlobal(kWeaponSettings, Rd<void*>(settings_was, 0));

    {
        Hurts hurts;
        Hurt e = {};
        HurtIn i = {};
        static BYTE sam[0x400];
        const Person* const who = PersonOfId(gp.mine, PlId(guest, g[0]));
        i.plays = true, i.now = now, i.area = 200, i.people = gp.mine, i.sam = sam, i.me[0] = 1040;
        e.when = now, e.number = 1, e.area = 200, e.at[0] = 5000, e.name = who ? who->name : 0, e.who_kind = who ? who->kind : 0;
        if (who) e.spot = who->spot;
        const HurtNo when_led = PlayHurt(hurts, e, i);
        e.number = 2, open = false, run(0.1);
        const HurtNo when_free = PlayHurt(hurts, e, i);
        Check(who && when_led == HurtNo::Far && when_free == HurtNo::HasHim, "led: a hit by the host's enemy counts for me while mine only looks like him, and not when mine fights for himself");
    }

    camp(4), run(4);
    const int stopped = shots();
    for (int i = 0; i < 30; ++i) LdUpdate(guest);
    const bool holds = shots() == stopped;
    g_time_ahead += f * 3;
    for (int i = 0; i < 30; ++i) LdUpdate(guest);
    Check(holds && shots() > stopped + 100, "led: two seconds without a step of the mod, and their heads and feet are their own again");
    g_time_ahead -= f * 3;

    camp(25), run(6);
    const LONG64 bits = out[0].bits[26] + out[0].bits[27], bones = out[0].bits[27];
    run(10);
    const double kb = static_cast<double>(out[0].bits[26] + out[0].bits[27] - bits) / 8192 / 10;
    printf("      led: 25 people who walk cost %.1f KB a second (the places of their joints %.1f), led %d\n", kb, static_cast<double>(out[0].bits[27] - bones) / 81920, gl.now);
    Check(gl.now >= 24 && kb < 45, "led: 25 people who all walk cost less than 45 KB a second");
    int held_back = hl.held_back;
    {
        LeadIn q = {};
        q.world = q.tells = q.calm = true, q.him[0] = guest_x, q.him[1] = 50, q.waiting = 100;
        const LONG64 told = hl.poses;
        g_ld = &host, PlUse(host);
        for (int i = 0; i < 30; ++i) now += f / 60, q.now = now - host_stood, LeadStep(hl, hp, q);
        Check(hl.poses == told && hl.held_back == held_back + 30, "led: while much waits on the line no pose is put behind it");
    }

    camp(5), run(4);
    const bool led5 = gl.now == 5;
    Put(guest.model[g[2]], 0xD0 + 0x30, 0x10), Put(guest.model[g[2]], 0xD0 + 0x38, 0x10 + 90 * 48), Put(guest.model[g[2]], 0xD0 + 0xB0 + 0x30, 0x10), Put(guest.model[g[2]], 0xD0 + 0xB0 + 0x38, 0x10 + 90 * 48);
    g_ld = &guest;
    const int fault_shots = shots();
    LeadAnimated(guest.model[g[2]]);
    const bool only_this = gl.dead && !g_echo.off && !Leads(PlId(guest, g[0]));
    for (int i = 0; i < 4; ++i) Put(guest.model[g[2]], 0xD0 + (i % 2) * 0xB0 + 0x30 + (i / 2) * 8, reinterpret_cast<uint64_t>(guest.joint[g[2]][i % 2] + (i / 2) * 90 * 12));
    for (int i = 0; i < 10; ++i) LdUpdate(guest);
    Check(led5 && only_this && shots() > fault_shots + 20, "led: a fault while a pose is written switches off this part only, and in that very step everybody thinks for himself again");
    {
        static Line line;
        alignas(16) static BYTE sam[0x200];
        const auto kept_play = g_net.play;
        const auto kept_open = g_pair.open;
        const auto kept_seen = g_pair.seen;
        const auto kept_role = g_pair.wire.pair.role;
        const auto kept_two = g_two_pcs;
        const auto kept_phase = g_leave.phase;
        const auto kept_bits = g_echo.s.bits0;
        const auto kept_sam = g_echo.sam_entity;
        const auto kept_model = g_echo.sam_model;
        BYTE kept_list[8];
        memcpy(kept_list, img + kPlayerList, 8), SetGlobal(kPlayerList, nullptr);
        const auto set = [&] {
            line.state = LineState::Open, line.ready = true, line.his_word = MyWord(true, false) | kWordHere, g_net.play = &line, g_pair.open = true, g_pair.seen = LineState::Open, g_pair.wire.pair.role = PairRole::Join;
            g_two_pcs = true, g_leave.phase = LeavePhase::Idle, g_echo.s.bits0 = 0, g_echo.sam_entity = sam, g_echo.sam_model = sam, g_guest_elsewhere = 0;
        };
        set();
        const int teleports2 = guest.teleports[g[0]];
        LeadStep(true);
        const bool tidy = !gl.many && !gl.free_dead && guest.teleports[g[0]] == teleports2 + 1;
        const LeadIn on = LeadInNow(true);
        int none_of_it = 0;
        g_leave.phase = LeavePhase::Clear, none_of_it += !LeadInNow(true).world && LeadInNow(true).calm, set();
        g_echo.s.bits0 = 1ll << 3, none_of_it += !LeadInNow(true).world && !LeadInNow(true).calm, set();
        line.state = LineState::Calling, none_of_it += !LeadInNow(true).world, set();
        g_guest_elsewhere = 1, none_of_it += !LeadInNow(true).follows, set();
        g_pair.wire.pair.role = PairRole::Host, none_of_it += LeadInNow(true).follows && LeadInNow(true).tells, set();
        Check(tidy && on.world && on.follows && on.tells && on.theirs && none_of_it == 5, "led: after a fault all are set down by the game's own function; nothing is led while Disconnect saves, in a scene, without a line, or by a guest who is elsewhere");
        gl.dead = 0;
        static char text[16][1400];
        static int lines;
        lines = 0;
        const auto kept_log = g_log_now;
        g_log_now = [](const char* format, ...) {
            va_list v;
            va_start(v, format), _vsnprintf_s(text[lines++ % 16], _TRUNCATE, format, v), va_end(v);
        };
        gl.apart = {}, gl.most = 12, gl.apart.Add(0.5), gl.fought = 123456789, gl.writes = 1234567890, gl.brain_out = gl.mover_out = gl.shown = 12345678901;
        LogLead(), g_pair.wire.pair.role = PairRole::Host, LogLead(), set();
        size_t longest = 0;
        int of_led = 0;
        const char* last = "";
        for (int i = 0; i < lines && i < 16; ++i) {
            longest = strlen(text[i]) > longest ? strlen(text[i]) : longest;
            if (!strncmp(text[i], "people led", 10)) ++of_led, last = text[i];
            printf("      led: log: %s\n", text[i]);
        }
        g_log_now = kept_log;
        Check(lines <= 16 && of_led == 7 && longest < 1000 && strstr(text[0], "0.50 m on average") && strstr(text[0], "123456789 of 1234567890") && strstr(last, "by this PC"), "led: the log says how many, how far apart and how often the game fought, in lines that fit");
        world = open = leads = calm = true, camp(4), run(4);
        const int led_before = gl.now;
        g_two_pcs = false, LeadStep(true), set();
        Check(led_before == 4 && !gl.many, "led: nobody is kept when this PC plays alone again");
        g_net.play = kept_play, g_pair.open = kept_open, g_pair.seen = kept_seen, g_pair.wire.pair.role = kept_role, g_two_pcs = kept_two, g_leave.phase = kept_phase, g_echo.s.bits0 = kept_bits;
        g_echo.sam_entity = kept_sam, g_echo.sam_model = kept_model, SetGlobal(kPlayerList, Rd<void*>(kept_list, 0));
    }
    camp(12), run(3);
    {
        LeadIn q = {};
        q.world = q.tells = q.calm = true, q.him[0] = 1010, q.him[1] = 40;
        g_ld = &host, PlUse(host);
        int index_was[5];
        for (int i = 0; i < 5; ++i) { BYTE* const m = ModelOf(PuppetBody(PlId(host, h[i]))); index_was[i] = Rd<int>(m, 0x230), Put4(m, 0x230, 7); }
        for (int i = 0; i < 60; ++i) now += f / 60, q.now = now - host_stood, LeadStep(hl, hp, q);
        const LONG64 told = hl.poses;
        for (int i = 0; i < 60; ++i) now += f / 60, q.now = now - host_stood, LeadStep(hl, hp, q);
        const bool others = hl.told == 7 && hl.no_model == 5 && hl.poses - told > 50;
        for (int i = 0; i < 5; ++i) Put4(ModelOf(PuppetBody(PlId(host, h[i]))), 0x230, index_was[i]);
        for (int i = 0; i < 60; ++i) now += f / 60, q.now = now - host_stood, LeadStep(hl, hp, q);
        Check(others && hl.told == 12 && !hl.no_model, "led: five near him without a pose do not keep the others from being told, and are told themselves once they have one");
    }
    camp(3), owners = true, guest_x = 1102, lost_in = 50;
    for (int i = 0; i < 3; ++i) {
        PutD(host.body[h[i]], 0xF0, 20), PutD(guest.body[g[i]], 0xF0, 20), PutD(guest.body[g[i]], 0xE8, x_of(host, h[i]) + 1);
        host.plan[h[i]] = guest.plan[g[i]] = true, host.goal[h[i]][0] = guest.goal[g[i]][0] = x_of(host, h[i]), host.goal[h[i]][1] = guest.goal[g[i]][1] = 500;
    }
    run(1.5);
    const bool his_first = !gl.now;
    run(12);
    const int follows = gl.now, told_by_owner = hl.told, told_by_host = gl.told;
    seen = {}, run(10);
    printf("      led: the host follows %d of the guest's: place %.3f, joints %.1f, step %.3f; told by the guest %d, by the host %d\n", follows, seen.place, seen.angle, seen.jump, told_by_owner, told_by_host);
    Check(his_first && follows == 3 && told_by_owner == 3 && !told_by_host && gu.given == 3 && seen.led > 100 && seen.place < 0.2, "led: the host follows the people the guest owns, and only their owner tells of them");
    int both_led = 0, hops = 0;
    double last_x[3];
    for (int i = 0; i < 3; ++i) last_x[i] = x_of(guest, g[i]);
    double nearest[3] = {1e9, 1e9, 1e9};
    guest_x = 1050;
    for (int s = 0; s < 15 * 60; ++s) {
        run(1.01 / 60);
        for (int i = 0; i < 3; ++i) {
            bool there = false;
            for (const Led& d : hl.led) there = there || (d.led && d.id == PlId(host, h[i]));
            const double metres = hypot(x_of(guest, g[i]) - guest_x, Rd<double>(guest.body[g[i]], 0xF0) - 50);
            nearest[i] = metres < nearest[i] ? metres : nearest[i];
            both_led += there && Leads(PlId(guest, g[i])), hops += fabs(x_of(guest, g[i]) - last_x[i]) > 1, last_x[i] = x_of(guest, g[i]);
        }
    }
    int came_near = 0;
    for (double n : nearest) came_near += n < kOwnBack;
    printf("      led: nearest to the host: %.0f, %.0f and %.0f m\n", nearest[0], nearest[1], nearest[2]);
    printf("      led: handed back: %d led there, %d here, steps with both led %d, jumps %d\n", hl.now, gl.now, both_led, hops);
    Check(came_near >= 2 && hl.now == came_near && gl.now == 3 - came_near && gu.given == 3 - came_near && both_led <= 3 * 30 && !hops, "led: handed back are those the host comes near to, and no others: then the guest follows, and nobody jumps by it");
    open = false, run(0.2);
    Check(!hl.now && !gl.now, "led: when the line ends both let go of everybody");
    owners = false;

    Check(sound && !gl.refused, "led: nothing of all this was refused or came over wrong");

    CloseLead(), g_want_apart = apart_was;
    Check(Rd<uint64_t>(img, kMoverStep) == code_was, "led: its hooks go out again");
    start(), gl.on = false;
    g_echo.animate.call_original = animate_was;
    for (int i = 0; i < kStands; ++i) PutBack(img + stand[i].at, code[i], 14);
    for (int i = 0; i < 3; ++i) SetGlobal(locks[i].at, Rd<void*>(kept_locks[i], 0));
    SetGlobal(kNpcManager, Rd<void*>(kept[0], 0)), SetGlobal(0x623DEB0, Rd<void*>(kept[1], 0));
    for (SleepAsk& a : g_sleep) a.id = 0;
}
