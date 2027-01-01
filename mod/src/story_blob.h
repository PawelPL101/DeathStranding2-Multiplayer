// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed)
// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0.
#pragma once
#include "story_delta.h"

namespace ds2coop {

constexpr uint32_t kLoadAsk = 0x6BA6B0;
constexpr uint32_t kSaveSystemAt = 0x298, kSaveBufferAt = 0xD8, kSaveHead = 0x200, kSaveRoom = 16u << 20;
constexpr BYTE kCheckpointType = 8, kInMemory = 0xFE, kSaveFormat = 10;
constexpr int kVisitTable = 55, kVisitRows = 48, kVisitData = 480;
constexpr uint32_t kRowSays = 1, kRowPart = 2;

struct VisitRow {
    uint32_t state, kind, what, at, bytes;
    BYTE data[kVisitData];
};
static_assert(offsetof(VisitRow, data) + kVisitData - offsetof(VisitRow, kind) <= kEntryWords * 4);

struct Packing {
    BOOL(WINAPI* make)(DWORD, void*, void**) = nullptr;
    BOOL(WINAPI* run)(void*, const void*, SIZE_T, void*, SIZE_T, SIZE_T*) = nullptr;
    BOOL(WINAPI* close)(void*) = nullptr;
};
inline Packing PackingOf(bool packs) {
    Packing p;
    if (const HMODULE lib = LoadLibraryExW(L"cabinet.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
        p.make = reinterpret_cast<decltype(p.make)>(GetProcAddress(lib, packs ? "CreateCompressor" : "CreateDecompressor"));
        p.run = reinterpret_cast<decltype(p.run)>(GetProcAddress(lib, packs ? "Compress" : "Decompress"));
        p.close = reinterpret_cast<decltype(p.close)>(GetProcAddress(lib, packs ? "CloseCompressor" : "CloseDecompressor"));
    }
    return p;
}
inline size_t PackOrUnpack(bool packs, const BYTE* from, size_t bytes, BYTE* to, size_t room) {
    const Packing p = PackingOf(packs);
    void* with = nullptr;
    SIZE_T made = 0;
    if (!p.make || !p.run || !p.close || !p.make(5  , nullptr, &with)) return 0;
    const bool well = p.run(with, from, bytes, to, room, &made) != 0;
    p.close(with);
    return well ? made : 0;
}
inline uint64_t SumOf(const BYTE* p, size_t n) {
    uint64_t h = 0xCBF29CE484222325ull;
    for (; n >= 8; p += 8, n -= 8) h = (h ^ Rd<uint64_t>(p, 0)) * 0x100000001B3ull, h ^= h >> 29;
    for (; n; ++p, --n) h = (h ^ *p) * 0x100000001B3ull;
    return h;
}
struct PackedHead { uint32_t mark, raw; uint64_t sum, base; };
constexpr uint32_t kPackedMark = 0x32375356;

inline BYTE* SaveSystem() { BYTE* const h = Global(kSaveHolder); return h ? h + kSaveSystemAt : nullptr; }
inline BYTE* SaveBuffer() { BYTE* const s = SaveSystem(); return s ? Rd<BYTE*>(s, kSaveBufferAt) : nullptr; }
inline bool GoodBlock(const BYTE* b, uint32_t bytes) { return b && bytes > (1u << 20) && bytes <= kSaveRoom && b[0x24] == kSaveFormat && Rd<uint32_t>(b, 0x1FC) == bytes - kSaveHead; }

struct Block {
    BYTE* raw = nullptr;
    uint32_t bytes = 0;
    volatile LONG id = 0;
    uint64_t sum = 0;
};
inline bool RoomFor(Block* b) { return b->raw || (b->raw = static_cast<BYTE*>(VirtualAlloc(nullptr, kSaveRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))) != nullptr; }

enum class SnapPhase : LONG { Idle, Saves, Packs };
struct StorySnap {
    SnapPhase phase = SnapPhase::Idle;
    LONG64 since = 0;
    BYTE was[16] = {};
    Block* to = nullptr;
    bool pack = false;
    BYTE* packed = nullptr;
    volatile LONG worker = 0, dead = 0;
    int made = 0, refused = 0, lost = 0, differs = 0;
    double slowest = 0, packing = 0;
    uint32_t packed_bytes = 0;
};
inline StorySnap g_snap;
inline Block g_base_block;
inline Block g_mine_block, g_host_block;

inline BYTE* DeltaRoom(int which) {
    static BYTE* room[2] = {};
    if (!room[which]) room[which] = static_cast<BYTE*>(VirtualAlloc(nullptr, which ? 2 * static_cast<size_t>(kSaveRoom) : sizeof(uint32_t) << kDeltaBits, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    return room[which];
}
inline bool LaneBusy() {
    for (int i = 0; i < ds2more::kSeats; ++i)
        if (ds2more::g_pause_seat[i] && ds2more::g_story_busy[i]) return true;
    return false;
}
inline bool AllHave(LONG id) {
    bool any = false;
    for (int i = 0; i < ds2more::kSeats; ++i)
        if (ds2more::g_pause_seat[i]) { any = true; if (ds2more::g_story_has[i] != id) return false; }
    return any;
}
inline DWORD WINAPI PackThread(void*) {
    StorySnap& s = g_snap;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const LONG64 t0 = Now();
    Guarded(&s.dead, "packing the game for the others", [&] {
        ds2more::StoryOut& out = ds2more::g_story_out;
        const int next = out.id & 1;
        if (!out.data[next]) out.data[next] = static_cast<BYTE*>(VirtualAlloc(nullptr, kSaveRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!out.data[next] || !RoomFor(&g_base_block)) return;
        const BYTE* from = s.to->raw;
        size_t bytes = s.to->bytes;
        s.to->sum = SumOf(s.to->raw, s.to->bytes);
        PackedHead head = {kPackedMark, s.to->bytes, s.to->sum, 0};
        if (out.id && g_base_block.id == out.id && AllHave(out.id) && DeltaRoom(0) && DeltaRoom(1))
            if (const size_t d = DeltaMake(g_base_block.raw, g_base_block.bytes, from, s.to->bytes, reinterpret_cast<uint32_t*>(DeltaRoom(0)), DeltaRoom(1), 2 * static_cast<size_t>(kSaveRoom))) from = DeltaRoom(1), bytes = d, head.base = g_base_block.sum;
        memcpy(out.data[next], &head, sizeof(head));
        const size_t n = PackOrUnpack(true, from, bytes, out.data[next] + sizeof(head), kSaveRoom - sizeof(head));
        if (!n) return;
        s.packed_bytes = static_cast<uint32_t>(n + sizeof(head));
        out.bytes[next] = s.packed_bytes, out.base[next] = head.base ? out.id : 0;
        memcpy(g_base_block.raw, s.to->raw, s.to->bytes), g_base_block.bytes = s.to->bytes, g_base_block.sum = s.to->sum, InterlockedExchange(&g_base_block.id, out.id + 1);
        MemoryBarrier();
        InterlockedIncrement(&out.id);
        s.differs += head.base != 0;
    });
    s.packing = static_cast<double>(Now() - t0) / static_cast<double>(g_echo.freq);
    InterlockedExchange(&s.worker, 0);
    return 0;
}
inline bool SnapBegins(Block* to, bool pack) {
    StorySnap& s = g_snap;
    BYTE *const system = SaveSystem(), *const buffer = SaveBuffer();
    if (kSeat != 1 || s.dead || s.phase != SnapPhase::Idle || s.worker || !system || !buffer || SaveJobRuns() || SaveWaits() || !RoomFor(to)) return false;
    memcpy(s.was, buffer + 0x148, 16);
    void* words = g_echo.base + kNoText;
    alignas(16) uint64_t none[2] = {};
    ds2more::g_story_saves = 1;
    Call<uint64_t>(kSaveQueue, system, kCheckpointType, kInMemory, 1, static_cast<uint64_t>(0), &words, static_cast<uint64_t*>(none), static_cast<uint64_t>(0), static_cast<uint64_t>(3), static_cast<uint64_t>(0));
    ds2more::g_story_saves = 0;
    if (!SaveJobRuns()) return ++s.refused, false;
    s.to = to, s.pack = pack, s.since = Now(), s.phase = SnapPhase::Saves;
    return true;
}
inline void SnapStep() {
    StorySnap& s = g_snap;
    if (s.phase == SnapPhase::Saves) {
        const double took = static_cast<double>(Now() - s.since) / static_cast<double>(g_echo.freq);
        if (SaveJobRuns() && took < 10) return;
        const BYTE* const b = SaveBuffer();
        const uint32_t bytes = b ? Rd<uint32_t>(b, 0x1FC) + kSaveHead : 0;
        if (SaveJobRuns() || !GoodBlock(b, bytes) || !memcmp(s.was, b + 0x148, 16)) {
            ++s.lost, s.phase = SnapPhase::Idle;
            return Event("story: the game did not save into memory (after %.2f s, %u bytes)", took, bytes);
        }
        memcpy(s.to->raw, b, bytes), s.to->bytes = bytes, InterlockedIncrement(&s.to->id);
        ++s.made, s.slowest = took > s.slowest ? took : s.slowest, s.phase = SnapPhase::Idle;
        Event("story: %s is in memory: %.1f MB after %.2f s, copied in %.1f ms", s.to == &g_mine_block ? "my own game" : "this game, for the others", bytes / 1e6, took,
              (static_cast<double>(Now() - s.since) / static_cast<double>(g_echo.freq) - took) * 1000);
        if (!s.pack) return;
        s.worker = 1;
        if (const HANDLE t = CreateThread(nullptr, 0, &PackThread, nullptr, 0, nullptr)) CloseHandle(t);
        else s.worker = 0;
    }
}
inline bool BlockLoads(const Block& b) {
    BYTE *const system = SaveSystem(), *const buffer = SaveBuffer();
    if (!system || !buffer || SaveJobRuns() || SaveWaits() || !GoodBlock(b.raw, b.bytes)) return false;
    memcpy(buffer, b.raw, b.bytes), memset(buffer + b.bytes, 0, min(static_cast<uint32_t>(kSaveHead), kSaveRoom - b.bytes));
    Call<void>(kLoadAsk, system, 4u, kCheckpointType, kInMemory, static_cast<BYTE>(2), static_cast<BYTE>(0), static_cast<BYTE>(1), 0xFFFFFFFFu);
    return SaveJobRuns();
}

struct StoryLane {
    VisitRow mine[kVisitRows] = {}, his[kVisitRows] = {};
    LONG sends = 0;
    uint32_t at = 0;
    BYTE* in = nullptr;
    uint32_t in_what = 0, in_at = 0, in_bytes = 0;
    volatile LONG whole = 0;
    int meetings = 0, wrong = 0;
    LONG64 began = 0;
    double took = 0;
};
inline StoryLane g_lane;

inline void PartCame(StoryLane& l, const VisitRow& r) {
    if (!l.in && !(l.in = static_cast<BYTE*>(VirtualAlloc(nullptr, kSaveRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)))) return;
    if (r.at == 0) l.in_what = r.what, l.in_at = 0, l.in_bytes = Rd<uint32_t>(r.data, 0), l.began = Now();
    if (r.what != l.in_what || r.at != l.in_at || r.at + r.bytes > kSaveRoom) return void(++l.wrong);
    memcpy(l.in + r.at, r.data, r.bytes), l.in_at += r.bytes;
    if (l.in_at == l.in_bytes) l.took = static_cast<double>(Now() - l.began) / static_cast<double>(g_echo.freq), MemoryBarrier(), InterlockedExchange(&l.whole, static_cast<LONG>(l.in_what));
}
constexpr Field kVisitSent[] = {{offsetof(VisitRow, kind), sizeof(VisitRow) - offsetof(VisitRow, kind), false}};
inline void SetVisitTableAt(Tables* all, VisitRow* rows, StoryLane* with) {
    if (!rows || all->tables <= kVisitTable) return;
    Table& t = all->table[kVisitTable];
    t.first = reinterpret_cast<BYTE*>(rows), t.stride = sizeof(VisitRow), t.slots = kVisitRows, t.field = kVisitSent, t.fields = ARRAYSIZE(kVisitSent), t.with = with;
    t.live = [](const Table&, const BYTE* e, int, uint64_t* key) {
        const VisitRow& r = As<VisitRow>(e);
        return *key = r.kind == kRowPart ? static_cast<uint64_t>(r.what) << 32 | r.at | 1ull << 31 : 1, r.state == 2;
    };
    t.begin = [](const Table&, BYTE* e) { As<VisitRow>(e).state = 1; };
    t.good = [](const Table&, const BYTE* e) { const VisitRow& r = As<VisitRow>(e); return (r.kind == kRowSays || r.kind == kRowPart) && r.bytes <= kVisitData; };
    t.ready = [](const Table& tb, BYTE* e, uint64_t) {
        VisitRow& r = As<VisitRow>(e);
        r.state = 2;
        if (r.kind == kRowPart && tb.with) PartCame(*static_cast<StoryLane*>(tb.with), r);
    };
    t.end = [](const Table&, BYTE* e) { As<VisitRow>(e).state = 0; };
}
inline void SetVisitTable(Tables* all, const TableSet& in) {
    SetVisitTableAt(all, in.shells == g_shots.his ? g_lane.his : g_net.mine.shells && in.shells == g_net.mine.shells ? g_lane.mine : nullptr, &g_lane);
}
inline void LaneSends(StoryLane& l, const Tables& told, int most) {
    const ds2more::StoryOut& out = ds2more::g_story_out;
    const LONG id = out.id;
    if (!id || (l.sends != id && out.base[(id - 1) & 1] && ds2more::g_story_has[kSeat - 1] != out.base[(id - 1) & 1])) return;
    if (l.sends != id && (!l.sends || l.at >= out.bytes[(l.sends - 1) & 1] + 4)) l.sends = id, l.at = 0;
    const int which = (l.sends - 1) & 1;
    const uint32_t bytes = out.bytes[which] + 4;
    ds2more::g_story_busy[kSeat - 1] = l.at < bytes;
    for (int i = 1; i < kVisitRows && most > 0 && l.at < bytes; ++i) {
        VisitRow& r = l.mine[i];
        const Told& was = told.told[kVisitTable][i];
        if (r.state == 2 && (!was.on || was.word[1] != r.what || was.word[2] != r.at)) continue;
        r.kind = kRowPart, r.what = static_cast<uint32_t>(l.sends), r.at = l.at, r.bytes = min(static_cast<uint32_t>(kVisitData), bytes - l.at);
        for (uint32_t k = 0; k < r.bytes; ++k) r.data[k] = l.at + k < 4 ? reinterpret_cast<const BYTE*>(&bytes)[l.at + k] : out.data[which][l.at + k - 4];
        l.at += r.bytes, r.state = 2, --most;
    }
}
inline void LaneForgets(StoryLane& l) {
    memset(static_cast<void*>(l.mine), 0, sizeof(l.mine)), l.sends = 0, l.at = 0, l.in_what = l.in_at = l.in_bytes = 0, InterlockedExchange(&l.whole, 0), ds2more::g_story_busy[kSeat - 1] = 0;
}

struct Unpacking {
    volatile LONG worker = 0, dead = 0, tried = 0;
    BYTE *spare = nullptr, *packed = nullptr;
    uint32_t bytes = 0;
    int whole = 0, differs = 0, damaged = 0;
};
inline Unpacking g_unpacking;
inline DWORD WINAPI UnpackThread(void*) {
    Unpacking& u = g_unpacking;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    Guarded(&u.dead, "unpacking the host's game", [&] {
        const LONG id = u.tried;
        const PackedHead head = As<PackedHead>(u.packed + 4);
        Block& b = g_host_block;
        if (!u.spare) u.spare = static_cast<BYTE*>(VirtualAlloc(nullptr, kSaveRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!u.spare || head.mark != kPackedMark || head.raw > kSaveRoom || u.bytes <= 4 + sizeof(head) || (head.base && (!b.raw || b.sum != head.base || !DeltaRoom(1)))) return void(++u.damaged);
        const BYTE* const packed = u.packed + 4 + sizeof(head);
        const size_t bytes = u.bytes - 4 - sizeof(head);
        size_t n = PackOrUnpack(false, packed, bytes, head.base ? DeltaRoom(1) : u.spare, head.base ? 2 * static_cast<size_t>(kSaveRoom) : kSaveRoom);
        if (head.base) n = n ? DeltaTake(b.raw, b.bytes, DeltaRoom(1), n, u.spare, kSaveRoom) : 0;
        if (n != head.raw || SumOf(u.spare, n) != head.sum || !GoodBlock(u.spare, head.raw)) return void(++u.damaged);
        BYTE* const was = b.raw;
        b.raw = u.spare, u.spare = was, b.bytes = head.raw, b.sum = head.sum, ++(head.base ? u.differs : u.whole);
        MemoryBarrier();
        InterlockedExchange(&b.id, id);
    });
    InterlockedExchange(&u.worker, 0);
    return 0;
}
inline void UnpackStep() {
    Unpacking& u = g_unpacking;
    if (kSeat != 1 || u.dead || u.worker || !g_lane.whole || g_lane.whole == u.tried || SaveJobRuns()) return;
    const StoryLane& l = g_lane;
    if (l.in_what != static_cast<uint32_t>(l.whole) || l.in_at != l.in_bytes || l.in_bytes > kSaveRoom) return;
    if (!u.packed && !(u.packed = static_cast<BYTE*>(VirtualAlloc(nullptr, kSaveRoom, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)))) return;
    memcpy(u.packed, l.in, l.in_bytes), u.bytes = l.in_bytes, u.tried = l.whole, u.worker = 1;
    if (const HANDLE t = CreateThread(nullptr, 0, &UnpackThread, nullptr, 0, nullptr)) CloseHandle(t);
    else u.worker = 0;
}

}
