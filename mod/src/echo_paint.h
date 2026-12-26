#pragma once

namespace ds2coop {

constexpr uint32_t kTypePaint = 0x41C4E40;
constexpr uint32_t kPaintReady = 0x123C40;
constexpr uint32_t kCopyPaint = 0x122C10;
constexpr double kPaintBody = 60, kPaintGear = 30;
constexpr int kOddPictures = 16;

struct Paint {
    int next[2] = {}, copies = 0, waiting = 0, added = 0, odd = 0, layers = 0, lone = 0;
    LONG64 last[2] = {};
    const void* told_odd[kOddPictures] = {};
    bool on = true, told = false;
    volatile LONG dead = 0;
};
inline Paint g_paint;

inline BYTE* PaintOf(BYTE* e) { return static_cast<BYTE*>(FindComponent(e, kTypePaint)); }
inline bool PaintReady(BYTE* c) { return c && c[0x50] && Rd<void*>(c, 0x40) && Call<bool>(kPaintReady, c); }

inline void PaintPair(BYTE* from, BYTE* to) {
    Paint& p = g_paint;
    BYTE *mine = PaintOf(from), *his = PaintOf(to);
    if (!mine || !Rd<BYTE*>(mine, 0x30)) return;
    if (!his) {
        if (p.added < 3) Event("paint: adding the dirt part");
        Call<void>(kAddPart, to, Rd<BYTE*>(mine, 0x30));
        ++p.added;
        return;
    }
    if (!PaintReady(mine) || !PaintReady(his)) return void(++p.waiting);
    const BYTE *a = Rd<const BYTE*>(mine, 0x40), *b = Rd<const BYTE*>(his, 0x40);
    if (memcmp(a + 0x98, b + 0x98, 8)) {
        const void* kind = Rd<const void*>(mine, 0x30);
        ++p.odd;
        for (const void*& t : p.told_odd) {
            if (t == kind) break;
            if (t) continue;
            t = kind, Event("paint: my picture is %u x %u, his %u x %u, this one stays clean", Rd<uint32_t>(a, 0x98), Rd<uint32_t>(a, 0x9C), Rd<uint32_t>(b, 0x98), Rd<uint32_t>(b, 0x9C));
            break;
        }
        return;
    }
    if (!p.told) Event("paint: first copy");
    Call<void>(kCopyPaint, mine, to);
    if (!p.told) p.told = true, Event("paint: first copy done");
    ++p.copies;
}
struct PaintList {
    BYTE *from[2 + kLayers * 2 + kPieces], *to[2 + kLayers * 2 + kPieces];
    int n = 0;
    void Add(BYTE* a, BYTE* b) {
        if (n < static_cast<int>(sizeof(from) / sizeof(*from))) from[n] = a, to[n++] = b;
    }
};
inline void AddLayers(PaintList* list, BYTE* mine, BYTE* his, bool gear) {
    auto next_layer = [](BYTE* c) {
        for (int left = 80; c && left > 0 && Rd<BYTE*>(c, 0) != g_echo.base + kCoverVtable; --left) c = Rd<BYTE*>(c, 0x90);
        return c && Rd<BYTE*>(c, 0) == g_echo.base + kCoverVtable ? c : nullptr;
    };
    BYTE* other[kLayers];
    int n = 0;
    for (BYTE* b = next_layer(Rd<BYTE*>(his, 0x88)); b && n < kLayers; b = next_layer(Rd<BYTE*>(b, 0x90))) other[n++] = b;
    int left = kLayers;
    for (BYTE* a = next_layer(Rd<BYTE*>(mine, 0x88)); a && left > 0; a = next_layer(Rd<BYTE*>(a, 0x90)), --left) {
        BYTE *ma = ModelOf(a), *b = nullptr;
        for (int i = 0; ma && i < n && !b; ++i) {
            BYTE* mb = other[i] ? ModelOf(other[i]) : nullptr;
            if (mb && Rd<BYTE*>(ma, 0x30) == Rd<BYTE*>(mb, 0x30)) b = other[i], other[i] = nullptr;
        }
        if (!b) {
            g_paint.lone += ma != nullptr;
            continue;
        }
        list->Add(a, b), ++g_paint.layers;
        BYTE* fade = gear ? static_cast<BYTE*>(FindComponent(a, kTypeFade)) : nullptr;
        if (fade && Rd<BYTE*>(fade, 0x30) && !FindComponent(b, kTypeFade)) Call<void>(kAddPart, b, Rd<BYTE*>(fade, 0x30)), ++g_items.fades;
    }
}
inline bool PaintDue(int which, double per_second) {
    const LONG64 now = Clock();
    if (static_cast<double>(now - g_paint.last[which]) * per_second < static_cast<double>(g_echo.freq)) return false;
    g_paint.last[which] = now;
    return true;
}
inline void PlayPaint(BYTE* sam, LONG64 newest) {
    Paint& p = g_paint;
    const bool body = p.on && PaintDue(0, kPaintBody), gear = p.on && PaintDue(1, kPaintGear);
    if (!body && !gear) return;
    p.layers = p.lone = 0;
    auto one = [&](int which, const PaintList& list) {
        if (p.next[which] >= list.n) p.next[which] = 0;
        if (!list.n) return;
        const int at = p.next[which]++;
        PaintPair(list.from[at], list.to[at]);
    };
    PaintList own, carried;
    own.Add(sam, g_body.entity);
    BYTE *equip = static_cast<BYTE*>(FindComponent(sam, kTypeEquipment)), *worn = equip ? Rd<BYTE*>(equip, 0xF8) : nullptr;
    if (worn && GearAlive(g_body.boots)) own.Add(worn - 0x20, g_body.boots.entity);
    AddLayers(&own, sam, g_body.entity, false);
    if (body) one(0, own);
    if (!gear) return;
    for (int i = 0; i < kPieces; ++i) {
        const Piece &q = g_items.piece[i], &mine = g_my_piece[i];
        if (q.used && mine.used && mine.id == q.id && mine.seen == newest && q.shown && PieceAlive(q)) carried.Add(mine.source, q.entity), AddLayers(&carried, mine.source, q.entity, true);
    }
    one(1, carried);
}

}
