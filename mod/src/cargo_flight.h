#pragma once

constexpr int kFlights = 32;
constexpr double kFlightFar = 400;
struct Flight {
    BYTE* body;
    const BYTE* piece;
    uint64_t id;
    LONG64 loose, settled;
    double at[3];
    bool moves;
};
struct CargoFlight {
    Flight flight[kFlights] = {};
    CargoNote was[kCargoNoted] = {};
    int wases = 0;
    LONG off = 0, by_list = 0, by_hand = 0, by_time = 0, gone = 0, full = 0, unseen = 0, most = 0;
    LONG64 longest = 0;
    double fastest = 0, farthest = 0;
    volatile LONG dead = 0;
};
inline CargoFlight g_flight;

inline double Far2(const double* a, const double* b);

inline bool CargoSettled(uint64_t id);

inline bool SamePiece(const BYTE* piece, uint64_t id, const BYTE* body) { return Rd<uint64_t>(piece, 0x18) == id && Rd<const BYTE*>(piece, 0xF8) == body + 0x20; }
inline void FlightsBegin(CargoFlight& s, LONG64 now) {
    for (int i = 0; i < s.wases; ++i) {
        const CargoNote& n = s.was[i];
        if (!SamePiece(n.piece, n.id, n.body) || Rd<void*>(n.piece, 0x98) || Rd<void*>(n.body, 0x80)) continue;
        Flight* open = nullptr;
        bool known = false;
        for (Flight& x : s.flight) {
            if (x.body && x.id == n.id) known = true;
            else if (!x.body && !open) open = &x;
        }
        if (known) continue;
        if (!open) { ++s.full; continue; }
        *open = {n.body, n.piece, n.id, now, 0, {}, true};
        memcpy(open->at, n.body + 0xE8, 24), ++s.off;
    }
}
inline void RecordFlights(Frame* f, BYTE* sam) {
    CargoFlight& s = g_flight;
    CargoLook& look = g_cargo_look;
    Guarded(&s.dead, "cargo in flight", [&] {
        const LONG64 now = f->qpc;
        FlightsBegin(s, now);
        int count = 0;
        for (Flight& x : s.flight) {
            if (!x.body) continue;
            const auto ends = [&](LONG& why) { ++why, s.longest = now - x.loose > s.longest ? now - x.loose : s.longest, x = {}; };
            if (!SamePiece(x.piece, x.id, x.body)) { ends(s.gone); continue; }
            if (Rd<void*>(x.piece, 0x98) || Rd<void*>(x.body, 0x80)) { ends(s.by_hand); continue; }
            double at[3];
            memcpy(at, x.body + 0xE8, 24);
            const double step = Far2(at, x.at), far2 = Far2(at, reinterpret_cast<const double*>(sam + 0xE8));
            if (!InWorld(x.body) || !(far2 < kFlightFar * kFlightFar) || now - x.loose > kLainSeconds * g_echo.freq) { ends(s.by_time); continue; }
            if (!CargoSettled(x.id)) x.settled = 0;
            else if (!x.settled) x.settled = now;
            else if (now - x.settled > g_echo.freq) { ends(s.by_list); continue; }
            x.moves = step > 0.005 * 0.005 || now - x.loose < g_echo.freq / 2, memcpy(x.at, at, 24);
            s.fastest = step > s.fastest ? step : s.fastest, s.farthest = far2 > s.farthest ? far2 : s.farthest;
            if (x.moves) Fly(x.body, now);
            look.now = x.body;
            const int own = RecordItem(f, sam, x.body, nullptr, x.loose);
            look.now = nullptr;
            if (own == kNobody) { ++s.unseen; continue; }
            ++count;
            int left = 16;
            for (BYTE* c = Rd<BYTE*>(x.body, 0x88); c && left-- > 0; c = Rd<BYTE*>(c, 0x90))
                if (Rd<BYTE*>(c, 0) == g_echo.base + kCoverVtable) RecordLayer(f, c, own);
        }
        s.most = count > s.most ? count : s.most;
        s.wases = look.notes, memcpy(static_cast<void*>(s.was), look.note, sizeof(CargoNote) * static_cast<size_t>(look.notes));
    });
    look.now = nullptr;
}
inline void ForgetFlights() {
    for (Flight& x : g_flight.flight) x = {};
    g_flight.wases = 0;
}
inline void LogFlights() {
    const CargoFlight& s = g_flight;
    int now = 0;
    for (const Flight& x : s.flight) now += x.body != nullptr;
    g_log_now("cargo in flight%s: came off me %ld, now %d (most at once %ld, no room %ld, not to be seen %ld), farthest %.0f m, longest step %.2f m, longest shown %.1f s | ended: lies there for both %ld, taken again %ld, too long or too far %ld, gone %ld",
              s.dead ? " (OFF AFTER A FAULT)" : "", s.off, now, s.most, s.full, s.unseen, sqrt(s.farthest), sqrt(s.fastest), static_cast<double>(s.longest) / static_cast<double>(g_echo.freq), s.by_list, s.by_hand, s.by_time, s.gone);
}
