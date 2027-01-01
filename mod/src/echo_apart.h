#pragma once
#include "echo_pack.h"
#include "echo_list.h"
#include "echo_tables.h"
#include "echo_line.h"
#include "echo_net.h"

namespace ds2coop {

constexpr uint64_t BuildNumber(const char* name) {
    uint64_t h = 14695981039346656037ull;
    for (; *name; ++name) h = (h ^ static_cast<BYTE>(*name)) * 1099511628211ull;
    return h;
}
constexpr uint64_t BuildOf(const char* name, const char* built) { return BuildNumber(name) ^ (BuildNumber(built) * 0x9E3779B97F4A7C15ull); }
constexpr uint64_t kModBuild = BuildOf(kEchoBuild, kBuiltAt);
constexpr int64_t kHomeDelay = 50000;
struct Apart {
    PoseRecord* ring;
    GroundNote* ground;
    Frame* frames;
    LONG64 framed;
    volatile LONG64 poses;
    TableSet mine, none_in, none_out;
    LONG64 sent;
    Line *rec, *play;
    Wire wire;
    int64_t lost_at;
    int meetings, shown, no_gear;
    LONG64 cost, most;
    LONG steps;
    volatile LONG dead;
    bool started;
    bool alone_file;
};
inline Apart g_net = {};
inline bool ListsAreReal(const TableSet& in) { return in.shells && (in.shells == g_shots.his || in.shells == g_net.mine.shells); }

template <class T> inline T* Room(size_t n = 1) { return static_cast<T*>(VirtualAlloc(nullptr, sizeof(T) * n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); }
inline bool RoomForAll(TableSet* s) {
    *s = {Room<Steps>(), Room<SoundNote>(kNotes), Room<Effect>(kEffects), Room<FxNote>(kFx), Room<Piece>(kPieces), Room<Lights>(), Room<Looks>(), Room<Curtain>(kCurtains), Room<Shell>(kShells), Room<Filings>()};
    if (!(s->streams = Room<Stream>(kStreams))) return false;
    return s->steps && s->sounds && s->effects && s->moves && s->pieces && s->lamps && s->looks && s->curtains && s->shells && s->filed;
}
inline bool SetApart() {
    Apart& a = g_net;
    if (!a.ring) {
        a.ring = Room<PoseRecord>(kRing), a.ground = Room<GroundNote>(kRing), a.frames = Room<Frame>(kFrames), a.rec = Room<Line>(), a.play = Room<Line>();
        if (!a.ring || !a.ground || !a.frames || !a.rec || !a.play || !RoomForAll(&a.mine) || !RoomForAll(&a.none_in) || !RoomForAll(&a.none_out)) return false;
        FreshLine(a.rec), FreshLine(a.play);
    }
    g_my_ring = a.ring, g_my_poses = &a.poses, g_my_ground = a.ground, g_my_frames = &a.frames, g_my_framed = &a.framed;
    g_my_steps = a.mine.steps, g_my_note = a.mine.sounds, g_my_effect = a.mine.effects, g_my_fx = a.mine.moves, g_my_piece = a.mine.pieces;
    g_my_lights = a.mine.lamps, g_my_curtain = a.mine.curtains, g_my_shell = a.mine.shells, g_my_filed = a.mine.filed;
    g_my_stream = a.mine.streams;
    a.mine.looks = &g_my_looks;
    g_apart = true;
    return true;
}
inline void SetTogether() {
    g_apart = false;
    g_my_ring = g_echo.ring, g_my_poses = &g_echo.ring_count, g_my_ground = g_feet.note, g_my_frames = &g_items.ring, g_my_framed = &g_items.frames;
    g_my_steps = &g_steps, g_my_note = g_voices.note, g_my_effect = g_effects.effect, g_my_fx = g_fx.note, g_my_piece = g_items.piece;
    g_my_lights = &g_lights, g_my_curtain = g_fx.curtain, g_my_shell = g_shots.his, g_my_filed = nullptr;
    g_my_stream = g_streams.his;
    g_show.lag = 0;
}

inline void NoteMyGround(BYTE* sam) {
    const BYTE* skeleton = SkeletonOf(ModelFile(sam));
    if (!skeleton || (g_feet.skeleton && g_feet.skeleton != skeleton && g_body.entity) || !FindLegs(skeleton)) return;
    NoteGround(Rd<const BYTE*>(skeleton, 0x38));
}
inline bool RecordMine(BYTE* sam, NewMoment* out) {
    Apart& a = g_net;
    if (!sam || !g_echo.sam_model || !a.poses) return false;
    const PoseRecord& r = a.ring[(a.poses - 1) % kRing];
    Guarded(&g_voices.state_dead, "what my Sam is doing", [&] { ReadState(sam); });
    Guarded(&g_feet.dead, "feet on the ground", [&] { NoteMyGround(sam); });
    const Frame* f = NewestFrame();
    if (g_items.fresh && f) Guarded(&g_items.effects_dead, "his look", [&] { RecordLooks(sam, f); });
    if (!f) return ++a.no_gear, false;
    if (r.qpc <= a.sent) return false;
    a.sent = r.qpc;
    *out = {&r, f, &a.ground[(a.poses - 1) % kRing], ToMicro(r.qpc)};
    return true;
}
inline void ForgetMine() {
    ForgetMyEffects(), ForgetMyLooks();
}

inline void ShowMoment(const PackedMoment& m, int64_t when) {
    if (!FrameRoom(&g_items.ring)) return;
    const LONG64 n = g_echo.ring_count, k = g_items.frames, qpc = FromMicro(when);
    PoseRecord& r = g_echo.ring[n % kRing];
    Frame& f = g_items.ring[k % kFrames];
    FromMoment(m, &r, &f, &g_feet.note[n % kRing], qpc);
    for (int i = 0; i < f.items; ++i)
        if (Piece& q = g_items.piece[f.item[i].slot]; q.used && q.id == f.item[i].id) q.seen = qpc;
    MemoryBarrier();
    InterlockedIncrement64(&g_echo.ring_count);
    ++g_items.frames, ++g_net.shown;
    WalkPath(r.transform, qpc);
}
inline bool Meet(int64_t now) {
    Apart& a = g_net;
    uint64_t mark[2];
    if (!AnyNumbers(mark, sizeof(mark))) return false;
    FreshLine(a.rec), FreshLine(a.play);
    const uint64_t game = g_echo.size;
    a.rec->delay = a.play->delay = kHomeDelay, g_show.lag = FromMicro(kHomeDelay);
    ++a.meetings;
    return OpenLine(a.rec, {game, kModBuild, mark[0] | 1}, a.mine, a.none_in, now, &WireOut, &a.wire.end[0]) &&
           OpenLine(a.play, {game, kModBuild, mark[1] | 2}, a.none_out, Played(), now, &WireOut, &a.wire.end[1]);
}
inline const char* WhyClosed(LineEnd e) {
    static const char* const why[] = {"nothing", "the other PC stopped answering", "the other PC left", "another version of the game", "another version of the mod", "what came made no sense"};
    return why[static_cast<int>(e)];
}
inline void NetStep(bool world, BYTE* sam) {
    Apart& a = g_net;
    const LONG64 t0 = Now();
    NewMoment fresh = {};
    const bool has = world && RecordMine(sam, &fresh);
    if (!world) ForgetMine();
    AcquireSRWLockExclusive(&a.wire.lock);
    __try {
        const int64_t now = ToMicro(Now());
        a.wire.last_step = now;
        const bool lost = a.rec->state == LineState::Closed || a.play->state == LineState::Closed;
        if (lost && !a.lost_at) {
            a.lost_at = now;
            Event("line: over (mine: %s, his: %s), a new one in 2 s", WhyClosed(a.rec->end), WhyClosed(a.play->end));
        }
        if (lost && now - a.lost_at > 2 * kSecond) a.lost_at = 0, Meet(now);
        const LineState was = a.play->state;
        StepLine(a.rec, now, has ? &fresh : nullptr), StepLine(a.play, now, nullptr);
        ReadLine(a.play, now, [](const PackedMoment& m, int64_t when) { ShowMoment(m, when); });
        ReadLine(a.rec, now, [](const PackedMoment&, int64_t) {});
        static bool told = false;
        if (!told && was == LineState::Open) told = true, Event("line: open, both ends on this PC");
    } __finally {
        ReleaseSRWLockExclusive(&a.wire.lock);
    }
    const LONG64 took = Now() - t0;
    a.cost += took, a.most = took > a.most ? took : a.most, ++a.steps;
}
inline void StartLine() {
    if (!SetApart()) Event("line: no memory for it, he plays from my own recordings as before");
}
inline void OpenApart() {
    g_net.started = true;
    if (!OpenWire(&g_net.wire)) return SetTogether(), Event("line: no connection on this PC (%s), he plays from my own recordings as before", g_net.wire.error);
    if (!Meet(ToMicro(Now())) || !RunWire(&g_net.wire, g_net.rec, g_net.play)) return SetTogether(), CloseWire(&g_net.wire), Event("line: could not start, he plays from my own recordings as before");
    Event("line: he is played only from what comes over 127.0.0.1");
}
inline void StartApart() {
    if (SetApart()) OpenApart();
}
template <class F> inline void LogApart(F log) {
    const Apart& a = g_net;
    if (!g_apart || g_two_pcs) return;
    if (!a.started) return void(log("line: not chosen yet (coop.txt is read at the first step of the game)"));
    const Line &r = *a.rec, &p = *a.play;
    static LONG64 bytes = 0, cost = 0, at = 0;
    static LONG steps = 0;
    const LONG64 now = Now();
    const double s = at ? static_cast<double>(now - at) / static_cast<double>(g_echo.freq) : 5, us = 1e6 / static_cast<double>(g_echo.freq);
    log("line inside this PC only (%s, nobody is called): %s%s | meetings %d, started over %d, moments that made no sense %d, asked again for that %d | %.1f KB/s, packets %d of %d, refused %d, twice %d, loss %d%% | moments %d, shown %d, missing %d, late %d, off time %d | there and back %.1f ms | step %.0f us, worst %.0f us",
        a.alone_file ? "coop.txt says alone" : "no coop.txt",
        p.state == LineState::Open ? "open" : p.state == LineState::Calling ? "calling" : "over: ", p.state == LineState::Closed ? WhyClosed(p.end) : "", a.meetings, r.started_over + p.started_over, r.unpacker.bad + p.unpacker.bad, r.asked_for_senseless + p.asked_for_senseless,
        static_cast<double>(r.bytes_out - bytes) / 1024 / s, p.packets_in, r.packets_out, p.refused + r.refused, p.twice, p.loss, r.moments_out, a.shown, p.skipped, p.late, p.off_time, static_cast<double>(p.trip) / 1000,
        a.steps != steps ? static_cast<double>(a.cost - cost) * us / (a.steps - steps) : 0.0, static_cast<double>(a.most) * us);
    const LONG64* b = r.mine.bits;
    log("line, lists in KB: names %.1f, steps %.1f, sounds %.1f, effects %.1f, trails %.1f, items %.1f, lamps %.1f, look %.1f, shader numbers %.1f, lamp colours %.1f, sound numbers %.1f, scanners %.1f, empty cases %.1f | refused %d, passed over %d, no room %ld, look without an id %ld, waiting for an answer %u | not sent %ld%s",
        b[0] / 8192.0, b[1] / 8192.0, b[2] / 8192.0, b[3] / 8192.0, b[4] / 8192.0, b[5] / 8192.0, b[6] / 8192.0, b[7] / 8192.0, b[8] / 8192.0, b[9] / 8192.0, b[10] / 8192.0, b[11] / 8192.0, b[12] / 8192.0, p.his.refused, r.mine.skipped,
        g_my_looks.no_room, g_my_looks.nameless, r.courier.next - r.courier.oldest, a.wire.unsent, a.wire.dead ? ", THE THREAD HAS STOPPED" : a.dead ? ", SWITCHED OFF" : "");
    static int told = 0;
    for (; told < p.his.odds; ++told) {
        const Odd& o = p.his.odd[told];
        const int* n = p.his.odd_in;
        log("line: entry %d made no sense: table %d, %s, place %u, path %u | so far per table %d %d %d %d %d %d %d %d %d %d %d %d", told + 1, o.table, o.what == kBegin ? "new" : "changed", o.slot, o.count, n[0], n[1], n[2], n[3],
            n[4], n[5], n[6], n[7], n[8], n[9], n[10], n[11]);
        auto numbers = [&](const char* name, const uint32_t* w, int count) {
            char text[400];
            for (int i = 0, lines = 0; i < count && lines < 6; ++lines) {
                int len = 0;
                for (text[0] = 0; i < count && len < 370; ++i)
                    if (w[i]) len += sprintf_s(text + len, sizeof(text) - static_cast<size_t>(len), " %d:%X", i, w[i]);
                if (len) log("line:   %s%s", name, text);
            }
        };
        numbers("entry", o.word, o.words), numbers("newest place", o.element, o.more);
    }
    bytes = r.bytes_out, cost = a.cost, steps = a.steps, at = now;
}
}
#include "world_pause.h"
#include "echo_pair.h"
#include "game_about.h"
#include "lan_find.h"
#include "versions_meet.h"
#include "steam_calls.h"
#include "steam_wire.h"
#include "online_rules.h"
#include "steam_lobby.h"
namespace ds2coop {
inline void ChooseLine(PairFile file, const Pair& pair) {
    g_net.started = true;
    g_pair.file = file;
    g_net.alone_file = file == PairFile::Alone;
#ifndef DS2COOP_RELEASE
    if (file == PairFile::Alone) return Event("pair: coop.txt says alone: this PC plays alone and calls no other PC (the one-PC test: F5 adds a copy of my own Sam)"), OpenApart();
    if (file == PairFile::None) return Event("pair: no coop.txt in the mod's folder: this PC plays alone and calls no other PC (the one-PC test: F5 adds a copy of my own Sam)"), OpenApart();
#endif
    g_two_pcs = true, g_show.mode = kPartner;
    g_pair.wire.pair = pair;
    if (file == PairFile::Menu) return g_pair.why = PairFileText(file), Event("pair: no other PC until Host or Join is chosen in the title menu");
    if (file != PairFile::Good) g_pair.why = PairFileText(file), Event("pair: coop.txt: %s. No line to the other PC, and no other Sam.", g_pair.why);
    else OpenPair();
}
inline void LeaveMenuLine() {
    if (g_pair.open) PairLeaves(&g_pair.wire), ClosePairWire(&g_pair.wire);
    OnlineAnew();
    if (!g_two_pcs && g_apart) CloseWire(&g_net.wire);
    g_pair = PairGlue{};
    CloseFind(&g_lan.find);
    g_lan.made = g_lan.ours = g_lan.played = g_lan.asked = false, g_lan.again = 0;
    ChooseLine(PairFile::Menu, Pair{});
}
inline void MenuLine(bool world) {
    LanPick& p = g_lan;
    if (p.wants == PairRole::Alone) {
        if (p.find.s != INVALID_SOCKET) CloseFind(&p.find);
        if (!world || p.asked || p.nobody || p.online_world) return;
        p.asked = true, g_two_pcs = false, g_show.mode = p.mode, g_pair.why = nullptr;
#ifdef DS2COOP_RELEASE
        return ChooseLine(PairFile::Menu, Pair{});
#else
        Pair pair;
        const PairFile file = LoadPair(&pair);
        return ChooseLine(file, pair);
#endif
    }
    if (p.online) { if (!OnlineLine()) return; } else
    if (p.wants == PairRole::Host) HostLan();
    else if (p.picked) { if (!JoinLan(p.pick)) return; }
    else {
        const int64_t now = ToMicro(Now());
        if (p.find.s == INVALID_SOCKET) {
            if (now < p.again) return;
            p.again = now + 5 * kSecond;
            if (!OpenFind(&p.find, g_echo.size, kModBuild)) return Event("multiplayer: no search for games: %s. Tried again in 5 s", p.find.error ? p.find.error : "?");
            Event("multiplayer: looking for a game at home (%d network(s))", p.find.nets);
        }
        FindStep(&p.find, now);
        for (int i = 0; i < p.find.count && !p.made; ++i) JoinLan(p.find.games[i]);
        if (!p.made) SeesOtherVersions(g_versions, p.find, now);
        if (!p.made) return;
        CloseFind(&p.find);
        Event("multiplayer: a game was found");
    }
    p.ours = true, g_pair.why = nullptr;
    ChooseLine(PairFile::Good, p.pair);
}
inline bool LanChanged() {
    const LanPick& p = g_lan;
    return p.ours && (p.wants != p.pair.role || (p.wants == PairRole::Join && p.picked && (p.pair.partner != p.pick.address || p.pair.his_port != p.pick.port)));
}
inline void HostTriesAgain() {
    LanPick& p = g_lan;
    if (!p.ours || p.online || p.wants != PairRole::Host || g_pair.open || !g_pair.why || g_pair.file != PairFile::Good) return;
    const int64_t now = ToMicro(Now());
    if (!p.again) p.again = now + 5 * kSecond;
    if (now < p.again) return;
    p.again = now + 5 * kSecond, g_pair.why = nullptr;
    OpenPair();
    if (g_pair.open) p.again = 0;
}
inline void LineStep(bool world, BYTE* sam, bool title = false) {
    Apart& a = g_net;
    if (!a.started && g_lan.button) g_lan.mode = g_show.mode, ChooseLine(PairFile::Menu, Pair{});
    if (!a.started) {
#ifdef DS2COOP_RELEASE
        ChooseLine(PairFile::Menu, Pair{});
#else
        Pair pair;
        const PairFile file = LoadPair(&pair);
        ChooseLine(file, pair);
#endif
    }
    if (world) g_lan.played = true;
    if (g_lan.button && title && OnlineChanged()) LeaveMenuLine();
    if (g_lan.button && title && (g_lan.played || LanChanged())) {
        if (g_two_pcs && g_pair.open) Event("multiplayer: this PC leaves the game");
        if (g_lan.played && g_lan.wants != PairRole::Alone && !LanChanged() && !BrokenOnPurpose(kBreakDisconnect)) {
            LeavesChoice();
            g_lan.wants = PairRole::Alone, g_lan.picked = false, g_lan.nobody = true, InterlockedExchange(&g_lan.say, 1);
            Event("multiplayer: disconnected: nothing stays chosen");
        }
        LeaveMenuLine();
    }
    OnlineStep(world, title);
    if (g_lan.button && g_pair.file == PairFile::Menu) MenuLine(world);
    else if (g_pair.file == PairFile::Menu && g_lan.made) g_pair.why = nullptr, ChooseLine(PairFile::Good, g_lan.pair);
    HostTriesAgain();
    if (g_apart) TellFiled();
    if (g_two_pcs) PairStep(world, sam);
#ifndef DS2COOP_RELEASE
    else if (g_apart) NetStep(world, sam);
#endif
}
}
