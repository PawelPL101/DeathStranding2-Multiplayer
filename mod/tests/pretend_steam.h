#pragma once

enum { kPsFriends, kPsLobbies, kPsMessages, kPsRelay, kPsUser, kPsUtils, kPsFaces };
constexpr int kPsPcs = 6, kPsFlights = 4096, kPsLobbyRoom = 8, kPsKeys = 20, kPsCalls = 16;
constexpr uint64_t kPsIds = 0x0110000100000000ull + 7340000;
constexpr BYTE kPsAddress[4] = {203, 0, 113, 77};

struct PsPc;
struct PsFace { PsPc* pc; int kind; };
struct PsMessage {
    void* data;
    int size;
    uint32_t connection;
    BYTE peer[136];
    int64_t user, when, number;
    void (*free_data)(PsMessage*);
    void (*release)(PsMessage*);
    int channel, flags;
    int64_t user2;
    uint32_t lane;
    volatile LONG released;
};
static_assert(offsetof(PsMessage, peer) == 0x10 && offsetof(PsMessage, release) == 0xB8);
struct PsEnd {
    int state;
    bool yes;
    int why;
    uint32_t serial;
    int64_t route_at, since;
};
struct PsFlight {
    int64_t due;
    int from, to, bytes, channel;
    uint32_t serial;
    BYTE data[1400];
};
struct PsData { char key[16], value[512]; };
struct PsLobby {
    uint64_t id;
    int kind, most, owner, member[kPsPcs], members;
    int64_t since[kPsPcs + 1];
    PsData data[kPsKeys], before[kPsKeys];
    int64_t written;
    char says[kPsPcs + 1][512];
    bool hand;
};
struct PsCall {
    uint64_t id;
    int number, bytes, kind;
    uint64_t lobby;
    int64_t due;
    bool done, fails, never;
    BYTE answer[24];
};
struct PsCopy { uint64_t lobby; int64_t due; bool there; PsData data[kPsKeys]; };
struct PsPc {
    PsFace face[kPsFaces];
    SteamCalls calls;
    SteamWire wire;
    uint64_t id;
    bool here;
    bool breaks;
    bool offline;
    int direct;
    bool has_sent;
    int64_t relay_from;
    int waits;
    PsEnd to[kPsPcs + 1];
    SteamLobby lobby;
    ds2more::Online seats;
    bool friends[kPsPcs + 1];
    uint32_t plays;
    PsCall call[kPsCalls];
    PsCopy copy[kPsLobbyRoom];
    SteamListener* listener;
    SteamInvite invited;
    PsData want[4];
    int wants, want_most;
    uint64_t found[kPsLobbyRoom], invites[4];
    int finds, invited_many;
    uint64_t let_in;
};
struct PsFaults { volatile LONG wrong_self, wrong_who, twice, late_lock, not_built, too_big, wrong_thread, wrong_call, listens_twice; };
struct PsWorld {
    SRWLOCK lock;
    PsPc pc[kPsPcs + 1];
    PsFlight* flight;
    uint32_t dice, serial;
    int loss, twice, least, most;
    int route_least, route_most;
    bool no_lock, false_lock;
    bool goes_direct, no_mark;
    volatile LONG alive, early, sent, closed;
    PsLobby lobbies[kPsLobbyRoom];
    uint64_t calls, lobby_ids;
    int refuse_make, refuse_enter, fail_calls, lose_calls;
    int lag;
    volatile LONG asked, made, entered, left;
    PsFaults bad;
};
static PsWorld g_ps;

static int64_t PsNow() {
    LARGE_INTEGER q, f;
    QueryPerformanceCounter(&q), QueryPerformanceFrequency(&f);
    return static_cast<int64_t>(static_cast<double>(q.QuadPart) * 1e6 / static_cast<double>(f.QuadPart));
}
static int PsDice(int from, int to) {
    g_ps.dice = g_ps.dice * 1664525u + 1013904223u;
    return to <= from ? from : from + static_cast<int>((g_ps.dice >> 8) % static_cast<uint32_t>(to - from + 1));
}
struct PsHold {
    PsHold() { AcquireSRWLockExclusive(&g_ps.lock); }
    ~PsHold() { ReleaseSRWLockExclusive(&g_ps.lock); }
};
static PsPc* PsOf(void* self, int kind) {
    const PsFace* const f = static_cast<const PsFace*>(self);
    for (int i = 1; i <= kPsPcs; ++i)
        for (int k = 0; k < kPsFaces; ++k)
            if (f == &g_ps.pc[i].face[k] && k == kind) return &g_ps.pc[i];
    return InterlockedIncrement(&g_ps.bad.wrong_self), nullptr;
}
static int PsIndex(const PsPc* p) { return static_cast<int>(p - g_ps.pc); }
static int PsWho(const void* who) {
    uint32_t kind, size;
    uint64_t id;
    memcpy(&kind, who, 4), memcpy(&size, static_cast<const BYTE*>(who) + 4, 4), memcpy(&id, static_cast<const BYTE*>(who) + 8, 8);
    bool rest = false;
    for (int i = 16; i < 136; ++i) rest = rest || static_cast<const BYTE*>(who)[i];
    if (kind != 16 || size != 8 || rest) return InterlockedIncrement(&g_ps.bad.wrong_who), 0;
    for (int i = 1; i <= kPsPcs; ++i)
        if (g_ps.pc[i].id == id) return i;
    return 0;
}
static void PsMeet(int a, int b) {
    PsEnd &e = g_ps.pc[a].to[b], &h = g_ps.pc[b].to[a];
    const int64_t now = PsNow();
    if ((e.state == 1 || e.state == 2) && now - e.since > 10 * 1000000) e.state = 5, e.why = 5003;
    if (e.state < 1 || e.state > 2 || h.state < 1 || h.state > 3 || e.serial != h.serial) return;
    if (!e.yes || !h.yes || now < e.route_at) return void(e.state = now < e.route_at ? 1 : 2);
    e.state = 3;
    if (h.state != 3) h.state = 3;
}
static bool PsJoined(int a, int b) {
    PsMeet(a, b);
    const PsEnd &e = g_ps.pc[a].to[b], &h = g_ps.pc[b].to[a];
    return e.state == 3 && h.state == 3 && e.serial == h.serial && g_ps.pc[a].here && g_ps.pc[b].here;
}
static void PsFly(int from, int to, const void* data, int bytes, int channel, uint32_t serial, int64_t due) {
    for (int i = 0; i < kPsFlights; ++i) {
        PsFlight& f = g_ps.flight[i];
        if (f.due) continue;
        f.from = from, f.to = to, f.bytes = bytes, f.channel = channel, f.serial = serial, f.due = due;
        memcpy(f.data, data, static_cast<size_t>(bytes));
        return;
    }
}
static int PsSend(void* self, const void* who, const void* data, uint32_t n, int flags, int channel) {
    PsHold hold;
    PsPc* const me = PsOf(self, kPsMessages);
    if (!me || !me->here) return 2;
    const int a = PsIndex(me), b = PsWho(who);
    if (!b || b == a) return 8;
    if (n > 1400) return InterlockedIncrement(&g_ps.bad.too_big), 8;
    me->has_sent = true;
    InterlockedIncrement(&g_ps.sent);
    PsEnd &e = me->to[b], &h = g_ps.pc[b].to[a];
    PsMeet(a, b);
    if (e.state >= 4) {
        if (!(flags & 32)) return 3;
        e = {};
    }
    const int64_t now = PsNow();
    if (!e.state) {
        const bool answers = h.state == 1 || h.state == 2;
        e.state = 1, e.why = 0, e.since = now;
        e.serial = answers ? h.serial : ++g_ps.serial;
        e.route_at = answers ? h.route_at : now + 1000ll * PsDice(g_ps.route_least, g_ps.route_most);
        if (!answers && g_ps.pc[b].here) h = {}, h.state = 1, h.serial = e.serial, h.route_at = e.route_at, h.since = now;
    }
    e.yes = true;
    if (!PsJoined(a, b)) return InterlockedIncrement(&g_ps.early), 1;
    if (PsDice(1, 100) <= g_ps.loss) return 1;
    for (int copies = PsDice(1, 100) <= g_ps.twice ? 2 : 1; copies--;) PsFly(a, b, data, static_cast<int>(n), channel, e.serial, now + 1000ll * PsDice(g_ps.least, g_ps.most) + 1);
    return 1;
}
static void PsRelease(PsMessage* m) {
    if (InterlockedIncrement(&m->released) != 1) return void(InterlockedIncrement(&g_ps.bad.twice));
    memset(m->data, 0xDD, static_cast<size_t>(m->size));
    HeapFree(GetProcessHeap(), 0, m->data);
    InterlockedDecrement(&g_ps.alive);
}
static void PsReleaseByName(void* m) { static_cast<PsMessage*>(m)->release(static_cast<PsMessage*>(m)); }
static int PsReceive(void* self, int channel, void** out, int most) {
    PsHold hold;
    PsPc* const me = PsOf(self, kPsMessages);
    if (!me || !me->here) return 0;
    const int b = PsIndex(me);
    const int64_t now = PsNow();
    int n = 0;
    while (n < most) {
        PsFlight* first = nullptr;
        for (int i = 0; i < kPsFlights; ++i) {
            PsFlight& f = g_ps.flight[i];
            if (f.due && f.to == b && f.due <= now && f.channel == channel && (!first || f.due < first->due)) first = &f;
        }
        if (!first) break;
        const PsEnd& e = me->to[first->from];
        const bool heard = !first->serial || (e.yes && e.state >= 1 && e.state <= 3 && e.serial == first->serial);
        if (heard) {
            PsMessage* const m = static_cast<PsMessage*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(PsMessage)));
            m->data = HeapAlloc(GetProcessHeap(), 0, static_cast<size_t>(first->bytes) + 1), m->size = first->bytes, m->release = &PsRelease, m->channel = channel;
            memcpy(m->data, first->data, static_cast<size_t>(first->bytes));
            const uint32_t kind = 16, size = 8;
            memcpy(m->peer, &kind, 4), memcpy(m->peer + 4, &size, 4), memcpy(m->peer + 8, &g_ps.pc[first->from].id, 8);
            InterlockedIncrement(&g_ps.alive);
            out[n++] = m;
        }
        first->due = 0;
    }
    return n;
}
static bool PsAccept(void* self, const void* who) {
    PsHold hold;
    PsPc* const me = PsOf(self, kPsMessages);
    const int b = me ? PsWho(who) : 0;
    if (!b || !me->here || me->to[b].state < 1 || me->to[b].state > 3) return false;
    return me->to[b].yes = true;
}
static bool PsClose(void* self, const void* who) {
    PsHold hold;
    PsPc* const me = PsOf(self, kPsMessages);
    const int b = me ? PsWho(who) : 0, a = me ? PsIndex(me) : 0;
    if (!b || !me->to[b].state) return false;
    PsEnd &e = me->to[b], &h = g_ps.pc[b].to[a];
    for (int i = 0; i < kPsFlights; ++i)
        if (g_ps.flight[i].due && g_ps.flight[i].serial == e.serial) g_ps.flight[i].due = 0;
    if (h.serial == e.serial && h.state) h.yes ? (h.state = 4, h.why = 1000) : (h.state = 0);
    e = {};
    InterlockedIncrement(&g_ps.closed);
    return true;
}
static int PsInfo(void* self, const void* who, void* info, void* quick) {
    if (static_cast<const PsFace*>(self)->pc->breaks) RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
    PsHold hold;
    PsPc* const me = PsOf(self, kPsMessages);
    const int b = me ? PsWho(who) : 0, a = me ? PsIndex(me) : 0;
    if (!b || !me->here) return 0;
    PsMeet(a, b);
    const PsEnd& e = me->to[b];
    BYTE* const i = static_cast<BYTE*>(info);
    int* const q = static_cast<int*>(quick);
    memset(i, 0, 696), memset(q, 0, 120);
    if (!e.state) return 0;
    const bool direct = g_ps.goes_direct || (me->direct && g_ps.pc[b].direct);
    memcpy(i, who, 136);
    memcpy(i + 176, &e.state, 4), memcpy(i + 180, &e.why, 4);
    if (direct) i[148 + 10] = i[148 + 11] = 0xFF, memcpy(i + 148 + 12, kPsAddress, 4), i[148 + 16] = 0x31, i[148 + 17] = 0xA3;
    sprintf_s(reinterpret_cast<char*>(i + 184), 128, "closed by steamid:%llu", g_ps.pc[b].id);
    sprintf_s(reinterpret_cast<char*>(i + 312), 128, "P2P steamid:%llu vport %d at %d.%d.%d.%d", g_ps.pc[b].id, 0, kPsAddress[0], kPsAddress[1], kPsAddress[2], kPsAddress[3]);
    const uint32_t relay = 0x667261, flags = 16;
    if (e.state == 3 && !direct && !g_ps.no_mark) memcpy(i + 172, &relay, 4), memcpy(i + 440, &flags, 4);
    q[0] = e.state, q[1] = g_ps.least + g_ps.most, q[9] = me->waits;
    return e.state;
}
static bool PsSet(void* self, int which, int value) {
    PsHold hold;
    PsPc* const me = PsOf(self, kPsRelay);
    if (!me || which != 104 || g_ps.no_lock) return false;
    if (me->has_sent) InterlockedIncrement(&g_ps.bad.late_lock);
    if (!g_ps.false_lock) me->direct = value;
    return true;
}
static int PsGet(void* self, int which, int scope, intptr_t object, int* type, void* out, size_t* bytes) {
    PsHold hold;
    PsPc* const me = PsOf(self, kPsRelay);
    if (!me || (which != 104 && which != 33)) return -1;
    if (scope != 1 || object) return -2;
    if (*bytes < 4) return -3;
    const int value = which == 104 ? me->direct : 1200;
    return memcpy(out, &value, 4), *bytes = 4, *type = 1, 1;
}
static void PsStart(void* self) {
    PsHold hold;
    PsPc* const me = PsOf(self, kPsRelay);
    if (me && !me->relay_from) me->relay_from = PsNow();
}
static int PsStatus(void* self, void*) {
    PsHold hold;
    const PsPc* const me = PsOf(self, kPsRelay);
    return !me || !me->relay_from ? 1 : PsNow() - me->relay_from < 200000 ? 3 : 100;
}
static bool PsLogged(void* self) { const PsPc* const me = PsOf(self, kPsUser); return me && !me->offline; }
static uint64_t PsMyId(void* self) { const PsPc* const me = PsOf(self, kPsUser); return me ? me->id : 0; }
static bool PsOverlay(void* self) { return PsOf(self, kPsUtils) == nullptr; }
static uint32_t PsApp(void* self) { return PsOf(self, kPsUtils) ? 3280350u : 0u; }
static uint64_t PsNotBuilt() { return InterlockedIncrement(&g_ps.bad.not_built), 0; }

static thread_local int t_ps_runs = 0;
static thread_local char t_ps_text[512];
static PsPc* PsRuns(void* self, int kind) {
    PsPc* const p = PsOf(self, kind);
    if (p && t_ps_runs != PsIndex(p)) InterlockedIncrement(&g_ps.bad.wrong_thread);
    return p && p->here ? p : nullptr;
}
static int PsPcWith(uint64_t id) {
    for (int i = 1; i <= kPsPcs; ++i)
        if (g_ps.pc[i].id == id) return i;
    return 0;
}
static PsLobby* PsLobbyWith(uint64_t id) {
    for (PsLobby& l : g_ps.lobbies)
        if (id && l.id == id) return &l;
    return nullptr;
}
static bool PsIn(const PsLobby& l, int pc) {
    for (int i = 0; i < l.members; ++i)
        if (l.member[i] == pc) return true;
    return false;
}
static void PsGo(PsLobby& l, int pc) {
    int kept = 0;
    for (int i = 0; i < l.members; ++i)
        if (l.member[i] != pc) l.member[kept++] = l.member[i];
    if (kept != l.members) InterlockedIncrement(&g_ps.left);
    l.members = kept, l.says[pc][0] = 0;
    if (!kept) l = PsLobby{};
    else if (l.owner == pc) l.owner = l.member[0];
}
static bool PsPut(PsLobby& l, const char* key, const char* value) {
    for (PsData& d : l.data)
        if (!d.key[0] || !strcmp(d.key, key)) return strcpy_s(d.key, key), strcpy_s(d.value, value), true;
    return false;
}
static int PsFriendCount(void* self, int flags) {
    PsHold hold;
    const PsPc* const me = PsRuns(self, kPsFriends);
    int n = 0;
    for (int i = 1; me && flags == 4 && i <= kPsPcs; ++i) n += me->friends[i];
    return n;
}
static uint64_t PsFriendAt(void* self, int index, int flags) {
    PsHold hold;
    const PsPc* const me = PsRuns(self, kPsFriends);
    for (int i = 1; me && flags == 4 && i <= kPsPcs; ++i)
        if (me->friends[i] && !index--) return g_ps.pc[i].id;
    return 0;
}
static bool PsFriendPlays(void* self, uint64_t who, void* game24) {
    PsHold hold;
    const PsPc* const me = PsRuns(self, kPsFriends);
    const int b = PsPcWith(who);
    memset(game24, 0, 24);
    if (!me || !b || !me->friends[b] || !g_ps.pc[b].here || !g_ps.pc[b].plays) return false;
    const uint64_t app = g_ps.pc[b].plays;
    uint64_t lobby = 0;
    for (const PsLobby& l : g_ps.lobbies)
        if (l.id && l.kind != 3 && PsIn(l, b) && PsNow() - l.since[b] > 1000ll * g_ps.lag) lobby = l.id;
    memcpy(game24, &app, 8), memcpy(static_cast<BYTE*>(game24) + 8, kPsAddress, 4), memcpy(static_cast<BYTE*>(game24) + 16, &lobby, 8);
    return true;
}
static bool PsIsFriend(void* self, uint64_t who, int flags) {
    PsHold hold;
    const PsPc* const me = PsRuns(self, kPsFriends);
    const int b = PsPcWith(who);
    return me && b && flags == 4 && me->friends[b];
}
static const char* PsFriendName(void* self, uint64_t who) {
    PsHold hold;
    return PsRuns(self, kPsFriends) ? sprintf_s(t_ps_text, "Porter<%d>", PsPcWith(who)), t_ps_text : "";
}
static uint64_t PsAskFor(PsPc* me, int number, uint64_t lobby, int kind, int most) {
    for (PsCall& c : me->call) {
        if (c.id) continue;
        c = {}, c.id = 0x7000 + ++g_ps.calls, c.number = number, c.lobby = lobby, c.kind = kind, c.bytes = most, c.due = PsNow() + 1000ll * PsDice(30, 120);
        if (g_ps.lose_calls > 0) --g_ps.lose_calls, c.never = true;
        else if (g_ps.fail_calls > 0) --g_ps.fail_calls, c.fails = true;
        return c.id;
    }
    return 0;
}
static uint64_t PsCreate(void* self, int kind, int most) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    return me ? PsAskFor(me, 513, 0, kind, most) : 0;
}
static uint64_t PsEnter(void* self, uint64_t lobby) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    return me ? PsAskFor(me, 504, lobby, 0, 0) : 0;
}
static void PsLeave(void* self, uint64_t lobby) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    if (PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr) PsGo(*l, PsIndex(me));
}
static int PsMembers(void* self, uint64_t lobby) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    const PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    return l && PsIn(*l, PsIndex(me)) ? l->members : 0;
}
static uint64_t PsMemberAt(void* self, uint64_t lobby, int i) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    const PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    return l && PsIn(*l, PsIndex(me)) && i >= 0 && i < l->members ? g_ps.pc[l->member[i]].id : 0;
}
static uint64_t PsOwner(void* self, uint64_t lobby) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    const PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    return l && PsIn(*l, PsIndex(me)) ? g_ps.pc[l->owner].id : 0;
}
static const char* PsGetData(void* self, uint64_t lobby, const char* key) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    const PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    const PsData* from = l && PsIn(*l, PsIndex(me)) ? (l->owner != PsIndex(me) && PsNow() - l->written < 250000 ? l->before : l->data) : nullptr;
    for (int i = 0; me && !from && i < kPsLobbyRoom; ++i)
        if (me->copy[i].lobby == lobby && me->copy[i].there) from = me->copy[i].data;
    t_ps_text[0] = 0;
    for (int i = 0; from && i < kPsKeys; ++i)
        if (!strcmp(from[i].key, key)) strcpy_s(t_ps_text, from[i].value);
    return t_ps_text;
}
static bool PsSetData(void* self, uint64_t lobby, const char* key, const char* value) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    if (!l || l->owner != PsIndex(me)) return false;
    if (PsNow() - l->written >= 250000) memcpy(l->before, l->data, sizeof(l->data)), l->written = PsNow();
    return PsPut(*l, key, value);
}
static void PsWantText(void* self, const char* key, const char* value, int how) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    if (!me || how || me->wants == 4) return void(InterlockedIncrement(&g_ps.bad.wrong_call));
    strcpy_s(me->want[me->wants].key, key), strcpy_s(me->want[me->wants++].value, value);
}
static void PsWantFar(void* self, int how) { PsHold hold; if (!PsRuns(self, kPsLobbies) || how < 0 || how > 3) InterlockedIncrement(&g_ps.bad.wrong_call); }
static void PsWantMost(void* self, int most) { PsHold hold; if (PsPc* const me = PsRuns(self, kPsLobbies)) me->want_most = most; }
static uint64_t PsAskList(void* self) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    return me ? PsAskFor(me, 510, 0, 0, 0) : 0;
}
static uint64_t PsListAt(void* self, int i) {
    PsHold hold;
    const PsPc* const me = PsRuns(self, kPsLobbies);
    return me && i >= 0 && i < me->finds ? me->found[i] : 0;
}
static const char* PsMemberData(void* self, uint64_t lobby, uint64_t who, const char* key) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    const PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    const int b = PsPcWith(who);
    t_ps_text[0] = 0;
    if (l && b && PsIn(*l, PsIndex(me)) && PsIn(*l, b) && !strcmp(key, "proof")) strcpy_s(t_ps_text, l->says[b]);
    return t_ps_text;
}
static void PsSetMemberData(void* self, uint64_t lobby, const char* key, const char* value) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    if (l && PsIn(*l, PsIndex(me)) && !strcmp(key, "proof")) strcpy_s(l->says[PsIndex(me)], value);
}
static int PsFriendState(void* self, uint64_t who) {
    PsHold hold;
    const int b = PsRuns(self, kPsFriends) ? PsPcWith(who) : 0;
    return b && g_ps.pc[b].here;
}
static bool PsInvite(void* self, uint64_t lobby, uint64_t who) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    const PsLobby* const l = me ? PsLobbyWith(lobby) : nullptr;
    if (!l || !PsIn(*l, PsIndex(me)) || me->invited_many == 4) return false;
    return me->invites[me->invited_many++] = who, true;
}
static bool PsAskData(void* self, uint64_t lobby) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsLobbies);
    if (!me) return false;
    PsCopy* to = nullptr;
    for (PsCopy& c : me->copy)
        if (c.lobby == lobby) to = &c;
    for (PsCopy& c : me->copy)
        if (!to && !PsLobbyWith(c.lobby)) to = &c, c = {};
    if (!to) return false;
    return to->lobby = lobby, to->due = PsNow() + 1000ll * PsDice(20, 80), true;
}
static bool PsCallDone(void* self, uint64_t call, bool* failed) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsUtils);
    for (int i = 0; me && i < kPsCalls; ++i)
        if (me->call[i].id == call && me->call[i].done) return *failed = me->call[i].fails, true;
    return false;
}
static bool PsCallResult(void* self, uint64_t call, void* out, int bytes, int number, bool* failed) {
    PsHold hold;
    PsPc* const me = PsRuns(self, kPsUtils);
    for (int i = 0; me && i < kPsCalls; ++i) {
        PsCall& c = me->call[i];
        if (c.id != call || !c.done) continue;
        if (number != c.number || bytes != (number == 513 ? 16 : number == 510 ? 4 : 24)) return InterlockedIncrement(&g_ps.bad.wrong_call), false;
        *failed = c.fails;
        if (!c.fails) memcpy(out, c.answer, static_cast<size_t>(bytes));
        return c = {}, true;
    }
    return InterlockedIncrement(&g_ps.bad.wrong_call), false;
}
static void PsListen(void* listener, int number) {
    SteamListener* const l = static_cast<SteamListener*>(listener);
    PsHold hold;
    if (!t_ps_runs) return void(InterlockedIncrement(&g_ps.bad.wrong_thread));
    PsPc& me = g_ps.pc[t_ps_runs];
    if (me.listener || number != 333 || l->flags || !l->table) return void(InterlockedIncrement(&g_ps.bad.listens_twice));
    l->flags |= 1, l->number = number, me.listener = l;
}
static void PsRunCallbacks(int n) {
    PsPc& me = g_ps.pc[n];
    SteamListener* tell = nullptr;
    SteamInvite what = {};
    {
        PsHold hold;
        if (!me.here) return;
        const int64_t now = PsNow();
        for (PsCall& c : me.call) {
            if (!c.id || c.done || c.never || now < c.due) continue;
            c.done = true;
            if (c.fails) continue;
            if (c.number == 510) {
                me.finds = 0;
                for (const PsLobby& l : g_ps.lobbies) {
                    bool fits = l.id && (l.kind == 2 || l.kind == 3) && l.members < l.most && me.finds < me.want_most;
                    for (int w = 0; fits && w < me.wants; ++w) {
                        bool has = false;
                        for (const PsData& d : l.data) has = has || (!strcmp(d.key, me.want[w].key) && !strcmp(d.value, me.want[w].value));
                        fits = has;
                    }
                    if (!fits) continue;
                    me.found[me.finds++] = l.id;
                    PsCopy* to = nullptr;
                    for (PsCopy& k : me.copy)
                        if (k.lobby == l.id) to = &k;
                    for (PsCopy& k : me.copy)
                        if (!to && !PsLobbyWith(k.lobby)) to = &k;
                    if (to) to->lobby = l.id, to->there = true, to->due = 0, memcpy(to->data, l.data, sizeof(to->data));
                }
                me.wants = 0;
                const uint32_t many = static_cast<uint32_t>(me.finds);
                memcpy(c.answer, &many, 4);
            } else if (c.number == 513) {
                SteamMade m = {16, 0, 0};
                PsLobby* room = nullptr;
                for (PsLobby& l : g_ps.lobbies)
                    if (!l.id) room = &l;
                if (g_ps.refuse_make > 0) --g_ps.refuse_make;
                else if (room) *room = {}, room->id = 0x0186000000000000ull + 90210 + ++g_ps.lobby_ids, room->kind = c.kind, room->most = c.bytes, room->owner = n, room->member[0] = n, room->members = 1, room->since[n] = now, m = {1, 0, room->id}, InterlockedIncrement(&g_ps.made);
                memcpy(c.answer, &m, sizeof(m));
            } else {
                PsLobby* const l = PsLobbyWith(c.lobby);
                bool known = me.let_in == c.lobby || (l && l->kind >= 2);
                for (int i = 0; l && i < l->members; ++i) known = known || me.friends[l->member[i]];
                SteamEntered e = {c.lobby, 0, false, !l ? 2u : !known ? 3u : l->members >= l->most ? 4u : 1u, 0};
                if (g_ps.refuse_enter > 0) --g_ps.refuse_enter, e.answer = 5;
                if (e.answer == 1 && !PsIn(*l, n)) l->member[l->members++] = n, l->since[n] = now, l->says[n][0] = 0, InterlockedIncrement(&g_ps.entered);
                memcpy(c.answer, &e, sizeof(e));
            }
        }
        for (PsCopy& c : me.copy) {
            if (!c.lobby || !c.due || now < c.due) continue;
            const PsLobby* const l = PsLobbyWith(c.lobby);
            c.due = 0;
            if (l) c.there = true, memcpy(c.data, l->data, sizeof(c.data));
        }
        if (me.listener && me.invited.lobby) tell = me.listener, what = me.invited, me.invited = {};
    }
    if (tell) reinterpret_cast<void (*)(void*, void*)>(const_cast<void*>(tell->table[1]))(tell, &what);
}
static void PsPump(int n) {
    t_ps_runs = n;
    PsRunCallbacks(n);
    LobbyListens(g_ps.pc[n].lobby), LobbyTurn(g_ps.pc[n].lobby, ToMicro(Now()));
    t_ps_runs = 0;
}

template <int N, int Kind> static void* PsGives() {
    PsPc& p = g_ps.pc[N];
    InterlockedIncrement(&g_ps.asked);
    return p.here ? &p.face[Kind] : nullptr;
}
struct PsAsk { int pc; const char* without; };
template <class F> static void* PsPlain(F* f) { return reinterpret_cast<void*>(f); }
template <int N> static void* PsFindAt(const char* name) {
    static const struct { const char* name; void* f; } all[] = {
        {"SteamAPI_SteamFriends_v017", PsPlain(&PsGives<N, kPsFriends>)}, {"SteamAPI_SteamMatchmaking_v009", PsPlain(&PsGives<N, kPsLobbies>)}, {"SteamAPI_SteamNetworkingMessages_SteamAPI_v002", PsPlain(&PsGives<N, kPsMessages>)},
        {"SteamAPI_SteamNetworkingUtils_SteamAPI_v004", PsPlain(&PsGives<N, kPsRelay>)}, {"SteamAPI_SteamUser_v023", PsPlain(&PsGives<N, kPsUser>)}, {"SteamAPI_SteamUtils_v010", PsPlain(&PsGives<N, kPsUtils>)},
        {"SteamAPI_ISteamNetworkingMessages_SendMessageToUser", PsPlain(&PsSend)}, {"SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel", PsPlain(&PsReceive)},
        {"SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser", PsPlain(&PsAccept)}, {"SteamAPI_ISteamNetworkingMessages_CloseSessionWithUser", PsPlain(&PsClose)},
        {"SteamAPI_ISteamNetworkingMessages_GetSessionConnectionInfo", PsPlain(&PsInfo)}, {"SteamAPI_SteamNetworkingMessage_t_Release", PsPlain(&PsReleaseByName)},
        {"SteamAPI_ISteamNetworkingUtils_GetRelayNetworkStatus", PsPlain(&PsStatus)}, {"SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess", PsPlain(&PsStart)},
        {"SteamAPI_ISteamNetworkingUtils_SetGlobalConfigValueInt32", PsPlain(&PsSet)}, {"SteamAPI_ISteamNetworkingUtils_GetConfigValue", PsPlain(&PsGet)},
        {"SteamAPI_ISteamUtils_GetAppID", PsPlain(&PsApp)}, {"SteamAPI_ISteamUtils_IsOverlayEnabled", PsPlain(&PsOverlay)}, {"SteamAPI_ISteamUser_BLoggedOn", PsPlain(&PsLogged)}, {"SteamAPI_ISteamUser_GetSteamID", PsPlain(&PsMyId)},
        {"SteamAPI_ISteamFriends_GetFriendCount", PsPlain(&PsFriendCount)}, {"SteamAPI_ISteamFriends_GetFriendByIndex", PsPlain(&PsFriendAt)}, {"SteamAPI_ISteamFriends_GetFriendGamePlayed", PsPlain(&PsFriendPlays)},
        {"SteamAPI_ISteamFriends_HasFriend", PsPlain(&PsIsFriend)}, {"SteamAPI_ISteamFriends_GetFriendPersonaName", PsPlain(&PsFriendName)}, {"SteamAPI_ISteamMatchmaking_CreateLobby", PsPlain(&PsCreate)},
        {"SteamAPI_ISteamMatchmaking_JoinLobby", PsPlain(&PsEnter)}, {"SteamAPI_ISteamMatchmaking_LeaveLobby", PsPlain(&PsLeave)}, {"SteamAPI_ISteamMatchmaking_GetNumLobbyMembers", PsPlain(&PsMembers)},
        {"SteamAPI_ISteamMatchmaking_GetLobbyMemberByIndex", PsPlain(&PsMemberAt)}, {"SteamAPI_ISteamMatchmaking_GetLobbyOwner", PsPlain(&PsOwner)}, {"SteamAPI_ISteamMatchmaking_GetLobbyData", PsPlain(&PsGetData)},
        {"SteamAPI_ISteamMatchmaking_SetLobbyData", PsPlain(&PsSetData)}, {"SteamAPI_ISteamMatchmaking_RequestLobbyData", PsPlain(&PsAskData)}, {"SteamAPI_ISteamUtils_IsAPICallCompleted", PsPlain(&PsCallDone)},
        {"SteamAPI_ISteamUtils_GetAPICallResult", PsPlain(&PsCallResult)}, {"SteamAPI_RegisterCallback", PsPlain(&PsListen)},
        {"SteamAPI_ISteamMatchmaking_RequestLobbyList", PsPlain(&PsAskList)}, {"SteamAPI_ISteamMatchmaking_AddRequestLobbyListStringFilter", PsPlain(&PsWantText)}, {"SteamAPI_ISteamMatchmaking_AddRequestLobbyListDistanceFilter", PsPlain(&PsWantFar)},
        {"SteamAPI_ISteamMatchmaking_AddRequestLobbyListResultCountFilter", PsPlain(&PsWantMost)}, {"SteamAPI_ISteamMatchmaking_GetLobbyByIndex", PsPlain(&PsListAt)}, {"SteamAPI_ISteamMatchmaking_GetLobbyMemberData", PsPlain(&PsMemberData)},
        {"SteamAPI_ISteamMatchmaking_SetLobbyMemberData", PsPlain(&PsSetMemberData)}, {"SteamAPI_ISteamFriends_GetFriendPersonaState", PsPlain(&PsFriendState)}, {"SteamAPI_ISteamMatchmaking_InviteUserToLobby", PsPlain(&PsInvite)}};
    for (const auto& one : all)
        if (!strcmp(one.name, name)) return one.f;
    return nullptr;
}
static void* PsFind(const char* name, void* with) {
    const PsAsk& ask = *static_cast<const PsAsk*>(with);
    if (ask.without && !strcmp(ask.without, name)) return nullptr;
    void* const f = ask.pc == 1 ? PsFindAt<1>(name) : ask.pc == 2 ? PsFindAt<2>(name) : ask.pc == 3 ? PsFindAt<3>(name) : ask.pc == 4 ? PsFindAt<4>(name) : ask.pc == 5 ? PsFindAt<5>(name) : PsFindAt<6>(name);
    for (const SteamNamed& n : kSteamNames)
        if (!f && !strcmp(n.name, name)) return PsPlain(&PsNotBuilt);
    return f;
}
static void PsBegin(int loss, int twice, int least, int most, int pcs = 3) {
    for (int i = 0; !g_ps.flight && i < 600; ++i) {
        if (i) Sleep(100);
        g_ps.flight = static_cast<PsFlight*>(VirtualAlloc(nullptr, sizeof(PsFlight) * kPsFlights, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    }
    PsHold hold;
    for (int i = 0; i < kPsFlights; ++i) g_ps.flight[i].due = 0;
    g_ps.dice = 20261224, g_ps.loss = loss, g_ps.twice = twice, g_ps.least = least, g_ps.most = most, g_ps.route_least = 60, g_ps.route_most = 250;
    g_ps.no_lock = g_ps.false_lock = g_ps.goes_direct = g_ps.no_mark = false;
    for (PsLobby& l : g_ps.lobbies) l = PsLobby{};
    g_ps.refuse_make = g_ps.refuse_enter = g_ps.fail_calls = g_ps.lose_calls = 0, g_ps.lag = 40, g_ps.made = g_ps.entered = g_ps.left = 0;
    for (int i = 1; i <= kPsPcs; ++i) {
        PsPc& p = g_ps.pc[i];
        for (int k = 0; k < kPsFaces; ++k) p.face[k] = {&p, k};
        p.id = kPsIds + static_cast<uint64_t>(i), p.here = true, p.breaks = p.offline = false, p.direct = -1, p.has_sent = false, p.relay_from = 0, p.waits = 0;
        memset(p.to, 0, sizeof(p.to));
        PsAsk ask = {i, nullptr};
        LoadSteamCalls(&p.calls, &PsFind, &ask);
        p.wire = SteamWire{};
        p.wire.f = &p.calls;
        p.lobby = SteamLobby{};
        p.lobby.f = &p.calls, p.lobby.wire = &p.wire, p.lobby.game = 0x1108900, p.lobby.mod = 31;
        p.plays = 3280350u, p.listener = nullptr, p.invited = {}, p.let_in = 0, p.wants = p.finds = p.invited_many = 0, p.want_most = 50;
        InterlockedExchange(&p.seats.me, 0), p.lobby.seats = &p.seats;
        for (volatile LONG64& s : p.seats.id) s = 0;
        memset(p.call, 0, sizeof(p.call)), memset(p.copy, 0, sizeof(p.copy));
        for (int k = 1; k <= kPsPcs; ++k) p.friends[k] = k != i;
        for (int seat = 1; seat <= pcs && seat <= kSteamSeats; ++seat)
            if (seat != i) p.wire.seat[seat].id = kPsIds + static_cast<uint64_t>(seat);
    }
}
static LONG PsBad() {
    const PsFaults& b = g_ps.bad;
    const LONG all = b.wrong_self + b.wrong_who + b.twice + b.late_lock + b.not_built + b.too_big + b.wrong_thread + b.wrong_call + b.listens_twice;
    if (all) printf("      (pretend Steam: wrong interface %ld, wrong identity %ld, released twice %ld, 104 set after a message %ld, not built %ld, too big %ld, wrong thread %ld, wrong answer %ld, listens wrongly %ld)\n", b.wrong_self, b.wrong_who, b.twice, b.late_lock, b.not_built, b.too_big, b.wrong_thread, b.wrong_call, b.listens_twice);
    return all;
}
