#pragma once

namespace ds2coop {

constexpr bool kRegionPictures = true;

constexpr uint32_t kMscSetPicture = 0x1489CD0;
constexpr uint32_t kCopyRef = 0x26E4F50;
constexpr uint32_t kUITexture = 0x34567B0;
constexpr uint32_t kPanelPicture = 0x012C8795, kPanelFrame = 0x1C2B591C, kPanelShows = 0x1546236F;
constexpr double kPictureWait = 15;

struct RegionPicture {
    uint16_t region;
    Id id;
};
constexpr RegionPicture kPictureOf[] = {{kMexico, {0x59435F4DF70171A2ull, 0x3BDE7991AF612DACull}},
                                        {kAustralia, {0x254B72B207673F66ull, 0xE0636450D0441280ull}}};
constexpr int kPictures = static_cast<int>(ARRAYSIZE(kPictureOf));

struct PanelRef {
    void* ref;
    LONG64 asked;
    bool there, none;
};
struct PanelPictures {
    bool on = kRegionPictures, ready = false;
    volatile LONG dead = 0, back_dead = 0, out_dead = 0;
    volatile LONG need = 0;
    SRWLOCK lock = SRWLOCK_INIT;
    PanelRef of[kPictures] = {};
    int in = -1;
    BYTE* data = nullptr;
    int asks = 0, came = 0, gave_up = 0, let_go = 0, puts = 0, outs = 0;
    double slowest = 0;
};
inline PanelPictures g_pictures;

inline int PictureFor(int region) {
    for (int i = 0; i < kPictures; ++i)
        if (kPictureOf[i].region == region) return i;
    return -1;
}

inline bool PictureIn(PanelPictures& p, BYTE* data, BYTE* tree, BYTE* detail, int region) {
    const int i = PictureFor(region);
    if (i < 0) return false;
    if (!(p.need & (1 << i))) InterlockedOr(&p.need, 1 << i);
    if (!TryAcquireSRWLockShared(&p.lock)) return p.in == i;
    __try {
        if (!p.of[i].there) return false;
        if (p.in != i || p.data != data) p.in = i, p.data = data, ++p.puts;
        uint32_t number = kPanelPicture;
        Call<BYTE>(kMscSetPicture, tree, detail, &number, &p.of[i].ref);
        return true;
    } __finally {
        ReleaseSRWLockShared(&p.lock);
    }
}
inline void MscPicture(BYTE* data, BYTE* tree, BYTE* detail, int region) {
    PanelPictures& p = g_pictures;
    bool shows = false;
    if (p.on && p.ready && !p.dead) Guarded(&p.dead, "the pictures of the regions", [&] { shows = PictureIn(p, data, tree, detail, region); });
    MscYes(tree, detail, kPanelFrame, shows), MscYes(tree, detail, kPanelShows, shows);
}
inline void MscPictureOut(BYTE* data) {
    PanelPictures& p = g_pictures;
    if (p.in < 0 || p.data != data || (g_msc.page && g_msc.ours)) return;
    const Id mine = kPictureOf[p.in].id;
    p.in = -1;
    Guarded(&p.out_dead, "taking a region's picture out", [&] {
        BYTE *const config = Rd<BYTE*>(data, 0xF0), *const detail = MscThere(config, 0x02A2749E), *const node = MscThere(detail, kPanelPicture);
        BYTE* const holder = node && Rd<int>(node, 0x30) == 6 ? Rd<BYTE*>(node, 0x20) : nullptr;
        const BYTE* const link = holder ? Rd<const BYTE*>(holder, 0) : nullptr;
        if (!link || !(IdOf(link) == mine)) return;
        void* none = nullptr;
        uint32_t number = kPanelPicture;
        Call<BYTE>(kMscSetPicture, data + 0x20, detail, &number, &none), ++p.outs;
    });
}

inline void PictureGoes(PanelPictures& p, PanelRef& r) {
    r.asked = 0, r.there = false, ++p.let_go;
    if (r.ref) reinterpret_cast<void (*)(void**)>(g_echo.base + kResetRef)(&r.ref);
}
inline void PictureAsk(PanelPictures& p, int i, LONG64 now) {
    PanelRef& r = p.of[i];
    BYTE* const manager = LoadManager();
    if (!manager) return;
    const Id& id = kPictureOf[i].id;
    if (!CanAsk(manager, id)) return r.none = true, Event("pictures: the game's files do not name the one of %s", RegionName(kPictureOf[i].region));
    const GamePath path = {reinterpret_cast<const char*>(g_echo.base + kEmptyString), 0xFFFFFFFFu, 0};
    r.asked = now, ++p.asks;
    reinterpret_cast<void (*)(BYTE*, void**, const GamePath*, const Id*)>(g_echo.base + kRegisterRef)(manager, &r.ref, &path, &id);
    reinterpret_cast<void (*)(BYTE*, void**, uint8_t)>(g_echo.base + kWantRef)(manager, &r.ref, 1);
}
inline void PictureLook(PanelPictures& p, int i, LONG64 now) {
    PanelRef& r = p.of[i];
    const BYTE* const link = r.ref ? Rd<const BYTE*>(r.ref, 0) : nullptr;
    const BYTE* const thing = link ? Rd<const BYTE*>(link, 0x20) : nullptr;
    const double ms = static_cast<double>(now - r.asked) * 1000 / static_cast<double>(g_echo.freq);
    const char* const name = RegionName(kPictureOf[i].region);
    if (!thing) {
        if (ms > kPictureWait * 1000) PictureGoes(p, r), r.none = true, ++p.gave_up, Event("pictures: the one of %s DID NOT COME in %.0f s", name, kPictureWait);
    } else if (IdOf(thing) == kPictureOf[i].id && TypeOf(thing) == kUITexture) {
        r.there = true, ++p.came, p.slowest = ms > p.slowest ? ms : p.slowest;
        Event("pictures: the one of %s is there after %.0f ms", name, ms);
    } else {
        Event("pictures: what came for %s is NO PICTURE (table %X)", name, static_cast<uint32_t>(TypeOf(thing)));
        PictureGoes(p, r), r.none = true;
    }
}
inline void PictureStep() {
    PanelPictures& p = g_pictures;
    if (!p.on || !p.ready) return;
    const bool page = g_msc.page && g_msc.ours && !g_msc.dead, keeps = page && !p.dead;
    bool busy = false;
    for (int i = 0; i < kPictures; ++i) {
        const PanelRef& r = p.of[i];
        busy = busy || (keeps ? (p.need & (1 << i)) && !r.there && !r.none : r.asked || (!page && r.none));
    }
    if (!page && p.need) InterlockedExchange(&p.need, 0);
    if (!busy || !TryAcquireSRWLockExclusive(&p.lock)) return;
    __try {
        Guarded(p.dead ? &p.back_dead : &p.dead, "the pictures of the regions", [&] {
            const LONG64 now = Now();
            for (int i = 0; i < kPictures; ++i) {
                PanelRef& r = p.of[i];
                if (!keeps) {
                    if (r.asked) PictureGoes(p, r);
                    if (!page) r.none = false;
                } else if ((p.need & (1 << i)) && !r.none && !r.there) {
                    r.asked ? PictureLook(p, i, now) : PictureAsk(p, i, now);
                }
            }
        });
    } __finally {
        ReleaseSRWLockExclusive(&p.lock);
    }
}
inline void PreparePictures() {
    PanelPictures& p = g_pictures;
    p.ready = false;
    if (!p.on) return;
    const struct { uint32_t at; BYTE n, bytes[16]; } known[] = {
        {kMscSetPicture, 16, {0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x40}},
        {kCopyRef, 16, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x30}},
        {0x1489CF6, 4, {0x83, 0x78, 0x30, 0x06}},
        {0x160C99E, 7, {0xC7, 0x45, 0xB7, 0x1C, 0x59, 0x2B, 0x1C}}, {0x160C9FD, 7, {0xC7, 0x45, 0xB7, 0x95, 0x87, 0x2C, 0x01}},
        {0x160CC92, 7, {0xC7, 0x45, 0xB7, 0x6F, 0x23, 0x46, 0x15}}};
    for (const auto& k : known)
        if (memcmp(g_echo.base + k.at, k.bytes, k.n)) return Event("pictures: the game's code differs at %X: the panel stays without them", k.at);
    if (!LoaderKnown()) return Event("pictures: the game's loader differs: the panel stays without them");
    p.ready = true;
}
inline void LogPictures() {
    const PanelPictures& p = g_pictures;
    if (g_log_now && p.on)
        g_log_now("multiplayer pictures: %s | asked for %d, came %d (slowest %.0f ms), given up %d, let go %d | put into the page %d times, taken out %d", !p.ready ? "OFF (BYTES DIFFER)" : p.dead ? "OFF AFTER A FAULT" : "on", p.asks, p.came, p.slowest,
                  p.gave_up, p.let_go, p.puts, p.outs);
}

inline GameAbout GameNow(const SkyIn& line, bool host, bool there) {
    if (!host && !there) return {};
    const uint32_t word = host ? line.mine : line.micro - line.his_at <= kWordFor ? line.his : 0;
    return {RegionOf(word), static_cast<BYTE>(there ? 2 : 1), kPlayersMost};
}

}
