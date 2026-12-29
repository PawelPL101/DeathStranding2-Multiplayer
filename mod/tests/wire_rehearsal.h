#pragma once

struct WrKept { void* at; BYTE* copy; size_t n; };
static WrKept g_wr_kept[48];
static int g_wr_keeps = 0;
template <class T> static void WrKeep(T& x) {
    WrKept& k = g_wr_kept[g_wr_keeps++];
    k = {const_cast<void*>(static_cast<const volatile void*>(&x)), static_cast<BYTE*>(VirtualAlloc(nullptr, sizeof(T), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)), sizeof(T)};
    memcpy(k.copy, k.at, k.n);
}
template <class... T> static void WrKeepAll(T&... x) { (WrKeep(x), ...); }

constexpr int kWrRoom = kPacketMost - kHeader, kWrAWave = 7, kWrWaves = 32;
struct WrPacket { int bytes; BYTE data[kWrRoom]; };
struct WrLine {
    Tables mine, his;
    Courier out, back;
    WrPacket way[kWrWaves][kWrAWave], answer[kWrWaves];
    int step, late;
    int missed[2];
    bool loses, sound, stands;
    LONG64 now;
    int packets, answers, lost, biggest, most_waiting;
    LONG64 bytes;
};
static WrLine g_wr;
static bool WrLost(int i) {
    if (!g_wr.loses || g_wr.missed[i] >= 2 || PkAny() % 4) return g_wr.missed[i] = 0, false;
    return ++g_wr.missed[i], ++g_wr.lost, true;
}
static void WrCount() { g_wr.packets = g_wr.answers = g_wr.lost = g_wr.biggest = g_wr.most_waiting = 0, g_wr.bytes = 0; }
static void WrMeet(bool loses) {
    WrLine& w = g_wr;
    ForgetTables(&w.mine, false), ForgetTables(&w.his, true), ForgetCourier(&w.out), ForgetCourier(&w.back);
    memset(w.way, 0, sizeof(w.way)), memset(w.answer, 0, sizeof(w.answer));
    w.missed[0] = w.missed[1] = 0, w.loses = loses, w.sound = true, w.stands = false, w.late = 3;
    WrCount();
}
static void WrStep() {
    WrLine& w = g_wr;
    w.now += g_echo.freq / 600000 * 10000, ++w.step;
    const LONG64 again = g_echo.freq * (w.late * 2) / 60 * 5 / 4 + g_echo.freq / 25;
    WrPacket* const goes = w.way[(w.step + w.late) % kWrWaves];
    SendTables(&w.mine, &w.out);
    if (const int waiting = static_cast<int>(w.out.next - w.out.oldest); waiting > w.most_waiting) w.most_waiting = waiting;
    for (int k = 0; k < 6; ++k) {
        const int n = PutParcels(&w.out, w.now, again, goes[k].data, kWrRoom);
        goes[k].bytes = 0;
        if (n <= 14 && k) break;
        ++w.packets, w.bytes += n - 14, w.biggest = n > w.biggest ? n : w.biggest;
        if (!WrLost(0)) goes[k].bytes = n;
    }
    for (WrPacket& p : w.way[w.step % kWrWaves]) {
        if (p.bytes) w.sound = GetParcels(&w.back, p.data, p.bytes, false, true) == p.bytes && w.sound;
        p.bytes = 0;
    }
    for (int i = 0; !w.stands && i < kParcelsAStep; ++i) {
        const Parcel* const p = NextParcel(&w.back);
        if (!p) break;
        w.sound = TakeParcel(&w.his, p->data, p->bytes, 0) && w.sound, Opened(&w.back);
    }
    WrPacket &a = w.answer[(w.step + w.late) % kWrWaves], &b = w.answer[w.step % kWrWaves];
    a.bytes = PutParcels(&w.back, w.now, again, a.data, kWrRoom);
    ++w.answers;
    if (WrLost(1)) a.bytes = 0;
    if (b.bytes) w.sound = GetParcels(&w.out, b.data, b.bytes, true, false) == b.bytes && w.sound;
    b.bytes = 0;
}
template <class F> static int WrUntil(F&& same, int most = 60 * 20) {
    for (int i = 1; i <= most; ++i)
        if (WrStep(), same()) return i;
    return -1;
}

static void WrSpot(double* place, float* turn, int i) {
    const float a = static_cast<float>(i) * 0.37f;
    place[0] = -812.25 + i * 1.7, place[1] = 1207.5 - i * 0.9, place[2] = 143.125 + i * 0.01;
    const float t[9] = {cosf(a), sinf(a), 0, -sinf(a), cosf(a), 0, 0, 0, 1};
    memcpy(turn, t, 36);
}
static uint32_t WrU32() { return PkAny() << 16 ^ PkAny(); }
static void WrDrop(int i) {
    Drop& d = g_ground.mine[i];
    d = {}, WrSpot(d.place, d.turn, i);
    d.number = 0x500u + i, d.born = d.change = 900u + i * 3, d.moves = 1u + i, d.no = i % 3, d.hash = 0x10000001u + i * 77, d.variation = i % 4, d.wear[0] = 300.5f + i, d.wear[1] = 90.25f + i, d.amount = i % 2 ? 40.0f : 0;
    d.area = static_cast<uint16_t>(i % 2 ? 120 : 121), d.owner = static_cast<BYTE>(i % 3), d.held = i % 5 == 0 ? 2 : 0, d.order = i % 7 == 0, d.uid = i % 4 ? 0 : 0xABC00u + i;
    d.steps = 7, d.id = 0, d.state = 2;
}
static void WrHand(int i) {
    Hand& h = g_ground.hand[i];
    h = {}, WrSpot(h.place, h.turn, i + 100);
    h.number = 0x900u + i, h.change = 70u + i, h.wear[0] = 12.5f + i, h.wear[1] = 3, h.amount = i * 0.5f, h.area = 120, h.what = static_cast<BYTE>(1 + i % 4), h.state = 2;
}
static void WrFind(uint32_t i) {
    const BYTE whats[4] = {kFoundTaken, kFoundLost, kFoundWon, kFoundPiece};
    const BYTE what = whats[i % 4];
    TellFound(g_finds, 0x40000000u + i * 13, static_cast<BYTE>(what == kFoundTaken ? 0x19 + i % 8 : what == kFoundPiece ? 0 : i % 3), what);
}
static void WrRide(int i) {
    RideRow& r = g_my_rides.ride[i].row;
    r = {}, r.number = 1 + i, r.serial = 3 + i, r.how = kRideParked, r.piece = 4000 + i, r.type = 1 + i % 2, r.parts = i, r.colour = 0x1200u + i, r.colour2 = 7u + i, r.look = 2, r.area = 120;
    r.size[0] = -1.2f, r.size[1] = -2.5f, r.size[2] = 1.2f, r.size[3] = 2.75f, r.life = 900.5f + i, r.whole = 0.75f, r.battery = 55.5f;
    for (int k = 0; k < 5; ++k) r.wear[k] = 0.1f * static_cast<float>(k);
    WrSpot(r.place, r.turn, i * 9);
}
static void WrBlow(int i) { g_my_blows.row[i] = {1 + i, 5000 + i, 12.0625f * static_cast<float>(i + 1), 0}; }
static void WrSeat() { g_seats.mine = {}, g_seats.mine.live = 1, g_seats.mine.along = 3, g_seats.mine.leads = 17, g_seats.mine.drives = 2, g_seats.mine.says.throttle = 0.5f, g_seats.mine.at[1] = 1.5f, g_seats.mine.turn[0] = g_seats.mine.turn[4] = g_seats.mine.turn[8] = 1; }

static bool WrDrops() {
    for (int i = 0; i < kDrops; ++i) {
        const Drop &a = g_ground.mine[i], &b = g_ground.his.row[i];
        if ((a.state == 2) != (b.state == 2) || (a.state == 2 && memcmp(&a.place, &b.place, 112)) || (a.state != 2 && (b.number || b.state))) return false;
    }
    return true;
}
static bool WrHands() {
    for (int i = 0; i < kDrops; ++i) {
        const Hand &a = g_ground.hand[i], &b = g_ground.his.hand[i];
        if ((a.state == 2) != (b.state == 2) || (a.state == 2 && memcmp(&a.place, &b.place, 84)) || (a.state != 2 && (b.number || b.state))) return false;
    }
    return true;
}
static LONG g_wr_finds_from = 0;
static bool WrFinds() {
    const LONG n = g_finds.count - g_wr_finds_from;
    if (g_finds.written != n) return false;
    for (LONG i = n > kFoundSlots ? n - kFoundSlots : 0; i < n; ++i) {
        const Found &a = g_finds.mine[(g_wr_finds_from + i) % kFoundSlots], &b = g_finds.his[i % kFoundSlots];
        if (b.state != 2 || memcmp(&a.id, &b.id, 8)) return false;
    }
    return true;
}
static bool WrRides() {
    for (int i = 0; i < kRideRows; ++i)
        if (memcmp(&g_my_rides.ride[i].row, &g_his_rides.row[i], sizeof(RideRow)) && (g_my_rides.ride[i].row.number || g_his_rides.row[i].number)) return false;
    return true;
}
static bool WrBlows() { return !memcmp(g_my_blows.row, g_his_blows.row, sizeof(g_my_blows.row)); }
static bool WrSeats() { return !memcmp(&g_seats.mine, &g_his_seat.row, sizeof(SeatRow)); }
static bool WrKicks() { return (g_kicks.mine[0].state == 2) == (g_kicks.his[0].state == 2) && g_kicks.mine[0].say == g_kicks.his[0].say; }
struct WrPart { int list; const char* what; bool (*same)(); };
static constexpr WrPart kWrParts[] = {{kGroundTable, "cargo", WrDrops}, {kHandTable, "cargo in hands", WrHands}, {kFoundTable, "things found", WrFinds}, {kRideTable, "vehicles", WrRides},
                                      {kBlowTable, "hits on vehicles", WrBlows}, {kSeatTable, "the second seat", WrSeats}, {43, "Kick", WrKicks}};
static bool WrNew() {
    for (const WrPart& p : kWrParts)
        if (!p.same()) return false;
    return true;
}
static bool WrRowsSame(int list) {
    static uint32_t x[kEntryWords], y[kEntryWords];
    const Table &a = g_wr.mine.table[list], &b = g_wr.his.table[list];
    if (!a.fields || !b.fields) return false;
    if (list == kHurtTable) {
        bool all = g_hurt.waiting == kHurts;
        for (int i = 0; all && i < kHurts; ++i) Gather(a, reinterpret_cast<const BYTE*>(&g_hurt.mine[i]), x), Gather(a, reinterpret_cast<const BYTE*>(&g_hurt.inbox[i]), y), all = !memcmp(x, y, static_cast<size_t>(WordsOf(a)) * 4);
        return all;
    }
    for (int i = 0; i < a.slots; ++i) {
        const BYTE *p = a.first + static_cast<size_t>(i) * a.stride, *q = b.first + static_cast<size_t>(i) * b.stride;
        uint64_t k = 0, l = 0;
        if (!a.log) {
            const bool on = a.live(a, p, i, &k);
            if (on != b.live(b, q, i, &l)) return false;
            if (!on) continue;
        }
        Gather(a, p, x), Gather(b, q, y);
        if (memcmp(x, y, static_cast<size_t>(WordsOf(a)) * 4)) return false;
    }
    return true;
}
static bool WrOld() {
    for (int i = 15; i < kGroundTable; ++i)
        if (!WrRowsSame(i)) return false;
    return WrRowsSame(kGradeTable) && g_grades.his[0].state == 2;
}
static void WrEmpty() {
    for (const Tables* t : {&g_wr.mine, &g_wr.his})
        for (int i = 0; i < t->tables; ++i)
            if (t->table[i].fields) memset(t->table[i].first, 0, static_cast<size_t>(t->table[i].stride) * t->table[i].slots);
    Steps& s = *g_net.mine.steps;
    s.names = g_steps.names = 0, s.written = g_steps.written = 0, s.from = g_steps.from = 0;
    memset(static_cast<void*>(g_net.mine.lamps), 0, sizeof(Lights)), memset(static_cast<void*>(&g_lights), 0, sizeof(Lights));
    memset(static_cast<void*>(g_net.mine.filed), 0, sizeof(Filings)), memset(static_cast<void*>(&g_his_filed), 0, sizeof(Filings));
    g_harm.count = g_harm.written = g_harm.taken = 0, g_hurt.waiting = 0;
    g_finds.count = g_finds.written = g_finds.taken = 0, g_wr_finds_from = 0;
}
static void WrFillOld(LONG64 now) {
    for (int i = 0; i < kSkyCells; ++i) {
        SkyRow& r = g_sky.mine.cell[i];
        r = {}, r.at = now, r.what = 1, r.kind = static_cast<BYTE>(i % 14), r.dry = i & 1, r.set = 1, r.pass = 1200, r.start = 600.0f + static_cast<float>(i % 60), r.until = 1300.0f + static_cast<float>(i), r.chance = 0.5f, r.used = true;
        for (BYTE& p : r.piece) p = static_cast<BYTE>(PkAny() & 3);
    }
    SkyNow& n = g_sky.mine.now;
    n = {}, n.at = now, n.what = 2, n.runs = 1, n.hour = 13.5f, n.speed = 30, n.day = 12, n.used = true;
    BYTE kind = 0;
    while (!BuildKind(kind) || KindMore(kind)) ++kind;
    for (int i = 0; i < kBuilds; ++i) {
        Build& b = g_builds.mine[i];
        b = {}, b.number = kFirstNumber + 1 + static_cast<uint32_t>(i);
        for (BYTE& x : b.record) x = static_cast<BYTE>(PkAny());
        const uint16_t area = 120;
        double at[3];
        float turn[9];
        const float life = 500.0f + static_cast<float>(i);
        WrSpot(at, turn, i), b.record[0] = kind, b.record[1] = 2, b.record[2] = 1;
        memcpy(b.record + 6, &area, 2), memcpy(b.record + 0xC, &b.number, 4), memcpy(b.record + 0x10, at, 24), memcpy(b.record + 0x28, turn, 36), memcpy(b.record + 0x68, &life, 4);
        b.state = 2;
    }
    for (int i = 0; i < kPeople; ++i) {
        const uint32_t name = 0x7000u + i;
        Person& p = g_people.mine[i];
        p = {}, p.id = 1u + i, p.spot = LsId(), p.name = name, p.kind = 5, p.area = 120, p.at[0] = 10.5f + static_cast<float>(i), p.at[1] = -3, p.state = 2;
        Puppet& u = g_puppets.mine[i];
        u = {}, u.id = 1u + i, u.name = name, u.at[0] = 11.25f + static_cast<float>(i), u.life = 1, u.state = 2;
        LeadPose& l = g_lead.mine[i];
        l = {}, l.id = 1u + i, l.name = name, l.what = 1 | kLeadJoints << 8, l.time = now, l.at[0] = i * 1000, l.turn = WrU32();
        LeadBones& b = g_lead.my_bones[i];
        b = {}, b.id = 1u + i, b.name = name;
        for (int k = 0; k < kLeadJoints; ++k) l.joint[k] = WrU32(), b.at[k] = WrU32();
        l.state = 2, b.state = 2;
    }
    strcpy_s(g_names.mine[0].text, "Sam"), g_names.mine[0].state = 2;
    for (int i = 0; i < 50; ++i) {
        Harm& h = g_harm.mine[i];
        h.spot = LsId(), h.name = 0x7000u + i, h.kind = 5, h.attack = 9, h.hits = 1, h.life = 20, h.part = -1, h.state = 2, ++g_harm.count;
    }
    NoticedSent& s = g_noticed.mine;
    s = {}, s.seen = 1, s.focus = 2, s.size = 3, s.loud = 4, s.tells = 1, s.heard[0].count = 6, s.heard[0].type = 3, s.heard[0].loud = 2, s.known = 2;
    ShipOne& o = g_ship_one.mine[0];
    o = {}, memset(o.point, 0x5A, 16), o.region = 120, o.aboard = 1, o.state = 2;
    for (int i = 0; i < kBuilds * 2; ++i) {
        const bool copy = i >= kBuilds;
        BuildWear& w = g_wears.mine[i];
        w = {}, w.number = kFirstNumber + 1 + static_cast<uint32_t>(i), w.run = 3, w.life = 100.25f + static_cast<float>(i), w.done = 4, w.level = i % 4;
        for (int k = 0; k < 6; ++k) w.given[k] = i * k, w.taken[k] = i + k;
        w.state = 2;
        BuildOwner& e = g_owners.mine[i];
        e = {}, e.number = w.number, e.run = 4, e.whose = copy ? 0 : 2, e.hand = i, e.use = i * 2, e.likes = i * 9;
        if (!copy) sprintf_s(e.name, "Porter %d", i);
        e.state = 2;
    }
    for (int i = 0; i < kHappens; ++i) {
        Happening& h = g_happens.mine[i];
        h = {}, h.at = now, h.id = LsId(), h.middle[0] = i * 3.5, h.radius = 100, h.value = 7, h.area = 120, h.kind = kHappensStorm, h.on = 1, h.state = 2;
    }
    for (int i = 0; i < kRoads; ++i) {
        Road& r = g_roads.mine[i];
        r = {}, r.number = static_cast<uint32_t>(i), r.run = 8, r.to = 9, r.level = i % 3;
        for (int k = 0; i && k < 6; ++k) r.given[k] = i * 10 + k;
        r.state = 2;
    }
    g_ship.mine[0] = {2, {4, 5, 6}, 0};
    g_grades.mine[0] = {2, 0, {1, 20, 300, 4000, 50000, 600000, 7000000000}, {4, 30, 200, 1000000}};
    for (int i = 0; i < kHurts; ++i) {
        Hurt& h = g_hurt.mine[i];
        h = {}, h.when = now, h.number = 1u + i, h.attack = 12, h.area = 120, h.kind = kEnemyKind, h.way = 1, h.amount = 10, h.push[0] = 3, h.at[0] = 5, h.spot = LsId(), h.name = 0x7000u + i, h.key = 1u + i;
    }
    RopeHeld& r = g_rope.mine[0];
    r = {}, r.joint[0] = 3, r.joint[1] = 4, r.number = 77, r.bends = kRopeBends, r.since = r.bent = now, r.place[0] = 5;
    for (int i = 0; i < kRopeBends; ++i) r.bend[i][0] = 5.5f + static_cast<float>(i), r.bend[i][2] = 1;
    r.flip[0] = {now, 0, 0}, r.flips = 1, r.state = 2;
}
static void WrFillNew() {
    for (int i = 0; i < kDrops; ++i) WrDrop(i), WrHand(i);
    for (uint32_t i = 0; i < kFoundSlots - 8; ++i) WrFind(i);
    for (int i = 0; i < kRideRows; ++i) WrRide(i), WrBlow(i);
    WrSeat(), g_kicks.mine[0] = {2, 1};
}
static double WrSeconds(int steps) { return steps < 0 ? -1 : steps / 60.0; }
static double WrRate(int steps) { return static_cast<double>(g_wr.bytes) * 60 / steps; }

static void WrEach() {
    WrLine& w = g_wr;
    char what[200];
    for (const WrPart& p : kWrParts) {
        WrEmpty(), WrMeet(true);
        const LONG64 refused = w.his.refused;
        for (int i = 0; i < 20; ++i) WrStep();
        const bool nothing = p.same();
        int first = -1, second = -1, third = -1;
        bool kept = true;
        const auto run = [&] { return WrUntil(p.same); };
        switch (p.list) {
            case kGroundTable:
                for (int i = 0; i < 5; ++i) WrDrop(i * 13);
                kept = !p.same(), first = run();
                g_ground.his.row[13].stage = kLies, g_ground.his.row[13].steps = 44;
                WrSpot(g_ground.mine[13].place, g_ground.mine[13].turn, 400), ++g_ground.mine[13].moves, ++g_ground.mine[13].change, g_ground.mine[13].held = 2;
                kept = kept && !p.same(), second = run(), kept = kept && g_ground.his.row[13].stage == kLies && g_ground.his.row[13].steps == 44;
                g_ground.mine[26].state = 0, kept = kept && !p.same(), third = run();
                WrDrop(13), g_ground.mine[13].born += 1000, kept = kept && run() > 0 && g_ground.his.row[13].stage == kNotMade;
                break;
            case kHandTable:
                for (int i = 0; i < 5; ++i) WrHand(i * 13);
                kept = !p.same(), first = run();
                g_ground.hand[13].what = 2, WrSpot(g_ground.hand[13].place, g_ground.hand[13].turn, 300), g_ground.hand[13].wear[0] = 1;
                kept = kept && !p.same(), second = run();
                g_ground.hand[26] = {}, kept = kept && !p.same(), third = run();
                break;
            case kFoundTable:
                for (uint32_t i = 0; i < 9; ++i) WrFind(i);
                kept = !p.same(), first = run();
                WrFind(9), kept = kept && !p.same(), second = run();
                for (uint32_t i = 10; i < 10 + kFoundSlots * 2; ++i) {
                    WrFind(i);
                    if (i % 16 == 0) WrStep();
                }
                kept = kept && !p.same(), third = run();
                break;
            case kRideTable:
                for (int i = 0; i < 4; ++i) WrRide(i * 2);
                kept = !p.same(), first = run();
                WrSpot(g_my_rides.ride[2].row.place, g_my_rides.ride[2].row.turn, 77), ++g_my_rides.ride[2].row.serial, g_my_rides.ride[2].row.life = 11;
                kept = kept && !p.same(), second = run();
                g_my_rides.ride[4].row = {}, kept = kept && !p.same(), third = run();
                break;
            case kBlowTable:
                for (int i = 0; i < 4; ++i) WrBlow(i * 2);
                kept = !p.same(), first = run();
                g_my_blows.row[2].total += 40.5f, kept = kept && !p.same(), second = run();
                g_my_blows.row[4] = {}, kept = kept && !p.same(), third = run();
                break;
            case kSeatTable:
                WrSeat(), kept = !p.same(), first = run();
                g_seats.mine.along = 0, g_seats.mine.at[1] = 0, kept = kept && !p.same(), second = run();
                g_seats.mine = {}, kept = kept && !p.same(), third = run();
                break;
            default:
                g_kicks.mine[0] = {2, 1}, kept = !p.same(), first = run();
                g_kicks.mine[0] = {}, kept = kept && !p.same(), second = run();
                g_kicks.mine[0] = {2, 1}, kept = kept && !p.same(), third = run();
        }
        const bool plain = w.sound && w.his.refused == refused && !w.out.bad && !w.back.bad && w.lost;
        printf("  wire: %s (list %d): there after %.2f s, a change after %.2f s, the last after %.2f s; %d of %d packets lost, both ways\n", p.what, p.list, WrSeconds(first), WrSeconds(second), WrSeconds(third), w.lost, w.packets + w.answers);
        _snprintf_s(what, _TRUNCATE, "wire: %s: list %d as SetTables builds it crosses a bad line, with every value, a change and one that goes", p.what, p.list);
        Check(nothing && first > 0 && second > 0 && third > 0 && kept && plain, what);
    }
}

static void WrAll(bool loses) {
    WrLine& w = g_wr;
    WrEmpty(), WrMeet(loses);
    const LONG64 refused = w.his.refused, too_big = w.mine.refused, skipped = w.mine.skipped;
    int id = 0, step = 0, there = 0, all = 0, each[ARRAYSIZE(kWrParts)] = {};
    for (; step < 120; ++step) LsLive(g_net.mine, w.now, step, &id), WrStep();
    WrCount(), WrFillOld(w.now), WrFillNew();
    LONG64 bytes = 0;
    int packets = 0;
    for (int i = 1; i <= 60 * 60 && !(there && all); ++i) {
        LsLive(g_net.mine, w.now, ++step, &id), WrStep();
        for (size_t k = 0; k < ARRAYSIZE(kWrParts); ++k)
            if (!each[k] && kWrParts[k].same()) each[k] = i;
        if (!there && WrNew()) there = i;
        if (!all && there && WrOld()) all = i, bytes = w.bytes, packets = w.packets;
    }
    const int waiting = w.most_waiting, biggest = w.biggest + kHeader;
    for (int i = 0; i < 300; ++i) WrStep();
    const bool quiet = w.out.oldest == w.out.next;
    const char* const differs = LsDiffer(g_net.mine, Played(), 0);
    for (int i = 15; i < kListsBuilt; ++i)
        if (!NobodysList(i) && !WrRowsSame(i) && i != kFoundTable) printf("  wire: list %d is not the same (refused there: %d)\n", i, w.his.odd_in[i]);
    printf("  wire: all lists full at once, %s: cargo %.2f s, hands %.2f, found %.2f, vehicles %.2f, hits %.2f, seat %.2f, Kick %.2f; the last row of all after %.2f s, %lld KB in %d packets\n", loses ? "one packet in four lost" : "nothing lost",
           WrSeconds(each[0]), WrSeconds(each[1]), WrSeconds(each[2]), WrSeconds(each[3]), WrSeconds(each[4]), WrSeconds(each[5]), WrSeconds(each[6]), WrSeconds(all), bytes / 1024, packets);
    printf("  wire: the biggest packet %d of %d bytes, the most parcels on their way %d of %d; %s\n", biggest, kPacketMost, waiting, kParcels, differs ? differs : "0 to 14 the same too");
    char what[200];
    _snprintf_s(what, _TRUNCATE, "wire: every list full at once, %s: every row of all 40 lists is there, nothing is refused, nothing stops, no packet is too big", loses ? "one packet in four lost" : "nothing lost");
    Check(there && all && quiet && !differs && w.sound && w.his.refused == refused && w.mine.refused == too_big && w.mine.skipped == skipped && biggest <= kPacketMost, what);

    WrCount();
    for (int i = 0; i < 600; ++i) WrStep();
    printf("  wire: at rest %.0f bytes a second (and the 14 bytes that every packet has)\n", WrRate(600));
    Check(!w.bytes, "wire: as long as nothing changes the lists cost nothing");
}
static void WrMotion() {
    WrLine& w = g_wr;
    WrEmpty(), WrMeet(false), WrFillNew();
    WrUntil(WrNew);
    for (int i = 0; i < 120; ++i) WrStep();
    WrCount();
    RideRow& r = g_my_rides.ride[0].row;
    Drop& d = g_ground.mine[1];
    Hand& h = g_ground.hand[2];
    int driven = 0;
    LONG64 drives = 0;
    for (int i = 0; i < 1200; ++i) {
        if (i == 0) r.how = kRideDriven, d.held = 2, ++d.change, h.what = 1;
        if (i == 60) driven = static_cast<int>(w.bytes);
        if (i == 900) drives = w.bytes - driven, WrSpot(r.place, r.turn, 500), ++r.serial, r.how = kRideParked, WrSpot(d.place, d.turn, 501), ++d.moves, ++d.change, d.held = 0, WrSpot(h.place, h.turn, 502), h.what = 2;
        WrStep();
    }
    printf("  wire: he drives off, takes a case, and 15 s later parks and puts it down: %d bytes at the start, %lld on the way, %lld in all\n", driven, drives, w.bytes);
    const bool cheap = !drives && w.bytes < 1500 && WrNew();
    double rate[3] = {}, shut = 0;
    for (int k = 0; k < 3; ++k) {
        WrCount();
        for (int i = 0; i < 600; ++i) {
            if (k != 1) WrSpot(r.place, r.turn, 1000 + i);
            if (k != 0) WrSpot(h.place, h.turn, 1000 + i), WrSpot(d.place, d.turn, 3000 + i), ++d.moves;
            WrStep();
        }
        rate[k] = WrRate(600), shut = shut > rate[k] ? shut : rate[k];
        for (int i = 0; i < 60; ++i) WrStep();
    }
    printf("  wire: if a place were new in every step: one vehicle %.1f KB/s, a case on both lists %.1f KB/s, both %.1f KB/s\n", rate[0] / 1024, rate[1] / 1024, rate[2] / 1024);
    Check(cheap && shut < 30 * 1024 && WrNew(), "wire: driving and carrying cost the lists a few hundred bytes at each end and nothing on the way");
}

static void WrStands(int steps, int many, bool full) {
    WrLine& w = g_wr;
    WrEmpty(), WrMeet(true);
    if (full) WrFillOld(w.now);
    memset(static_cast<void*>(g_finds.keep), 0, sizeof(g_finds.keep)), g_finds.keeps = g_finds.waits = 0, g_finds.late = g_finds.taken_there = g_finds.told = 0, g_finds.was_on = false;
    for (int i = 0; i < many; ++i) Keep(g_finds, 0x40000000u + static_cast<uint32_t>(i), 0x19, kFoundTaken, true, w.now);
    FoundIn in = {};
    in.on = in.line = true;
    for (int i = 0; i < steps + 1800; ++i) {
        w.stands = i < steps, in.now = w.now, in.waits = FoundWaits(g_finds, w.mine);
        FoundStep(g_finds, g_ground.lost, in), WrStep();
    }
    const LONG told = g_finds.told, there = g_finds.taken_there, late = g_finds.late, skipped = w.mine.skipped;
    printf("  wire: his game stands for %.1f s%s, %d finds are told: %ld known there, %ld too late for its ring, %ld never sent\n", steps / 60.0, full ? " with everything else full" : "", many, there, late, skipped);
    char what[200];
    _snprintf_s(what, _TRUNCATE, "wire: things found: %d are told while the other game stands still for %.1f s%s, and all of them are known there", many, steps / 60.0, full ? " and the line is full" : "");
    Check(told == many && there == many && !late && !skipped, what);
    w.mine.skipped = 0;
}

static void WrAgain() {
    WrLine& w = g_wr;
    WrEmpty(), WrMeet(false);
    memset(static_cast<void*>(g_finds.keep), 0, sizeof(g_finds.keep)), g_finds.keeps = g_finds.waits = 0, g_finds.was_on = false;
    memset(static_cast<void*>(&g_ground.lost), 0, sizeof(g_ground.lost));
    LONG known = 0;
    for (int i = 0; i < 100; ++i) Keep(g_finds, 0x40000000u + static_cast<uint32_t>(i), 0x19, kFoundTaken, true, w.now);
    for (uint32_t i = 0; i < 20; ++i) LostIsTaken(g_ground.lost, 0x700u + i, true);
    BYTE heard[120] = {};
    FoundIn in = {};
    in.on = in.line = true, in.round = 1;
    for (int i = 0; i < 300; ++i) {
        in.now = w.now, in.waits = FoundWaits(g_finds, w.mine), FoundStep(g_finds, g_ground.lost, in), WrStep();
        for (LONG k = g_finds.taken; k < g_finds.written; ++k) {
            const uint32_t id = g_finds.his[k % kFoundSlots].id;
            heard[id < 0x40000000u ? 100 + id - 0x700u : id - 0x40000000u] = 1;
        }
        if (i != 5) continue;
        ForgetTables(&w.his, true), ForgetTaken(&w.back), ForgetTables(&w.mine, false), ForgetSent(&w.out), ++in.round;
        memset(w.way, 0, sizeof(w.way)), memset(w.answer, 0, sizeof(w.answer));
    }
    for (BYTE h : heard) known += h;
    printf("  wire: he asks to hear everything again while 120 finds are told: %ld known there\n", known);
    Check(known == 120, "wire: things found: what was on its way when he had to begin again is told once more");
}

static void WrWhole(const LnNet& net, uint64_t seed) {
    static LnPc a, b;
    if (!a.line) LnMeet(&a, &b, &net, seed), a.mine = g_net.mine, b.his = Played();
    WrEmpty();
    g_ln_now = 1000000;
    LnMeet(&a, &b, &net, seed);
    LnRun(&a, &b, 3000);
    const bool open = a.line->state == LineState::Open && b.line->state == LineState::Open && b.line->ready;
    LONG64 out = a.line->bytes_out;
    LnRun(&a, &b, 3000);
    const double before = static_cast<double>(a.line->bytes_out - out) / 3 / 1024;
    g_wr_finds_from = g_finds.count;
    WrFillOld(LnClock(a, g_ln_now) * 10), WrFillNew();
    out = a.line->bytes_out;
    int there = 0, all = 0;
    for (int i = 1; i <= 600 && !all; ++i) {
        LnRun(&a, &b, 100);
        if (!there && WrNew()) there = i;
        if (there && a.line->courier.next - a.line->courier.oldest < 20 && WrRowsSame(16) && WrRowsSame(23) && WrRowsSame(25) && WrRowsSame(27) && WrRowsSame(28)) all = i;
    }
    const double while_full = all ? static_cast<double>(a.line->bytes_out - out) / all * 10 / 1024 : 0;
    out = a.line->bytes_out;
    LnRun(&a, &b, 3000);
    const double after = static_cast<double>(a.line->bytes_out - out) / 3 / 1024;
    printf("  wire: the whole line, %s: the seven lists after %.1f s, the rest after %.1f s; %.0f KB/s before, %.0f KB/s meanwhile, %.0f KB/s after; refused there %d, begun again %d, loss seen %d%%\n", net.name, there / 10.0, all / 10.0, before, while_full, after,
           b.line->his.refused, b.line->started_over, b.line->loss);
    char what[200];
    _snprintf_s(what, _TRUNCATE, "wire: the whole line, %s: with every list full both stay together, all seven lists are there, and nothing had to begin again", net.name);
    Check(open && there && all && WrNew() && a.line->state == LineState::Open && b.line->state == LineState::Open && !a.line->started_over && !b.line->started_over && !b.line->his.refused, what);
}

static void WireRehearsal() {
    const LONG64 freq = g_echo.freq;
    const LONG events = g_events_written;
    const int64_t ln_now = g_ln_now;
    g_echo.freq = 10000000, g_wr_keeps = 0;
    WrKeepAll(g_net.mine, g_steps, g_voices, g_effects, g_fx, g_items, g_lights, g_looks, g_shots, g_his_filed, g_streams, g_sky, g_builds, g_people, g_names, g_harm, g_noticed, g_puppets, g_ship_one, g_wears, g_happens, g_roads, g_lead, g_owners, g_grades, g_ship,
              g_hurt, g_rope, g_ground, g_finds, g_my_rides, g_his_rides, g_my_blows, g_his_blows, g_seats, g_his_seat, g_kicks, g_load.refused);
    static TableSet room;
    if (!room.shells && !RoomForAll(&room)) return Check(false, "wire: room for the lists");
    g_net.mine = room;
    WrLine& w = g_wr;
    w.now = 50 * g_echo.freq;
    SetTables(&w.mine, g_net.mine), SetTables(&w.his, Played());
    Check(OpenTables(&w.mine) && OpenTables(&w.his) && ListsAreReal(g_net.mine) && ListsAreReal(Played()), "wire: the lists of both sides, as SetTables builds them, open");
    WrEach();
    WrAll(false), WrAll(true);
    WrMotion();
    WrStands(30, 400, false), WrStands(120, 1500, false), WrStands(900, 3000, true);
    WrAgain();
    WrWhole({"good internet", 20, 8, 1, 0, 0, 0, 100}, 501);
    WrWhole({"one packet in four lost", 40, 10, 25, 0, 0, 0, 180}, 502);
    bool same = true;
    for (int i = 0; i < g_wr_keeps; ++i) memcpy(g_wr_kept[i].at, g_wr_kept[i].copy, g_wr_kept[i].n), same = same && !memcmp(g_wr_kept[i].at, g_wr_kept[i].copy, g_wr_kept[i].n), VirtualFree(g_wr_kept[i].copy, 0, MEM_RELEASE);
    g_echo.freq = freq, g_ln_now = ln_now;
    Check(same && g_events_written == events, "wire: everything is as it was before, and the log heard of nothing");
}
