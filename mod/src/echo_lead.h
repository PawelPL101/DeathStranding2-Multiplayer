#pragma once

namespace ds2coop {

constexpr bool kLeadPeople = true;
constexpr uint32_t kMoverStep = 0x1CA3320, kMoverMoves = 0x1CA3AB0;
constexpr uint32_t kBikeStep = 0x1C92AC0, kBikeMoves = 0x1C93090, kDroneStep = 0x1ADBE60, kDroneMoves = 0x1ADC110;
constexpr uint32_t kFeetAt = 0x38EC30;
constexpr uint32_t kBrainPlans = 0x37BEC0;
constexpr uint32_t kBrainActs = 0x18BAAC0;
constexpr uint32_t kBrainVtable = 0x3332B68;
constexpr uint32_t kTypeBrain = 0x41E8090, kTypeVictim = 0x427BD70;
constexpr int kPoseTable = 26, kBonesTable = 27;
constexpr int kLeadJoints = 120, kLeadMost = 40, kLeadKept = 16, kLeadCount = 1024;
constexpr double kLeadIn = 265, kLeadOut = 285, kLeadTold = 295, kLeadSoft = 8, kLeadGlide = 5;
constexpr double kLeadFalls = 8;
constexpr uint32_t kPoseRides = 1u << 4, kPoseFalls = 1u << 5, kPoseBound = 1u << 6;

struct LeadPose {
    uint64_t id;
    BYTE state;
    LONG64 sent;
    uint32_t name;
    uint32_t what;
    LONG64 time;
    int32_t at[3];
    uint32_t turn;
    uint32_t joint[kLeadJoints];
};
struct LeadBones {
    uint64_t id;
    BYTE state;
    uint32_t name;
    uint32_t at[kLeadJoints];
    uint32_t ride;
    uint32_t odradek;
    int32_t look[3];
};
struct LeadMoment {
    LONG64 time;
    int32_t at[3];
    uint32_t turn, joint[kLeadJoints], bone[kLeadJoints];
};
struct LeadCame {
    int count;
    struct {
        uint32_t name;
        LONG64 time;
        int32_t at[3];
        uint32_t turn, joint[kLeadJoints];
    } kept[kLeadKept];
};
enum class LeadNo : BYTE { None, NoNews, NoPartner, Boss, Taken, Far, MineDown, Scene, Riding, Sits, HisRides, Held, Aside, NoParts, Joints, Waits, Full, Gone, End, Count };
struct Led {
    uint64_t id;
    bool led, wrote, meets;
    int there;
    LONG64 news, last_time;
    LONG64 waits_since, freed_at, led_since, still_since, fallen_at;
    int fallen;
    LeadMoment kept[kLeadKept];
    int count;
    int seen;
    double need, lag;
    double pace;
    double soft;
    double off[3];
    double glide;
    LONG64 down_since;
    double aim[3];
    float from[4], w;
    BYTE *body, *low, *mover, *model, *brain;
    BYTE place[0x40];
    float want[kLeadJoints * 8];
    int joints, of;
    volatile LONG shown;
    LONG64 shown_at, out_at;
    uint32_t ride;
    BYTE* truck;
    double rel[3];
    float rel_q[4];
};
struct LeadSum {
    double sum = 0;
    float most = 0;
    int n = 0;
    void Add(double v) { sum += v, ++n, most = v > most ? static_cast<float>(v) : most; }
    double Mean() const { return n ? sum / n : 0; }
};
struct Lead {
    LeadPose mine[kPeople] = {}, his[kPeople] = {};
    LeadCame came[kPeople] = {};
    LeadBones my_bones[kPeople] = {}, his_bones[kPeople] = {};
    Led led[kPeople] = {};
    void *volatile mover[kLeadMost] = {}, *volatile brain[kLeadMost] = {}, *volatile model[kLeadMost] = {};
    int slot[kLeadMost] = {};
    volatile LONG many = 0;
    volatile LONG64 ticked = 0;
    Detour hook[4] = {}, own[4] = {};
    volatile LONG dead = 0, free_dead = 0, refused = 0;
    volatile LONG64 mover_out = 0, brain_out = 0, shown = 0;
    bool on = false;
    LONG64 last = 0, skew = 0, best[2] = {}, best_from = 0;
    bool skewed = false;
    double tokens = 0;
    LONG64 no_pose[kPeople] = {};
    int told = 0, no_model = 0, too_many_joints = 0, least_joints = 0, most_joints = 0, held_back = 0;
    LONG64 poses = 0;
    int now = 0, same = 0, no[static_cast<int>(LeadNo::Count)] = {};
    int most = 0, taken = 0, jumped = 0, jumped_seen = 0, freed[static_cast<int>(LeadNo::Count)] = {}, fallen_placed = 0, his_joints = 0, my_joints = 0;
    LONG64 fought = 0, writes = 0;
    LeadSum apart, moved, wait;
    LONG64 logged = 0, logged_bits = 0;
};
inline Lead g_lead;

inline uint32_t PackTurn(const float* q) {
    int top = 0;
    for (int i = 0; i < 4; ++i) {
        if (!Finite(q[i])) return 3u << 30 | 512u << 20 | 512u << 10 | 512u;
        if (fabsf(q[i]) > fabsf(q[top])) top = i;
    }
    const float len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]), s = len > 1e-6f ? (q[top] < 0 ? -1 : 1) / len : 0;
    uint32_t w = static_cast<uint32_t>(s != 0 ? top : 3) << 30;
    for (int i = 0, k = 2; i < 4; ++i) {
        if (i == top) continue;
        const int v = static_cast<int>(floorf(q[i] * s * 511 / 0.70711f + 0.5f)) + 512;
        w |= static_cast<uint32_t>(v < 0 ? 0 : v > 1023 ? 1023 : v) << (10 * k--);
    }
    return w;
}
inline void UnpackTurn(uint32_t w, float* q) {
    const int top = static_cast<int>(w >> 30);
    float left = 1;
    for (int i = 0, k = 2; i < 4; ++i) {
        if (i == top) continue;
        q[i] = static_cast<float>(static_cast<int>(w >> (10 * k--) & 1023) - 512) * 0.70711f / 511, left -= q[i] * q[i];
    }
    q[top] = left > 0 ? sqrtf(left) : 0;
}
inline uint32_t KeepTurn(uint32_t old, const float* q) {
    const uint32_t now = PackTurn(q);
    if (old >> 30 != now >> 30) return now;
    for (int k = 0; k < 3; ++k)
        if (abs(static_cast<int>(old >> (10 * k) & 1023) - static_cast<int>(now >> (10 * k) & 1023)) > 1) return now;
    return old;
}
constexpr float kBoneStep[4] = {0.0005f, 0.0025f, 0.01f, 0.05f};
inline uint32_t PackBone(const float* p) {
    float most = 0;
    for (int i = 0; i < 3; ++i) {
        if (!Finite(p[i])) return 512u << 20 | 512u << 10 | 512u;
        most = fabsf(p[i]) > most ? fabsf(p[i]) : most;
    }
    uint32_t e = 0;
    while (e < 3 && most > kBoneStep[e] * 510) ++e;
    uint32_t w = e << 30;
    for (int i = 0; i < 3; ++i) {
        const float v = floorf(p[i] / kBoneStep[e] + 0.5f) + 512;
        w |= static_cast<uint32_t>(v < 0 ? 0 : v > 1023 ? 1023 : v) << (10 * (2 - i));
    }
    return w;
}
inline void UnpackBone(uint32_t w, float* p) {
    for (int i = 0; i < 3; ++i) p[i] = static_cast<float>(static_cast<int>(w >> (10 * (2 - i)) & 1023) - 512) * kBoneStep[w >> 30];
}
inline uint32_t KeepBone(uint32_t old, const float* p) {
    const uint32_t now = PackBone(p);
    float was[3];
    UnpackBone(old, was);
    for (int i = 0; i < 3; ++i)
        if (old >> 30 != now >> 30 || !(fabsf(was[i] - p[i]) <= kBoneStep[now >> 30])) return now;
    return old;
}
inline void QuatToTurn(const float* q, float* turn) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    turn[0] = 1 - 2 * (y * y + z * z), turn[3] = 2 * (x * y - z * w), turn[6] = 2 * (x * z + y * w);
    turn[1] = 2 * (x * y + z * w), turn[4] = 1 - 2 * (x * x + z * z), turn[7] = 2 * (y * z - x * w);
    turn[2] = 2 * (x * z - y * w), turn[5] = 2 * (y * z + x * w), turn[8] = 1 - 2 * (x * x + y * y);
}
inline void MixQuat(const float* p, const float* q, float w, float* o) {
    const float s = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3] < 0 ? -w : w;
    float r[4], len = 0;
    for (int k = 0; k < 4; ++k) r[k] = p[k] * (1 - w) + q[k] * s, len += r[k] * r[k];
    len = len > 1e-12f ? 1 / sqrtf(len) : 0;
    for (int k = 0; k < 4; ++k) o[k] = len > 0 ? r[k] * len : q[k];
}

inline bool GoodLeadPose(const LeadPose& p) {
    for (int32_t v : p.at)
        if (v > 100000000 || v < -100000000) return false;
    return p.name && (p.what & 15) < kPuppetLives && !(p.what & 0x80) && p.what >> 8 >= 1 && p.what >> 8 <= kLeadCount && p.time > 0;
}
constexpr Field kPoseSent[] = {{offsetof(LeadPose, name), 8, false}, {offsetof(LeadPose, time), 8, true}, {offsetof(LeadPose, at), 16 + 4 * kLeadJoints, false}};
constexpr Field kBonesSent[] = {{offsetof(LeadBones, name), 24 + 4 * kLeadJoints, false}};
inline void SetLeadTableAt(Tables* all, LeadPose* poses, LeadBones* bones, Lead* with) {
    if (!poses || !bones || all->tables > kPoseTable) return;
    FillTables(all, kPoseTable);
    Table &t = all->table[kPoseTable], &b = all->table[kBonesTable];
    all->tables = kBonesTable + 1;
    t.first = reinterpret_cast<BYTE*>(poses), t.stride = sizeof(LeadPose), t.slots = kPeople, t.field = kPoseSent, t.fields = 3, t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<LeadPose>(e).id | 1ull << 63, As<LeadPose>(e).state == 2; };
    t.begin = [](const Table&, BYTE* e) { As<LeadPose>(e).state = 1, As<LeadPose>(e).id = 0; };
    t.good = [](const Table& tb, const BYTE* e) {
        const bool good = GoodLeadPose(As<LeadPose>(e));
        Lead* const l = static_cast<Lead*>(tb.with);
        if (!good && l) InterlockedIncrement(&l->refused);
        if (good && l && tb.first == reinterpret_cast<const BYTE*>(l->his)) {
            const LeadPose& p = As<LeadPose>(e);
            LeadCame& c = l->came[(e - tb.first) / tb.stride];
            auto& to = c.kept[c.count % kLeadKept];
            to.name = p.name, to.time = p.time, to.turn = p.turn, memcpy(to.at, p.at, 12), memcpy(to.joint, p.joint, sizeof(to.joint)), ++c.count;
        }
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t) { As<LeadPose>(e).state = 2; };
    t.end = [](const Table&, BYTE* e) { As<LeadPose>(e) = {}; };
    b.first = reinterpret_cast<BYTE*>(bones), b.stride = sizeof(LeadBones), b.slots = kPeople, b.field = kBonesSent, b.fields = 1, b.with = with;
    b.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<LeadBones>(e).id | 1ull << 63, As<LeadBones>(e).state == 2; };
    b.begin = [](const Table&, BYTE* e) { As<LeadBones>(e).state = 1, As<LeadBones>(e).id = 0; };
    b.good = [](const Table&, const BYTE* e) { return As<LeadBones>(e).name != 0; };
    b.ready = [](const Table&, BYTE* e, uint64_t) { As<LeadBones>(e).state = 2; };
    b.end = [](const Table&, BYTE* e) { As<LeadBones>(e) = {}; };
}
inline void SetLeadTable(Tables* all, const TableSet& in) {
    const bool his = in.shells == g_shots.his, mine = !his && g_net.mine.shells && in.shells == g_net.mine.shells;
    SetLeadTableAt(all, his ? g_lead.his : mine ? g_lead.mine : nullptr, his ? g_lead.his_bones : mine ? g_lead.my_bones : nullptr, &g_lead);
}

inline uint32_t CrewSeat(const BYTE* body);
inline void OdradekTold(BYTE* body, uint32_t* how, int32_t* look);
inline void OdradekShown(BYTE* body, uint32_t how, const int32_t* look);
inline void OdradeksBegin();
inline void OdradeksEnd();
inline void PrepareMuleOdradeks(NearPage& page);
inline void OpenMuleOdradeks();
inline void CloseMuleOdradeks();
inline void LogMuleOdradeks();
inline bool CrewCarry(uint32_t ride, LONG64 when, double* at, float* q, Led& d, double dt);
inline void CrewOut();
inline void CrewSeatNow(const Led& d, BYTE* place);
struct LeadIn : PuppetIn {
    bool calm;
    bool weak;
    int waiting;
};

struct MyFall { uint64_t id; LONG64 since; bool down, mine; };
inline MyFall g_my_falls[kPeople];
inline int g_falls_shown = 0, g_falls_seen = 0;
inline bool FallsByMe(int i, uint64_t id) { return i >= 0 && i < kPeople && id && g_my_falls[i].id == id && g_my_falls[i].mine; }
inline bool LeadHeld(BYTE* body);
inline void MyFalls(const People& people, const LeadPose* his, LONG64 now) {
    for (int i = 0; i < kPeople; ++i) {
        const Person& who = people.mine[i];
        MyFall& f = g_my_falls[i];
        BYTE *const body = who.state == 2 && who.id ? PuppetBody(who.id) : nullptr, *const low = body ? PuppetLow(body) : nullptr;
        if (!low) { f = {}; continue; }
        const int stands = StandsOf(low);
        const bool down = stands == 3 || stands == 4, held = LeadHeld(body);
        if (f.id != who.id) f = {}, f.id = who.id, f.down = down;
        const LONG64 hit = StruckAt(who.id);
        bool shown = false;
        for (int k = 0; k < kPeople && !shown; ++k) shown = his[k].state == 2 && his[k].name == who.name && his[k].what & kPoseFalls;
        if (!f.mine && !shown && (held || (down && !f.down && hit && now - hit < g_echo.freq * 2))) f.mine = true, f.since = now, ++g_falls_shown;
        if (held || (f.mine && stands == 4 && BoundByMe(body))) f.since = now;
        if (f.mine && ((!down && !held) || static_cast<double>(now - f.since) > kLeadFalls * static_cast<double>(g_echo.freq))) f.mine = false;
        f.down = down;
    }
}
inline double LeadEvery(double off, bool weak) { return (off < 35 ? 1 / 12.0 : off < 70 ? 1 / 8.0 : off < 140 ? 1 / 4.0 : 1 / 1.8) * (weak ? 2 : 1); }
inline bool TellOne(Lead& l, int i, const Person& who, LONG64 now) {
    LeadPose& e = l.mine[i];
    LeadBones& b = l.my_bones[i];
    BYTE *const body = PuppetBody(who.id), *const low = body ? PuppetLow(body) : nullptr, *const model = low ? ModelOf(body) : nullptr, *const pose = model ? PoseOf(model) : nullptr;
    const int n = JointCount(pose);
    if (!n) return ++l.no_model, false;
    if (n > kLeadCount) return ++l.too_many_joints, false;
    l.least_joints = !l.least_joints || n < l.least_joints ? n : l.least_joints, l.most_joints = n > l.most_joints ? n : l.most_joints;
    const bool fresh = e.state != 2 || e.id != who.id;
    if (fresh) e = {}, b = {}, e.id = b.id = who.id, e.name = b.name = who.name;
    BYTE *const mover = MoverOf(body), *const used = Rd<BYTE*>(body, 0xC0);
    const uint32_t life = PuppetState(low);
    b.ride = life == kPuppetUp ? CrewSeat(body) : 0;
    OdradekTold(body, &b.odradek, b.look);
    e.what = life | (life == kPuppetUp && (b.ride || (used && used != mover && IsBandit(low))) ? kPoseRides : 0) | (FallsByMe(i, who.id) ? kPoseFalls : 0) | (life == kPuppetDown && FallsByMe(i, who.id) && BoundByMe(body) ? kPoseBound : 0) | static_cast<uint32_t>(n) << 8;
    for (int k = 0; k < 3; ++k) {
        const double v = Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8);
        if (!(fabs(v) < 1e5)) return false;
        e.at[k] = static_cast<int32_t>(floor(v * 1000 + 0.5));
    }
    float turn[9], q[4];
    memcpy(turn, body + 0x100, 36), TurnToQuat(turn, q), e.turn = KeepTurn(e.turn, q);
    const float* const joint = Rd<const float*>(pose, 0x30);
    for (int j = 0; j < n && j < kLeadJoints; ++j) {
        const float* const v = joint + static_cast<size_t>(j) * 12;
        e.joint[j] = fresh ? PackTurn(v) : KeepTurn(e.joint[j], v), b.at[j] = fresh ? PackBone(v + 4) : KeepBone(b.at[j], v + 4);
    }
    e.time = now > e.time ? now : e.time + 1, e.sent = now, e.state = b.state = 2;
    return ++l.poses, true;
}
inline void TellLead(Lead& l, const People& people, const LeadIn& in, double dt) {
    l.told = l.no_model = l.too_many_joints = 0;
    const double f = static_cast<double>(g_echo.freq), rate = in.weak ? 50 : 110;
    l.tokens += dt * rate, l.tokens = l.tokens > 6 ? 6 : l.tokens;
    double due[kPeople];
    for (int i = 0; i < kPeople; ++i) {
        const Person& who = people.mine[i];
        LeadPose& e = l.mine[i];
        const double off = who.state == 2 ? sqrt(PersonFar2(who.at, in.him)) : 0;
        const bool tell = who.state == 2 && (FallsByMe(i, who.id) || !(in.theirs && in.theirs[i] == who.id)) && who.name && who.kind >> 8 && (e.state == 2 ? off < kLeadTold + 10 : off < kLeadTold);
        if (e.state && (!tell || e.id != who.id)) e = {}, l.my_bones[i] = {};
        if (!tell || l.no_pose[i] > in.now) l.no_pose[i] = 0;
        const bool rests = l.no_pose[i] && in.now - l.no_pose[i] < g_echo.freq / 2;
        l.no_model += rests;
        due[i] = tell && !rests ? e.state == 2 ? static_cast<double>(in.now - e.sent) / f / LeadEvery(off, in.weak) : 100 + 1 / (1 + off) : 0;
    }
    if (in.waiting > 40) ++l.held_back;
    while (in.waiting <= 40 && l.tokens >= 1) {
        int next = 0;
        for (int i = 1; i < kPeople; ++i) next = due[i] > due[next] ? i : next;
        if (due[next] < 0.95) break;
        due[next] = 0;
        if (TellOne(l, next, people.mine[next], in.now)) l.tokens -= 1, l.no_pose[next] = 0;
        else l.mine[next] = {}, l.my_bones[next] = {}, l.no_pose[next] = in.now;
    }
    for (const LeadPose& e : l.mine) l.told += e.state == 2;
}

inline void LeadPlace(Led& d) {
    const OwnMover* const own = OwnMoverOf(d.mover);
    memcpy(d.place, d.body + 0xE8, 0x40);
    if (!own && Rd<const void*>(d.mover, 0xC30)) memcpy(d.mover + 0xC38, d.place, 0x40);
    memset(d.mover + 0xE0, 0, 0x20);
    Call<void>(kFeetAt, static_cast<void*>(d.mover + (own ? own->feet : 0x940)), static_cast<const void*>(d.body + 0xE8), false);
}
inline void LeadDrop(Lead& l, Led& d) {
    const int i = static_cast<int>(&d - l.led);
    for (int k = 0; k < kLeadMost; ++k)
        if (l.model[k] && l.slot[k] == i) l.mover[k] = l.brain[k] = l.model[k] = nullptr;
    d.led = d.wrote = false;
}
inline void LeadFree(Lead& l, Led& d, LeadNo why, bool again, LONG64 now) {
    if (!d.led) return;
    LeadDrop(l, d);
    ++l.freed[static_cast<int>(why)], d.freed_at = now, d.waits_since = 0;
    BYTE* const body = PuppetBody(d.id);
    if (!body || body != d.body) return;
    if (again) {
        alignas(32) BYTE place[0x40];
        memcpy(place, body + 0xE8, sizeof(place));
        PlaceBody(d.low, place);
    }
}
inline void LeadNobody(Lead& l, LeadNo why, bool again, LONG64 now) {
    for (Led& d : l.led)
        if (d.led) LeadFree(l, d, why, again, now);
    for (int k = 0; k < kLeadMost; ++k) l.mover[k] = l.brain[k] = l.model[k] = nullptr;
    InterlockedExchange(&l.many, 0), l.now = 0;
}
inline bool LeadFind(Led& d, uint64_t id, LeadNo* no) {
    BYTE* const body = PuppetBody(id);
    *no = LeadNo::Gone;
    if (!body) return false;
    *no = LeadNo::NoParts;
    BYTE* const low = PuppetLow(body), *const mover = low ? MoverOf(body) : nullptr, *const model = mover ? ModelOf(body) : nullptr;
    BYTE *const mind = model ? PuppetPart(body, kTypeBrain) : nullptr, *const brain = mind ? Rd<BYTE*>(mind, 0x50) : nullptr;
    if (!brain || Rd<const BYTE*>(brain, 0) != g_echo.base + kBrainVtable) return false;
    if (d.led && (d.body != body || d.mover != mover || d.model != model || d.brain != brain)) return *no = LeadNo::Gone, false;
    d.body = body, d.low = low, d.mover = mover, d.model = model, d.brain = brain;
    return *no = LeadNo::None, true;
}
inline bool LeadHeld(BYTE* body) {
    const BYTE* const victim = PuppetPart(body, kTypeVictim);
    return victim && victim[0x58];
}
template <class Into> inline void LeadNews(Into& l, Led& d, const LeadPose& p, const LeadBones& b, LONG64 now) {
    if (p.time == d.last_time) return;
    const double f = static_cast<double>(g_echo.freq), gap = d.last_time ? static_cast<double>(p.time - d.last_time) / f : 0;
    if (gap < 0 || gap > 2) d.count = 0, d.need = d.lag = 0;
    else if (gap > 0 && l.skewed) {
        const double old = static_cast<double>(now - l.skew - d.last_time) / f, less = d.need - gap * 0.03;
        d.need = old > less ? old : less;
    }
    const LONG64 last = d.last_time;
    d.last_time = p.time, d.news = now;
    const LeadCame& c = l.came[d.there];
    for (d.seen = c.count - d.seen > kLeadKept ? c.count - kLeadKept : d.seen; d.seen < c.count; ++d.seen) {
        const auto& from = c.kept[d.seen % kLeadKept];
        if (from.name != p.name || (d.count && from.time <= last && last <= p.time)) continue;
        LeadMoment& m = d.kept[d.count++ % kLeadKept];
        m.time = from.time, m.turn = from.turn, memcpy(m.at, from.at, 12), memcpy(m.joint, from.joint, sizeof(m.joint)), memcpy(m.bone, b.at, sizeof(m.bone));
    }
    const LONG64 off = now - p.time;
    if (!l.skewed || now - l.best_from > g_echo.freq * 4) l.best[0] = l.best[1] = off, l.best_from = now;
    if (now - l.best_from > g_echo.freq * 3 / 4) l.best[1] = l.best[0], l.best[0] = off, l.best_from = now;
    l.best[0] = off < l.best[0] ? off : l.best[0];
    const LONG64 best = l.best[0] < l.best[1] ? l.best[0] : l.best[1];
    if (!l.skewed || llabs(best - l.skew) > g_echo.freq / 2) l.skew = best;
    else l.skew += (best - l.skew) / 32;
    l.skewed = true;
}
template <class Into> inline void LeadChoose(Into& l, Led& d, LONG64 now, double dt, double* at, float* q) {
    const double f = static_cast<double>(g_echo.freq), wish = d.need > 0 ? d.need > 0.65 ? 0.7 : d.need + 0.05 : 0.2, step = dt * 0.15;
    d.lag = d.lag > 0 ? d.lag + (wish - d.lag > step ? step : wish - d.lag < -step ? -step : wish - d.lag) : wish;
    const LONG64 t = now - l.skew - static_cast<LONG64>(d.lag * f);
    d.shown_at = t;
    const int have = d.count < kLeadKept ? d.count : kLeadKept;
    const LeadMoment *a = &d.kept[(d.count - have) % kLeadKept], *b = a;
    for (int i = d.count - have; i < d.count; ++i) {
        b = &d.kept[i % kLeadKept];
        if (b->time >= t) break;
        a = b;
    }
    if (a->time > t) b = a;
    const LeadMoment& newest = d.kept[(d.count - 1) % kLeadKept];
    l.wait.Add(static_cast<double>(now - l.skew - newest.time) / f);
    double far2 = 0;
    for (int k = 0; k < 3; ++k) far2 += static_cast<double>(b->at[k] - a->at[k]) * (b->at[k] - a->at[k]) * 1e-6;
    float w = b->time > a->time ? static_cast<float>(static_cast<double>(t - a->time) / static_cast<double>(b->time - a->time)) : 1;
    w = w < 0 ? 0 : w > 1 ? 1 : w;
    const double pace = b->time > a->time && far2 <= 25 ? sqrt(far2) * f / static_cast<double>(b->time - a->time) : d.pace, quick = 0.015 + dt * 1.4 * (pace > d.pace ? pace : d.pace);
    d.pace = pace;
    if (far2 > 25) w = 1;
    float p1[4], p2[4];
    double hop2 = 0;
    for (int k = 0; k < 3; ++k) at[k] = (a->at[k] + static_cast<double>(b->at[k] - a->at[k]) * w) / 1000, hop2 += (d.aim[k] - at[k]) * (d.aim[k] - at[k]);
    d.soft = d.soft > dt ? d.soft - dt : 0;
    if (d.wrote && hop2 > quick * quick) {
        for (int k = 0; k < 3; ++k) d.off[k] = hop2 < 25 ? d.off[k] + d.aim[k] - at[k] : 0;
        d.soft = 0.3;
    }
    memcpy(d.aim, at, sizeof(d.aim));
    const float over = d.soft > 0 && d.wrote ? 1 - expf(static_cast<float>(-dt / 0.08)) : 1;
    UnpackTurn(a->turn, p1), UnpackTurn(b->turn, p2), MixQuat(p1, p2, w, q);
    for (int j = 0; j < d.joints; ++j) {
        float* const o = d.want + static_cast<size_t>(j) * 8;
        float r1[3], r2[3], to[4];
        UnpackTurn(a->joint[j], p1), UnpackTurn(b->joint[j], p2), MixQuat(p1, p2, w, to), MixQuat(o, to, over, o);
        UnpackBone(a->bone[j], r1), UnpackBone(b->bone[j], r2);
        for (int k = 0; k < 3; ++k) o[4 + k] += (r1[k] + (r2[k] - r1[k]) * w - o[4 + k]) * over;
    }
}
inline void LeadGround(const double* at, const float* q, BYTE* place) {
    float turn[9];
    memcpy(place, at, 24), QuatToTurn(q, turn), memcpy(place + 24, turn, 36), memset(place + 60, 0, 4);
}
inline void LeadFallen(Lead& l, Led& d, const LeadPose& p, const LeadIn& in) {
    if (d.count < 2 || d.fallen >= 3 || Rd<uint32_t>(d.low, 0x68) & 0x14 || LeadHeld(d.body) || (d.fallen_at && in.now - d.fallen_at < g_echo.freq * 10)) return void(d.still_since = 0);
    const LeadMoment &a = d.kept[(d.count - 2) % kLeadKept], &b = d.kept[(d.count - 1) % kLeadKept];
    double apart2 = 0, me2 = 0, moved2 = 0, at[3];
    for (int k = 0; k < 3; ++k) {
        const double here = Rd<double>(d.body, 0xE8 + static_cast<size_t>(k) * 8);
        at[k] = p.at[k] / 1000.0, apart2 += (at[k] - here) * (at[k] - here), me2 += (in.me[k] - here) * (in.me[k] - here), moved2 += (a.at[k] - b.at[k]) * 1e-3 * (a.at[k] - b.at[k]) * 1e-3;
    }
    if (apart2 < 4 || me2 < 16 || moved2 > 0.01) return void(d.still_since = 0);
    if (!d.still_since) d.still_since = in.now;
    if (in.now - d.still_since < g_echo.freq * 2) return;
    alignas(32) BYTE place[0x40];
    float q[4];
    UnpackTurn(p.turn, q), LeadGround(at, q, place);
    d.still_since = 0, d.fallen_at = in.now, ++d.fallen, ++l.fallen_placed;
    PlaceBody(d.low, place);
}
inline LeadNo MayLead(Lead& l, Led& d, const Person& here, const LeadPose& p, const LeadBones& b, const LeadIn& in) {
    LeadNo no;
    if (!LeadFind(d, here.id, &no)) return no;
    if (b.state != 2 || b.name != p.name || in.now - d.news > g_echo.freq * 3 / 2 || d.count < 2) return LeadNo::NoNews;
    if ((p.what & 15) == kPuppetTaken) return LeadNo::Taken;
    double me2 = 0;
    for (int k = 0; k < 3; ++k) me2 += (p.at[k] / 1000.0 - in.me[k]) * (p.at[k] / 1000.0 - in.me[k]);
    const double edge = d.led ? kLeadOut : kLeadIn;
    if (!(me2 < edge * edge)) return LeadNo::Far;
    const int stands = StandsOf(d.low);
    if (stands != 4 && stands != 3) d.down_since = 0;
    if (stands == 3 && !d.down_since) d.down_since = in.now;
    else if (stands == 4 && !d.down_since) d.down_since = in.now;
    const bool hit_now = (d.led || p.what & kPoseFalls) && (stands == 2 || ((stands == 4 || stands == 3) && ((stands == 4 && p.what & kPoseBound) || static_cast<double>(in.now - d.down_since) < kLeadFalls * static_cast<double>(g_echo.freq))));
    if (stands != 1 && !hit_now) {
        if ((p.what & 15) != kPuppetUp && !d.led) LeadFallen(l, d, p, in);
        return LeadNo::MineDown;
    }
    if (Rd<uint32_t>(d.low, 0x68) & 0x14) return LeadNo::Scene;
    if (LeadHeld(d.body)) return LeadNo::Held;
    if (const uint32_t seat = CrewSeat(d.body)) {
        if ((seat ^ b.ride) < 2) return LeadNo::Sits;
        if (in.now - d.out_at > g_echo.freq) {
            alignas(32) BYTE place[0x40];
            const double at[3] = {p.at[0] / 1000.0, p.at[1] / 1000.0, p.at[2] / 1000.0};
            float q[4];
            UnpackTurn(p.turn, q), LeadGround(at, q, place), d.out_at = in.now, CrewOut();
            PlaceBody(d.low, place);
        }
        return LeadNo::Riding;
    }
    if (!d.mover[0x68] || Rd<BYTE*>(d.body, 0xC0) != d.mover) return LeadNo::Riding;
    if (p.what & kPoseRides && !b.ride) return LeadNo::HisRides;
    if (Rd<uint64_t>(d.body, 0x98) >> 9 & 1) return LeadNo::Aside;
    d.of = JointCount(PoseOf(d.model)), l.my_joints = d.of, l.his_joints = static_cast<int>(p.what >> 8);
    if (!d.of || static_cast<uint32_t>(d.of) != p.what >> 8) return LeadNo::Joints;
    d.joints = d.of < kLeadJoints ? d.of : kLeadJoints;
    return LeadNo::None;
}
inline bool LeadAgain(LeadNo why) { return why != LeadNo::MineDown && why != LeadNo::Scene && why != LeadNo::Held && why != LeadNo::Riding && why != LeadNo::Sits && why != LeadNo::Gone && why != LeadNo::NoParts; }
inline void FollowLead(Lead& l, const People& people, const LeadIn& in, double dt) {
    memset(l.no, 0, sizeof(l.no)), l.same = l.now = 0;
    for (Led& d : l.led) d.meets = false;
    OdradeksBegin();
    int room = 4;
    for (int i = 0; i < kPeople; ++i) {
        const LeadPose& p = l.his[i];
        const Person& there = people.his[i];
        if (p.state != 2 || there.state != 2 || p.name != there.name) continue;
        CalledSo how, his_how;
        const Person* const here = PersonCalled(people.mine, there.name, there.spot, there.kind, there.area, &how);
        PersonCalled(people.his, there.name, there.spot, there.kind, there.area, &his_how);
        if (!here || his_how != CalledSo::One) { ++l.no[static_cast<int>(LeadNo::NoPartner)]; continue; }
        ++l.same;
        const int at_mine = static_cast<int>(here - people.mine);
        Led& d = l.led[at_mine];
        const bool shows = p.what & kPoseFalls;
        if (FallsByMe(at_mine, here->id)) {
            if (d.led) LeadFree(l, d, LeadNo::MineDown, false, in.now);
            continue;
        }
        if (!Theirs(in, at_mine, here->id) && !shows) {
            BYTE *const body = d.led ? PuppetBody(here->id) : nullptr, *const low = body ? PuppetLow(body) : nullptr;
            if (low && StandsOf(low) != 1) LeadFree(l, d, LeadNo::MineDown, false, in.now);
            continue;
        }
        if (d.id != here->id || d.there != i) {
            LeadFree(l, d, LeadNo::Gone, false, in.now);
            memset(static_cast<void*>(&d), 0, sizeof(d)), d.id = here->id, d.there = i, d.seen = l.came[i].count > kLeadKept ? l.came[i].count - kLeadKept : 0;
        }
        d.meets = true;
        LeadNews(l, d, p, l.his_bones[i], in.now);
        if (BYTE* const body = PuppetBody(here->id)) OdradekShown(body, l.his_bones[i].odradek, l.his_bones[i].look);
        LeadNo no = MayLead(l, d, *here, p, l.his_bones[i], in);
        if (no != LeadNo::None) {
            ++l.no[static_cast<int>(no)], d.waits_since = 0;
            LeadFree(l, d, no, LeadAgain(no) && in.calm, in.now);
            continue;
        }
        double at[3], found[3], apart2 = 0, moved2 = 0, told2 = 0;
        float q[4];
        for (int k = 0; k < 3; ++k) found[k] = Rd<double>(d.body, 0xE8 + static_cast<size_t>(k) * 8);
        LeadChoose(l, d, in.now, dt, at, q);
        if (const uint32_t ride = l.his_bones[i].ride; !ride || !CrewCarry(ride, d.shown_at, at, q, d, dt)) d.ride = 0, d.truck = nullptr;
        for (int k = 0; k < 3; ++k) {
            apart2 += (at[k] - found[k]) * (at[k] - found[k]), told2 += (p.at[k] / 1000.0 - found[k]) * (p.at[k] / 1000.0 - found[k]);
            if (d.wrote) moved2 += (Rd<double>(d.place, static_cast<size_t>(k) * 8) - found[k]) * (Rd<double>(d.place, static_cast<size_t>(k) * 8) - found[k]);
        }
        l.apart.Add(sqrt(told2));
        if (d.led && d.wrote) ++l.writes, l.moved.Add(sqrt(moved2)), l.fought += moved2 > 0.05 * 0.05;
        if (!d.led) {
            const bool jump = apart2 > kLeadSoft * kLeadSoft, unseen = jump && Unseen(in, found) && Unseen(in, at);
            if (!d.waits_since) d.waits_since = in.now;
            if (!room || (d.freed_at && in.now - d.freed_at < g_echo.freq) || (jump && !unseen && in.now - d.waits_since < g_echo.freq * 3)) { ++l.no[static_cast<int>(LeadNo::Waits)]; continue; }
            int k = 0;
            while (k < kLeadMost && l.model[k]) ++k;
            if (k == kLeadMost) { ++l.no[static_cast<int>(LeadNo::Full)]; continue; }
            float turn[9];
            memcpy(turn, d.body + 0x100, 36), TurnToQuat(turn, d.from);
            for (int n = 0; n < 3; ++n) d.off[n] = jump ? 0 : found[n] - at[n];
            d.glide = jump || sqrt(apart2) < 0.25 * kLeadGlide ? 0.25 : sqrt(apart2) / kLeadGlide;
            d.w = jump ? 1.0f : 0.0f;
            alignas(32) BYTE place[0x40];
            if (jump) LeadGround(at, q, place), ++l.jumped, l.jumped_seen += !unseen;
            else memcpy(place, d.body + 0xE8, sizeof(place));
            PlaceBody(d.low, place);
            g_falls_seen += shows, --room, ++l.taken, d.led = true, d.led_since = in.now;
            l.slot[k] = at_mine, l.mover[k] = d.mover, l.brain[k] = d.brain, l.model[k] = d.model;
        }
        d.w = d.w + dt / 0.35 < 1 ? static_cast<float>(d.w + dt / 0.35) : 1.0f;
        for (int k = 0; k < 3; ++k) d.off[k] *= exp(-dt / (d.glide > 0 ? d.glide : 0.25)), at[k] += d.off[k];
        if (d.w < 1) MixQuat(d.from, q, d.w, q);
        alignas(32) BYTE place[0x40];
        LeadGround(at, q, place);
        Call<void>(kPlaceEntity, d.body, static_cast<const void*>(place));
        LeadPlace(d), d.wrote = true, ++l.now;
    }
    for (Led& d : l.led)
        if (!d.meets && d.id) LeadFree(l, d, LeadNo::NoPartner, in.calm, in.now), memset(static_cast<void*>(&d), 0, sizeof(d));
    OdradeksEnd();
    LONG many = 0;
    for (int k = 0; k < kLeadMost; ++k)
        if (l.model[k]) many = k + 1;
    InterlockedExchange(&l.many, many);
    l.most = l.now > l.most ? l.now : l.most;
}
inline void LeadStep(Lead& l, const People& people, const LeadIn& in) {
    const LONG64 now = in.now;
    const double dt = l.last && now > l.last ? static_cast<double>(now - l.last) / static_cast<double>(g_echo.freq) : 0;
    if (!in.world || !in.tells)
        for (int i = 0; i < kPeople; ++i)
            if (l.mine[i].state) l.mine[i] = {}, l.my_bones[i] = {};
    if (!in.world || !in.follows) {
        OdradeksBegin(), OdradeksEnd(), LeadNobody(l, LeadNo::End, in.calm, now), l.skewed = false, l.same = 0;
        for (Led& d : l.led)
            if (d.id) memset(static_cast<void*>(&d), 0, sizeof(d));
    }
    l.last = now;
    if (!in.world || dt <= 0) return;
    if (in.tells || in.follows) MyFalls(people, l.his, now);
    if (in.tells) TellLead(l, people, in, dt > 0.1 ? 0.1 : dt);
    if (in.follows) FollowLead(l, people, in, dt > 0.1 ? 0.1 : dt);
}

inline bool LeadRuns() { return g_lead.many && !g_lead.dead && !g_echo.off && Now() - g_lead.ticked < g_echo.freq * 2; }
inline int LeadAt(void* const volatile* list, const void* what) {
    for (int k = 0, n = g_lead.many; k < n && k < kLeadMost; ++k)
        if (list[k] == what) return k;
    return -1;
}
inline bool BtHeld(const void* mover);
inline void MoverStepHook(void* mover, void* message) {
    if (BtHeld(mover)) return;
    if (LeadRuns() && mover && LeadAt(g_lead.mover, mover) >= 0) return void(InterlockedIncrement64(&g_lead.mover_out));
    reinterpret_cast<void (*)(void*, void*)>(g_lead.hook[0].call_original)(mover, message);
}
inline void MoverMovesHook(void* mover, void* message) {
    if (BtHeld(mover)) return;
    if (LeadRuns() && mover && LeadAt(g_lead.mover, mover) >= 0) return;
    reinterpret_cast<void (*)(void*, void*)>(g_lead.hook[1].call_original)(mover, message);
}
template <int N> inline void OwnMoverHook(void* mover, void* message) {
    if (LeadRuns() && mover && LeadAt(g_lead.mover, mover) >= 0) return void(InterlockedIncrement64(&g_lead.mover_out));
    reinterpret_cast<void (*)(void*, void*)>(g_lead.own[N].call_original)(mover, message);
}
inline bool CatcherMind(const void* brain);
inline bool CatcherAnimated(BYTE* model);
inline void BrainPlansHook(void* brain, void* x) {
    if (CatcherMind(brain)) static_cast<BYTE*>(brain)[0x22] = 1;
    if (LeadRuns() && brain && LeadAt(g_lead.brain, brain) >= 0) static_cast<BYTE*>(brain)[0x22] = 1, InterlockedIncrement64(&g_lead.brain_out);
    reinterpret_cast<void (*)(void*, void*)>(g_lead.hook[2].call_original)(brain, x);
}
inline void BrainActsHook(void* brain, float dt) {
    const auto original = reinterpret_cast<void (*)(void*, float)>(g_lead.hook[3].call_original);
    if (!CatcherMind(brain) && (!LeadRuns() || !brain || LeadAt(g_lead.brain, brain) < 0)) return original(brain, dt);
    BYTE& out = static_cast<BYTE*>(brain)[0x1D0];
    const BYTE was = out;
    out = 1, original(brain, dt), out = was;
}
inline void LeadShown(int k, BYTE* model) {
    Led& d = g_lead.led[g_lead.slot[k]];
    if (!d.led || d.model != model || Rd<BYTE*>(model, 0x48) != d.body || Rd<uint64_t>(d.body, 0x320) != d.id) return;
    alignas(32) BYTE place[0x40];
    memcpy(place, d.place, sizeof(place));
    if (d.truck) CrewSeatNow(d, place);
    Call<void>(kPlaceEntity, d.body, static_cast<const void*>(place));
    BYTE* const pose = PoseOf(model);
    if (!pose || JointCount(pose) != d.of) return;
    float* const joint = Rd<float*>(pose, 0x30);
    for (int j = 0; j < d.joints; ++j) {
        float* const o = joint + static_cast<size_t>(j) * 12;
        const float* const v = d.want + static_cast<size_t>(j) * 8;
        MixQuat(o, v, d.w, o);
        for (int i = 4; i < 7; ++i) o[i] += (v[i] - o[i]) * d.w;
    }
    if (SetJoints(model, joint, d.of)) InterlockedIncrement(&d.shown), InterlockedIncrement64(&g_lead.shown);
}
inline void LeadAnimated(void* model) {
    if (CatcherAnimated(static_cast<BYTE*>(model))) return;
    if (!LeadRuns()) return;
    const int k = LeadAt(g_lead.model, model);
    if (k < 0) return;
    __try {
        LeadShown(k, static_cast<BYTE*>(model));
    } __except (FeatureFault(GetExceptionInformation(), &g_lead.dead, "people are led")) {
    }
}
inline bool Leads(uint64_t id) {
    if (!g_lead.many || g_lead.dead) return false;
    for (const Led& d : g_lead.led)
        if (d.led && d.id == id) return true;
    return false;
}

inline LeadIn LeadInNow(bool world) {
    const SkyIn line = SkyInNow(world && g_echo.sam_model);
    LeadIn in = {};
    in.calm = world && line.world && g_echo.sam_entity && !(g_echo.s.bits0 & kLeaveBits);
    in.world = in.calm && g_two_pcs && g_leave.phase == LeavePhase::Idle && line.open, in.now = Clock();
    in.tells = in.follows = in.world && !g_guest_elsewhere;
    if (g_puppets.dead) in.tells = !line.guest && in.tells, in.follows = !OwnsPeople();
    else in.theirs = g_puppets.theirs;
    if (g_two_pcs && g_pair.open) {
        AcquireSRWLockShared(&g_pair.wire.lock);
        if (const Line* n = g_net.play) in.weak = ToMicro(Now()) < n->weak_until, in.waiting = static_cast<int>(n->courier.next - n->courier.oldest);
        ReleaseSRWLockShared(&g_pair.wire.lock);
    }
    if (in.world) memcpy(in.me, static_cast<const BYTE*>(g_echo.sam_entity) + 0xE8, 24), memcpy(in.him, g_body.spot, 24);
    return in;
}
inline void TellCrowd() {
    if (kSeat != 1) return;
    for (int i = 0; i < 96 && i < kPeople; ++i) {
        const Person& p = g_people.mine[i];
        const LONG64 id = p.state == 2 && p.kind >> 8 ? static_cast<LONG64>(p.id) : 0;
        if (g_crowd[i].id != id) g_crowd[i].id = id;
        const LONG led = id && g_lead.led[i].id == p.id && g_lead.led[i].led;
        if (g_crowd[i].led != led) g_crowd[i].led = led;
    }
}
inline void LeadStep(bool world) {
    if (!g_lead.on || (!g_two_pcs && !g_lead.many)) return;
    InterlockedExchange64(&g_lead.ticked, Now());
    TellCrowd();
    Guarded(&g_lead.dead, "people are led", [&] {
        LeadIn in = LeadInNow(world);
        if (in.world && in.follows) in.sees = MyCamera(in.cam);
        LeadStep(g_lead, g_people, in);
    });
    if (g_lead.dead && g_lead.many) {
        Guarded(&g_lead.free_dead, "people are let go", [&] { LeadNobody(g_lead, LeadNo::End, world && !(g_echo.s.bits0 & kLeaveBits), Clock()); });
        InterlockedExchange(&g_lead.many, 0);
    }
    if (g_lead.dead)
        for (int i = 0; i < kPeople; ++i) g_lead.mine[i].state = g_lead.my_bones[i].state = 0;
}

inline void PrepareLead(NearPage& page) {
    static const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMoverStep, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0xFA}},
        {0x1CA3333, 5, {0xFF, 0x50, 0x68, 0x84, 0xC0}},
        {kBikeStep, 11, {0x40, 0x53, 0x56, 0x57, 0x48, 0x81, 0xEC, 0x90, 0x00, 0x00, 0x00}},
        {kBikeMoves, 10, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20}},
        {kDroneStep, 10, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30}},
        {kDroneMoves, 10, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20}},
        {0x1CB6873, 7, {0x48, 0x81, 0xC1, 0x40, 0x09, 0x00, 0x00}},
        {0x1AE5FE3, 7, {0x48, 0x81, 0xC1, 0x60, 0x09, 0x00, 0x00}},
        {kMoverMoves, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0xF2}},
        {0x1CA3AC3, 5, {0xFF, 0x50, 0x68, 0x84, 0xC0}},
        {kBrainPlans, 16, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48}},
        {0x37BEE2, 10, {0x80, 0x7B, 0x22, 0x00, 0x74, 0x09, 0xC6, 0x43, 0x22, 0x00}},
        {kBrainActs, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x60, 0x0F, 0xB6, 0x41, 0x23, 0x48, 0x8B}},
        {0x18BAAE5, 7, {0x80, 0xB9, 0xD0, 0x01, 0x00, 0x00, 0x00}},
        {kFeetAt, 12, {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x70}},
        {0x1CB62D5, 7, {0x48, 0x81, 0xC1, 0x40, 0x09, 0x00, 0x00}},
        {0x1CB62E4, 8, {0x48, 0x83, 0xBF, 0x30, 0x0C, 0x00, 0x00, 0x00}},
        {0x1CB62F2, 16, {0xC5, 0xFC, 0x10, 0x80, 0xE8, 0x00, 0x00, 0x00, 0xC5, 0xFC, 0x11, 0x87, 0x38, 0x0C, 0x00, 0x00}},
        {0x81B766, 4, {0x48, 0x8B, 0x79, 0x50}},
        {0x7408F6, 4, {0xC6, 0x41, 0x58, 0x01}},
        {0x1CF7305, 7, {0x48, 0x8B, 0x88, 0xC0, 0x00, 0x00, 0x00}},
        {0x5774F2, 11, {0xC6, 0x81, 0xBE, 0x4D, 0x00, 0x00, 0x01, 0xC6, 0x41, 0x20, 0x01}},
    };
    g_lead.on = false;
    bool same = kLeadPeople && g_people.on && g_puppets.on;
    for (const auto& k : known) same = same && !memcmp(g_echo.base + k.at, k.bytes, k.n);
    if (!same || Rd<const BYTE*>(g_echo.base, kBrainVtable + 0x28) != g_echo.base + kBrainPlans || Rd<const BYTE*>(g_echo.base, kBrainVtable + 0xB0) != g_echo.base + kBrainActs) return;
    const struct { uint32_t at; const void* to; } in[] = {{kMoverStep, reinterpret_cast<const void*>(&MoverStepHook)}, {kMoverMoves, reinterpret_cast<const void*>(&MoverMovesHook)},
                                                          {kBrainPlans, reinterpret_cast<const void*>(&BrainPlansHook)}, {kBrainActs, reinterpret_cast<const void*>(&BrainActsHook)}};
    for (int i = 0; i < 4; ++i)
        if (!g_lead.hook[i].Prepare(page, g_echo.base + in[i].at, in[i].to, 10)) return;
    const struct { uint32_t at; const void* to; int steal; } own[] = {{kBikeStep, reinterpret_cast<const void*>(&OwnMoverHook<0>), 11}, {kBikeMoves, reinterpret_cast<const void*>(&OwnMoverHook<1>), 10},
                                                                       {kDroneStep, reinterpret_cast<const void*>(&OwnMoverHook<2>), 10}, {kDroneMoves, reinterpret_cast<const void*>(&OwnMoverHook<3>), 10}};
    for (int i = 0; i < 4; ++i)
        if (!g_lead.own[i].Prepare(page, g_echo.base + own[i].at, own[i].to, own[i].steal)) return;
    g_lead.on = true;
    PrepareMuleOdradeks(page);
}
inline void CloseLead() {
    CloseMuleOdradeks();
    for (Detour& d : g_lead.hook) d.Disable();
    for (Detour& d : g_lead.own) d.Disable();
    g_lead.on = false;
}
inline void OpenLead() {
    if (!g_lead.on) return;
    bool in = g_want_apart;
    for (Detour& d : g_lead.hook) in = in && d.Enable();
    for (Detour& d : g_lead.own) in = in && d.Enable();
    if (!in) return CloseLead();
    OpenMuleOdradeks();
}

inline void LogLead() {
    Lead& l = g_lead;
    if (!g_log_now || !(g_two_pcs || l.dead)) return;
    const char* const off = !kLeadPeople ? " (SWITCHED OFF)" : l.on ? "" : " (OFF: the game's code differs)";
    const LONG64 now = Now(), bits = g_net.play ? g_net.play->mine.bits[kPoseTable] + g_net.play->mine.bits[kBonesTable] : 0;
    const double s = l.logged ? static_cast<double>(now - l.logged) / static_cast<double>(g_echo.freq) : 0;
    const double kb = s > 0 && bits >= l.logged_bits ? static_cast<double>(bits - l.logged_bits) / 8192 / s : 0;
    l.logged = now, l.logged_bits = bits;
    if (!OwnsPeople() || l.most) {
        const auto no = [&](LeadNo w) { return l.no[static_cast<int>(w)]; };
        const auto freed = [&](LeadNo w) { return l.freed[static_cast<int>(w)]; };
        g_log_now("people led%s%s: %d now (most %d) of %d told that are here too | from the host's place %.2f m on average, %.2f at most | the game moved one of them against it %lld of %lld times (%.2f m at most) | "
                  "newest news %.0f ms old, %.0f at most | begun %d, of them jumped %d (%d in my sight)",
                  off, l.dead ? " (OFF AFTER A FAULT)" : "", l.now, l.most, l.same, l.apart.Mean(), l.apart.most, l.fought, l.writes, l.moved.most, l.wait.Mean() * 1000, l.wait.most * 1000.0f, l.taken, l.jumped, l.jumped_seen);
        g_log_now("people led, not now: no news %d, not here %d, boss %d, taken away %d, too far %d, down here %d, in a scene %d, rides here %d, rides there %d, somebody holds him %d, put aside %d, parts missing %d, "
                  "other joints %d (there %d, here %d), waits %d, no room %d, refused %ld",
                  no(LeadNo::NoNews), no(LeadNo::NoPartner), no(LeadNo::Boss), no(LeadNo::Taken), no(LeadNo::Far), no(LeadNo::MineDown), no(LeadNo::Scene), no(LeadNo::Riding), no(LeadNo::HisRides), no(LeadNo::Held),
                  no(LeadNo::Aside), no(LeadNo::NoParts), no(LeadNo::Joints), l.his_joints, l.my_joints, no(LeadNo::Waits), no(LeadNo::Full), l.refused);
        g_log_now("people led, let go so far: no news %d, not here %d, too far %d, fell here %d, scene %d, rides %d and %d, held %d, put aside %d, other joints %d, gone %d, taken away %d, the end %d | "
                  "left out: steps of their feet %lld, of their heads %lld; poses shown %lld | who lies was laid where he lies there %d",
                  freed(LeadNo::NoNews), freed(LeadNo::NoPartner), freed(LeadNo::Far), freed(LeadNo::MineDown), freed(LeadNo::Scene), freed(LeadNo::Riding), freed(LeadNo::HisRides), freed(LeadNo::Held), freed(LeadNo::Aside),
                  freed(LeadNo::Joints), freed(LeadNo::Gone) + freed(LeadNo::NoParts), freed(LeadNo::Taken), freed(LeadNo::End), l.mover_out, l.brain_out, l.shown, l.fallen_placed);
    }
    if (OwnsPeople() || l.poses) {
        g_log_now("people led by this PC%s%s: told %d, poses %lld, %.1f KB/s | joints %d to %d, no pose %d, too many joints %d, held back for the line %d", off, l.dead ? " (OFF AFTER A FAULT)" : "", l.told, l.poses, kb, l.least_joints,
                  l.most_joints, l.no_model, l.too_many_joints, l.held_back);
    }
    if (g_falls_shown || g_falls_seen) g_log_now("falls: mine shown to the others %d, theirs seen here %d", g_falls_shown, g_falls_seen);
    LogMuleOdradeks();
    l.apart = l.moved = l.wait = {};
}

}
