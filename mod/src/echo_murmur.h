#pragma once

namespace ds2coop {

constexpr int kMurmurTable = 51, kMurmurs = 128, kMurmurQueue = 256;
constexpr double kMurmurRate = 40, kMurmurLate = 0.7;
struct Murmur {
    uint64_t key;
    LONG64 when;
    uint32_t name;
    BYTE slot, voice, zero[2];
    Id sound;
};
struct MurmurAsk { volatile LONG ready; uint64_t who; LONG64 when; Id sound; BYTE voice; };
struct Murmurs {
    Murmur mine[kMurmurs] = {}, his[kMurmurs] = {}, inbox[kMurmurs] = {}, due[kMurmurs] = {};
    uint64_t seen[kMurmurs * 2] = {}, number = 0;
    int waiting = 0, dues = 0, seens = 0;
    MurmurAsk ask[kMurmurQueue] = {};
    volatile LONG written = 0, lost = 0, on = 0, dead = 0, refused = 0, muted = 0, talks = 0;
    double tokens = 0;
    LONG64 last = 0;
    int told = 0, voices = 0, far_off = 0, held = 0, played = 0, played_voices = 0, late = 0, not_led = 0, no_file = 0, no_part = 0, out_of_reach = 0;
};
inline Murmurs g_murmurs;

inline bool MurmurName(const char* name) {
    return (!strncmp(name, "sd_sfx_", 7) || !strncmp(name, "se_sfx_", 7)) && !strstr(name, "_lp") && VolleyRank(name) < 2;
}
inline void NoteMurmur(uint64_t who, BYTE* sound, bool voice) {
    Murmurs& m = g_murmurs;
    if (!m.on || m.dead || !who || !sound) return;
    __try {
        const Id id = Name(sound);
        if (None(id)) return;
        MurmurAsk& q = m.ask[static_cast<uint32_t>(InterlockedIncrement(&m.written) - 1) % kMurmurQueue];
        if (InterlockedCompareExchange(&q.ready, 1, 0)) return void(InterlockedIncrement(&m.lost));
        q.who = who, q.when = Clock(), q.sound = id, q.voice = voice;
        InterlockedExchange(&q.ready, 2);
    } __except (FeatureFault(GetExceptionInformation(), &g_murmurs.dead, "sounds of enemies")) {
    }
}
inline void MurmurHeard(CrowdOne* who, BYTE* wrapper, BYTE* sound) {
    if (who->led || !sound || sound[0x74] || wrapper[0x100] == 1 || !(Rd<uint32_t>(wrapper, 0x40) & 1)) return;
    char name[64];
    CopyName(name, Rd<const char*>(sound, 0xB0));
    if (MurmurName(name)) NoteMurmur(static_cast<uint64_t>(who->id), sound, false);
}
inline void MurmurSays(CrowdOne* who, BYTE* sound) {
    if (!who->led) NoteMurmur(static_cast<uint64_t>(who->id), sound, true);
}
inline void MurmurSilent(BYTE* inst) {
    const float none = 0;
    if (const float own = Rd<float>(inst, 0x124); !(own >= 0 && own <= 4)) return;
    Hush(inst), memcpy(inst + 0x124, &none, 4), InterlockedIncrement(&g_murmurs.muted);
}
inline bool MurmurMutes(CrowdOne* who) { return who->led && g_murmurs.on && !g_murmurs.dead; }

inline bool MurmurTalks(const BYTE* owner) {
    CrowdOne* const one = CrowdOf(owner);
    if (!one || !MurmurMutes(one)) return true;
    return InterlockedIncrement(&g_murmurs.talks), false;
}

constexpr Field kMurmurSent[] = {{offsetof(Murmur, when), 8, true}, {offsetof(Murmur, name), sizeof(Murmur) - offsetof(Murmur, name), false}};
inline void SetMurmurTable(Tables* all, const TableSet& in) {
    Murmur* const list = in.shells == g_shots.his ? g_murmurs.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_murmurs.mine : nullptr;
    if (!list || all->tables > kMurmurTable) return;
    FillTables(all, kMurmurTable);
    Table& t = all->table[kMurmurTable];
    all->tables = kMurmurTable + 1;
    t.first = reinterpret_cast<BYTE*>(list), t.stride = sizeof(Murmur), t.slots = kMurmurs, t.field = kMurmurSent, t.fields = 2, t.with = &g_murmurs;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) { return *key = As<Murmur>(e).key, As<Murmur>(e).key != 0; };
    t.begin = [](const Table&, BYTE* e) { As<Murmur>(e).key = 0; };
    t.good = [](const Table&, const BYTE* e) {
        const Murmur& m = As<Murmur>(e);
        const bool good = m.when > 0 && m.name && m.slot < kPeople && m.voice < 2 && !m.zero[0] && !m.zero[1] && !None(m.sound);
        if (!good) InterlockedIncrement(&g_murmurs.refused);
        return good;
    };
    t.ready = [](const Table&, BYTE* e, uint64_t key) {
        As<Murmur>(e).key = key;
        if (g_murmurs.waiting < kMurmurs) g_murmurs.inbox[g_murmurs.waiting++] = As<Murmur>(e);
    };
    t.end = [](const Table&, BYTE* e) { As<Murmur>(e) = {}; };
}

inline void TellMurmurs(Murmurs& m, const VolleyIn& in, double dt) {
    m.tokens += dt * (in.weak ? kMurmurRate / 2 : kMurmurRate), m.tokens = m.tokens > kMurmurRate / 2 ? kMurmurRate / 2 : m.tokens;
    const uint32_t first = static_cast<uint32_t>(m.written);
    for (int i = 0; i < kMurmurQueue; ++i) {
        MurmurAsk& q = m.ask[(first + static_cast<uint32_t>(i)) % kMurmurQueue];
        if (q.ready != 2) continue;
        const MurmurAsk a = {0, q.who, q.when, q.sound, q.voice};
        InterlockedExchange(&q.ready, 0);
        const Person* const who = PersonOfId(in.people, a.who);
        if (!who || !who->name) continue;
        if (!(PersonFar2(who->at, in.him) < (a.voice ? 150.0 * 150 : 60.0 * 60))) { ++m.far_off; continue; }
        if (m.tokens < 1 && !a.voice) { ++m.held; continue; }
        int at = 0;
        while (at < kMurmurs && m.mine[at].key) ++at;
        if (at == kMurmurs) { ++m.held; continue; }
        if (!m.number) m.number = static_cast<uint64_t>(in.now >> 8);
        Murmur e = {};
        e.when = a.when, e.name = who->name, e.slot = static_cast<BYTE>(who - in.people), e.voice = a.voice, e.sound = a.sound, e.key = 1ull << 63 | ++m.number;
        m.mine[at] = e, m.tokens -= 1, ++m.told, m.voices += a.voice;
    }
    for (Murmur& e : m.mine)
        if (e.key && in.now - e.when > g_echo.freq) e = {};
}
inline int MurmurPlay(Murmurs& m, const Murmur& e, const VolleyIn& in) {
    const double f = static_cast<double>(g_echo.freq);
    const Person& there = in.his[e.slot];
    CalledSo how;
    const Person* const here = there.state == 2 && there.name == e.name ? PersonCalled(in.people, there.name, there.spot, there.kind, there.area, &how) : nullptr;
    const Led* led = nullptr;
    if (here)
        for (const Led& d : in.lead->led)
            if (d.led && d.id == here->id) led = &d;
    BYTE* const sound = Find(e.sound, Kind::Sound);
    const LONG64 moment = in.now - (in.lead->skewed ? in.lead->skew : 0) - static_cast<LONG64>((led ? led->lag : kVolleyLag) * f);
    if (moment < e.when) return e.when - moment > g_echo.freq * 3 ? (++m.late, -1) : 0;
    if (static_cast<double>(moment - e.when) > kMurmurLate * f) return ++(sound ? m.late : m.no_file), -1;
    if (!led) return ++m.not_led, -1;
    if (!sound) return 0;
    BYTE *const body = PuppetBody(here->id), *const system = Global(kSoundSystem), *const comp = body ? static_cast<BYTE*>(FindComponent(body, kTypeSounds)) : nullptr;
    if (!system || !system[0x20] || !comp || !Rd<void*>(comp, 0x40)) return ++m.no_part, -1;
    double far2 = 0;
    for (int k = 0; k < 3; ++k) far2 += (Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8) - in.me[k]) * (Rd<double>(body, 0xE8 + static_cast<size_t>(k) * 8) - in.me[k]);
    const float reach = ReachAt(sound);
    if (!(far2 < static_cast<double>(reach) * reach)) return ++m.out_of_reach, -1;
    alignas(16) BYTE joint[0x50], shape[0x20] = {};
    Identity(joint, 0, 0.1f, e.voice ? 1.6f : 1.0f);
    ModAsks(comp, sound);
    reinterpret_cast<void (*)(BYTE*, BYTE*, uint32_t, const BYTE*, const BYTE*)>(g_echo.base + kPlayOnce)(comp, sound, kOfMod | kThreeD, joint, shape);
    return ++m.played, m.played_voices += e.voice, 1;
}
inline void PlayMurmurs(Murmurs& m, const VolleyIn& in) {
    for (int i = 0; i < m.waiting; ++i) {
        const Murmur& e = m.inbox[i];
        bool again = false;
        for (uint64_t k : m.seen) again = again || k == e.key;
        if (again) continue;
        m.seen[m.seens++ % (kMurmurs * 2)] = e.key;
        if (m.dues < kMurmurs) m.due[m.dues++] = e;
    }
    m.waiting = 0;
    int left = 0;
    for (int i = 0; i < m.dues; ++i)
        if (!MurmurPlay(m, m.due[i], in)) m.due[left] = m.due[i], ++left;
    m.dues = left;
}
inline void MurmurStep(bool world) {
    Murmurs& m = g_murmurs;
    if (m.dead) return void(InterlockedExchange(&m.on, 0));
    Guarded(&m.dead, "sounds of enemies", [&] {
        VolleyIn in = VolleyInNow(world);
        const LeadIn lead = LeadInNow(world);
        in.tells = lead.tells, in.plays = lead.follows && !(g_echo.s.bits0 & kLeaveBits), in.weak = lead.weak;
        if (lead.world) memcpy(in.me, lead.me, 24), memcpy(in.him, lead.him, 24);
        const double dt = m.last && in.now > m.last ? static_cast<double>(in.now - m.last) / static_cast<double>(g_echo.freq) : 0;
        m.last = in.now;
        InterlockedExchange(&m.on, (in.tells || in.plays) && in.sounds);
        if (in.tells) TellMurmurs(m, in, dt > 0.1 ? 0.1 : dt);
        else
            for (Murmur& e : m.mine) e = {};
        if (in.plays && in.sounds) PlayMurmurs(m, in);
        else m.waiting = m.dues = 0;
    });
}
inline void LogMurmurs() {
    const Murmurs& m = g_murmurs;
    if (!g_log_now || !(g_two_pcs || m.dead)) return;
    g_log_now("sounds of enemies%s: told %d, %d of them voices (too far from him %d, too many %d, lost %ld) | played here %d, %d of them voices; not: late %d, no file %d, not led %d, no sound part %d, out of reach %d, no sense %ld | made up by led ones and refused %ld, talks %ld",
              m.dead ? " (OFF AFTER A FAULT)" : "", m.told, m.voices, m.far_off, m.held, m.lost, m.played, m.played_voices, m.late, m.no_file, m.not_led, m.no_part, m.out_of_reach, m.refused, m.muted, m.talks);
}

}
