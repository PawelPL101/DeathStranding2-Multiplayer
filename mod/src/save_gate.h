#pragma once

namespace ds2coop {

inline bool g_saves_alone = kSavesAlone, g_saves_together = kSavesTogether;
inline volatile LONG g_save_hold = 0;

constexpr uint32_t kTypePlaceKept = 0x429DB70;
constexpr uint32_t kCargo = 0x623EA48;
constexpr uint32_t kSaveVehicles = 0x623FA20;
constexpr int kJoinCalm = 15, kLookEvery = 2;
constexpr int kLateMost = 3;

enum class SaveWay { Shut, Alone, Together };
struct SaveGate {
    bool shared = false;
    bool met = false;
    bool copied = false;
    LONG64 opened = 0;
    bool kept = false;
    bool stopped = false;
    volatile LONG dead = 0;
    LONG64 looked = 0;
    bool stands = false;
    int shelf = 0, sort = -1;
    int rides = 0, lies = 0;
    int coming = 0;
    SaveWay runs = SaveWay::Shut;
    bool saw = false;
    bool spoiled = false;
    int late = 0;
    LONG64 again = 0;
    bool said = false;
    int type = 0, kind = 0, top = 0;
    LONG64 since = 0;
    LONG calls = 0;
    volatile LONG alone = 0, together = 0, not_asked = 0;
    int written = 0, failed = 0, thrown = 0;
};
inline SaveGate g_gate;

inline bool SaveSession() { return g_lan.wants != PairRole::Alone || g_lan.made || g_lan.ours || g_pair.open || g_pair.file == PairFile::Good; }
inline bool SomethingOfHis() {
    return g_body.entity || g_body.leaving || g_guard.numbers || g_guard.no_room || g_rope.phase || g_rope.again || g_lead.many || SeatHolds() || RidesStandStill() || CargoStandIns() || g_cargo_gate.parks;
}
inline const char* WhyNotAlone() {
    if (ds2more::g_story_visits) return "I am in the host's story";
    if (SaveSession()) return "Host or Join was chosen";
    if (g_gate.shared) return "something of another player has been in this world";
    if (SomethingOfHis() || ds2more::OthersHold(kSeat)) return "something of another player is in this world";
    if (g_gate.kept) return "the game keeps a place of the other Sam";
    if (g_left_behind) return "something of another Sam was left behind in the game";
    return nullptr;
}
inline bool WorldPartsBroke() {
    return g_builds.dead || g_standing_dead || g_wears.dead || g_wears.hook_dead || g_roads.dead || g_same.dead || g_same.late_dead || g_old.dead || g_happens.dead || g_harm.dead || g_puppets.dead || g_lead.dead || g_rope.dead || g_lift_dead;
}
inline const char* WhatHolds() {
    const SaveGate& s = g_gate;
    return s.shelf ? "a building of his carries cargo of mine" : s.stands ? "my Sam stands on a building of his" : s.rides ? "a vehicle of mine stands on a building of his" : s.lies ? "cargo of mine lies on a building of his" : nullptr;
}
inline const char* WhyNotTogether() {
    const SaveGate& s = g_gate;
    if (g_echo.off || s.dead) return "the mod has switched itself off";
    if (ds2more::g_story_visits) return "I am in the host's story";
    if (kSeat == 1 && !SaveSession()) return "nobody was chosen to play with";
    if (kSeat == 1 && !s.met) return "the other PC has not been there yet";
    if (s.stopped) return "an earlier save had something of his in it";
    if (s.kept) return "the game keeps a place of the other Sam";
    if (!GuardReady() || g_guard.no_room || g_guard.still_marked) return "his buildings could not be kept out of it";
    if (!MaterialsReady()) return "the raw materials of his buildings could not be kept out of it";
    if (!g_owners.on || g_owners.dead || g_owners.hook_dead) return "his name could not be kept out of it";
    if (WorldPartsBroke()) return "a part that changes the world has broken";
    if (kSeat == 1 && !s.copied) return "the saves have not been copied yet";
    if (g_save_hold) return "a part of the mod asks to wait";
    if (g_leave.phase != LeavePhase::Idle) return "Disconnect is saving";
    if (g_pair.seen == LineState::Open && Clock() - s.opened < g_echo.freq * kJoinCalm) return "the line has just opened";
    if (g_lift_on && (g_lift.phase == LiftPhase::Asked || g_lift.phase == LiftPhase::Travels)) return "the guest is arriving";
    if (g_rope.phase || g_rope.again) return "he hangs on a rope";
    if (SeatHolds()) return "my Sam sits in his truck";
    if (RidesStandStill() && !RidesKeptOut()) return "his vehicles could not be kept out of it";
    if ((CargoStandIns() || g_cargo_gate.parks) && !CargoGateReady()) return "cargo of his could not be kept out of it";
    if (s.again && Now() < s.again) return "something of his was in the last one: tried again in a minute";
    if (!s.looked) return "not looked yet";
    if (s.coming) return "a building of his is still on its way";
    if (const char* const what = WhatHolds()) return what;
    return kSeat == 1 ? ds2more::OthersHold(kSeat) : nullptr;
}
inline bool TypeTogether(int type) { return type == 4 || type == 8 || type == 0x10; }
inline SaveWay WayOf(int type) {
    if (g_saves_alone && !WhyNotAlone()) return SaveWay::Alone;
    if (g_saves_together && (type < 0 || TypeTogether(type)) && !WhyNotTogether()) return SaveWay::Together;
    return SaveWay::Shut;
}
inline int SaveWaiting(const BYTE* m) { return m && m[0x130] != 0xFF ? m[0x130] : -1; }

inline bool SaveAskOpen(const void* options) {
    const BYTE* const m = Global(kSaveManager);
    return WayOf(m && options == m + 0x108 ? SaveWaiting(m) : -1) != SaveWay::Shut;
}
inline void DrawbridgeSaves();
inline bool SavePasses(uint8_t type) {
    SaveGate& s = g_gate;
    const SaveWay way = WayOf(type);
    if (way == SaveWay::Shut) return false;
    const BYTE* const m = Global(kSaveManager);
    if (way == SaveWay::Together && SaveWaiting(m) != type) return InterlockedIncrement(&s.not_asked), false;
    if (way == SaveWay::Together && (!CargoMayBeSaved() || !ds2more::OthersSaving(kSeat))) return InterlockedIncrement(&s.not_asked), false;
    if (way == SaveWay::Together) ShipSaveBegins();
    g_saves_with_him = way == SaveWay::Together;
    DrawbridgeSaves();
    InterlockedIncrement(way == SaveWay::Alone ? &s.alone : &s.together);
    s.runs = way, s.saw = s.spoiled = false, g_materials.leaks = 0, s.top = 0, s.type = type, s.kind = SaveWaiting(m) == type ? m[0x100] : -1, s.since = Now(), s.calls = g_guard.calls;
    return true;
}
inline const char* SavingRule() {
    return g_saves_alone && g_saves_together ? "The game saves by itself, alone and together." : g_saves_alone ? "Alone the game saves as it always does; with Host or Join ALL SAVING IS BLOCKED but for Disconnect."
         : g_saves_together ? "Together the game's autosaves pass; alone ALL SAVING IS BLOCKED." : "ALL SAVING IS BLOCKED while this build is installed.";
}

struct HisPlace { StandingSpot spot; double reach; const BYTE* carries[2]; };
inline HisPlace g_his_places[kGuardRoom];
inline int HisPlaces(const BYTE* m) {
    int n = 0;
    for (int i = 0; i < g_guard.numbers; ++i) {
        const BYTE* const o = Call<BYTE*>(kBuildFind, m, g_guard.number[i].number);
        if (!o || o[0x30] != 2 || o[0x3CC]) continue;
        HisPlace& h = g_his_places[n++];
        h.spot = StandingSpotOf(StandingSettings(m, o[0x28], o[0x29]), StandingPlace(m, o));
        double most = 0;
        for (int k = 0; k < 3; ++k) {
            const double low = fabs(static_cast<double>(h.spot.low[k])), high = fabs(static_cast<double>(h.spot.high[k])), far1 = low > high ? low : high;
            most += far1 * far1;
        }
        h.reach = sqrt(most) + 3;
        h.carries[0] = Rd<BYTE*>(o, 0x258), h.carries[1] = Rd<BYTE*>(o, 0x260);
    }
    return n;
}
inline bool OnHisBuilding(int places, const BYTE* place) {
    double at[3];
    memcpy(at, place, 24);
    for (int i = 0; i < places; ++i) {
        const HisPlace& h = g_his_places[i];
        if (fabs(at[0] - h.spot.at[0]) < h.reach && fabs(at[1] - h.spot.at[1]) < h.reach && SpotHolds(h.spot, at)) return true;
    }
    return false;
}
inline void LookAtCargo(SaveGate& s, int places) {
    const BYTE* const c = Global(kCargo);
    const BYTE* const all = c ? Rd<const BYTE*>(c, 0x38) : nullptr;
    for (int i = 0; all && i < Rd<int>(c, 0x30); ++i) {
        const BYTE* const piece = all + static_cast<size_t>(i) * 0x160;
        const BYTE* const held = Rd<const BYTE*>(piece, 0x98);
        if (!held) {
            if (piece[0x83] && piece[0x83] != 3) s.lies += OnHisBuilding(places, piece + 0x40);
            continue;
        }
        const BYTE* const by = Rd<const BYTE*>(held, 8);
        for (int k = 0; by && k < places; ++k)
            if (by == g_his_places[k].carries[0] || by == g_his_places[k].carries[1]) { ++s.shelf, s.sort = by[0x10]; break; }
    }
}
inline void LookAtVehicles(SaveGate& s, int places) {
    const BYTE* const v = Global(kSaveVehicles);
    for (int i = 0; v && i < Rd<int>(v, 0x7950) && i < 114; ++i) {
        const BYTE* const one = Rd<const BYTE*>(v, 0xD0 + static_cast<size_t>(i) * 0x110);
        if (one && Rd<uint32_t>(one, 0x498) <= 3) s.rides += OnHisBuilding(places, one + 0xE8);
    }
}
inline void SaveLook(SaveGate& s, const BYTE* sam) {
    const BYTE* const m = Global(kBuildings);
    s.stands = false, s.shelf = s.rides = s.lies = s.coming = 0;
    if (g_body.entity && !g_body.leaving && !s.kept && FindComponent(g_body.entity, kTypePlaceKept)) s.kept = true, Event("saves: the other Sam has the part that puts his place into a save: no save passes until the game is started again");
    if (m && g_guard.numbers) {
        const int places = HisPlaces(m);
        if (places) s.stands = sam && OnHisBuilding(places, sam + 0xE8), LookAtCargo(s, places), LookAtVehicles(s, places);
        for (const Build& e : g_builds.his) s.coming += e.number_here && !e.stood && !Call<BYTE*>(kBuildFind, m, e.number_here);
    }
    s.looked = Now();
}
inline void LeaveHolds() {
    if (g_guard.numbers && (!MaterialsReady() || g_materials.leaks)) Event("disconnect: a record of raw materials of one of his buildings may be in this save (its guard is %s); the game drops it at the next save", g_materials.on ? "broken" : "not in");
    if (const char* const what = WhatHolds()) Event("disconnect: this save is made although %s (cargo on his shelves %d, lying on his buildings %d, vehicles %d, Sam %d)", what, g_gate.shelf, g_gate.lies, g_gate.rides, g_gate.stands);
}
inline const char* SaveName(int type) { return type == 1 ? "manual save" : type == 4 ? "autosave" : type == 8 ? "checkpoint" : type == 0x10 ? "save before a fight" : type == 2 || type == 0x40 ? "quick save" : "save"; }
inline void SaveWatch(SaveGate& s) {
    if (s.runs == SaveWay::Shut) return;
    const BYTE* const h = Global(kSaveHolder);
    const double took = static_cast<double>(Now() - s.since) / static_cast<double>(g_echo.freq);
    const bool together = s.runs == SaveWay::Together;
    if (together && !s.spoiled && g_guard.calls != s.calls && (g_guard.leaks || g_materials.leaks || ds2more::OthersLeak(kSeat))) {
        for (int i = 0; SaveIsMade() && i < 300; ++i) Sleep(1);
        if (!SaveIsMade()) {
            const bool late = !g_guard.dead && !g_materials.leaks && g_guard.leaks == g_guard.late && !ds2more::OthersLeak(kSeat) && s.late < kLateMost - 1;
            const bool out = DropSave();
            s.spoiled = true, s.stopped = !late || !out, s.thrown += out, ++s.late;
            if (!s.stopped) Event("save: a building of his came in while the game wrote: the game threw the save away. The next one may pass");
            else Event(out ? "save: something of his could not be left out, the game threw the save away. No other passes until the game is started again" : "save: something of his could not be left out, and THE SAVE HOLDS IT: it was too late to stop it. No other passes until the game is started again");
        }
    }
    if (together && !s.spoiled) {
        for (int i = 0; ShipSaveWaited() && SaveJobAt() == 2 && i < 3000; ++i) Sleep(1);
        ShipSaveJudge(SaveJobAt());
        if (ShipSaveBad() || CargoLeaks()) {
            for (int i = 0; SaveIsMade() && i < 300; ++i) Sleep(1);
            if (!SaveIsMade()) {
                const bool out = DropSave();
                s.spoiled = true, s.stopped = s.stopped || !out, s.thrown += out, s.again = Now() + g_echo.freq * 60;
                Event("save: %s could not be left out (%s)%s", ShipSaveBad() ? "the host's place for his ship" : "cargo of his", g_cargo_gate.leak, out ? ": the game threw the save away, and the next one may pass in a minute" : ", and THE SAVE HOLDS IT: it was too late to stop it. No other passes until the game is started again");
            }
        }
    }
    if (together && !s.spoiled && WhatHolds() && DropSave()) s.spoiled = true, ++s.thrown, Event("save: %s: the game threw the save away. The next one may pass", WhatHolds());
    if (SaveJobRuns()) {
        const BYTE* const job = Rd<BYTE*>(Rd<BYTE*>(h, 0x348), 0);
        s.saw = true;
        if (job && Rd<int>(job, 0x10) > s.top) s.top = Rd<int>(job, 0x10);
        return;
    }
    if (!s.saw && took < 1) return;
    const bool written = s.saw && s.top >= 4 && h && Rd<BYTE>(h, 0x42B) == 1 && !s.spoiled;
    ++(written ? s.written : s.failed);
    if (written) s.late = 0;
    if (together && written && g_guard.calls == s.calls && Global(kBuildings)) s.stopped = true, Event("save: the save guard was passed by: THE SAVE MAY HOLD HIS BUILDINGS. No other passes until the game is started again");
    if (together) Event("save: %s (kind %X) %s in %.1f s (as far as %d), %d of his buildings and %ld records of materials left out, %d marks left on", SaveName(s.type), s.kind, written ? "SAVED" : "NOT SAVED", took, s.top, g_guard.left_out, g_materials.left_out, g_guard.still_marked);
    else Event("save: %s (kind %X) %s in %.1f s (as far as %d), alone, as the game made it", SaveName(s.type), s.kind, written ? "SAVED" : "NOT SAVED", took, s.top);
    s.runs = SaveWay::Shut;
}
inline bool SavesAreOver() {
    const SaveGate& s = g_gate;
    return g_echo.off || s.dead || s.stopped || s.kept || !GuardReady() || g_guard.no_room || !MaterialsReady() || !g_owners.on || g_owners.dead || g_owners.hook_dead || WorldPartsBroke();
}
inline void SaysSavesAreOver(SaveGate& s, bool world) {
    if (s.said || !world || !g_saves_together || !s.met || !SavesAreOver()) return;
    if (!ShowInFeedAs("Automatic saves are off. Choose Disconnect to save, then restart the game.", kFeedGone)) return;
    s.said = true, Event("save: told the player that nothing is saved by itself any more: %s", WhyNotTogether() ? WhyNotTogether() : "?");
}
inline void GateStep(bool world, const BYTE* sam) {
    SaveGate& s = g_gate;
    if (g_echo.on_title && !SomethingOfHis()) s.shared = s.met = s.copied = s.stands = false, s.shelf = s.rides = s.lies = s.coming = 0, s.opened = s.looked = 0;
    else if ((world && sam && SaveSession()) || SomethingOfHis()) s.shared = true;
    if (g_two_pcs && g_pair.open && g_pair.seen == LineState::Open) {
        if (!s.opened) s.opened = Clock();
        if (world && sam) s.met = true;
    } else {
        s.opened = 0;
    }
    const bool on_its_way = g_saves_together && (SaveWaits() || (s.runs == SaveWay::Together && s.top < 4));
    if (world && s.shared && (!s.looked || on_its_way || Now() - s.looked > g_echo.freq * kLookEvery)) Guarded(&s.dead, "what a save would hold", [&] { SaveLook(s, sam); });
    Guarded(&s.dead, "watching a save", [&] { SaveWatch(s); });
    static volatile LONG say_dead = 0;
    if (kSeat == 1) Guarded(&say_dead, "the word about saves", [&] { SaysSavesAreOver(s, world && sam); });
}
inline void LogGate() {
    const SaveGate& s = g_gate;
    const char *const alone = WhyNotAlone(), *const together = WhyNotTogether();
    if (!g_log_now) return;
    g_log_now("saves%s: alone %s (%s), together %s (%s) | passed alone %ld, together %ld, past the manager %ld; written %d, not written %d, thrown away %d",
              s.dead ? " (OFF AFTER A FAULT)" : "", g_saves_alone ? "ON" : "off in this build", alone ? alone : "nothing speaks against it", g_saves_together ? "ON" : "off in this build", together ? together : "nothing speaks against it", s.alone, s.together, s.not_asked, s.written, s.failed, s.thrown);
    g_log_now("save, what it would hold: my own pieces on his shelves %d (sort %d), lying on his buildings %d | vehicles of mine on his buildings %d | Sam stands on one of his buildings: %s | buildings of his still on their way %d | the other Sam's place: %s | raw materials%s%s: written %ld times, records of his left out %ld | a part asks to wait %ld",
              s.shelf, s.sort, s.lies, s.rides, s.stands ? "yes" : "no", s.coming, s.kept ? "YES, KEPT" : "no", g_materials.on ? "" : " (OFF)", g_materials.dead ? " (OFF AFTER A FAULT)" : "", g_materials.calls, g_materials.left_out, g_save_hold);
}

}
