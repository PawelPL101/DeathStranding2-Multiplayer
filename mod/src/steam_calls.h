#pragma once

namespace ds2coop {

constexpr bool kSteamOnline = true;
inline bool g_steam_online = kSteamOnline;

struct SteamCalls {
    void* (*friends)();
    void* (*lobbies)();
    void* (*messages)();
    void* (*relay)();
    void* (*user)();
    void* (*utils)();
    int (*FriendCount)(void*, int flags);
    uint64_t (*FriendAt)(void*, int index, int flags);
    bool (*FriendPlays)(void*, uint64_t who, void* game24);
    bool (*IsFriend)(void*, uint64_t who, int flags);
    void (*InviteWindow)(void*, uint64_t lobby);
    bool (*InviteToGame)(void*, uint64_t who, const char* text);
    const char* (*FriendName)(void*, uint64_t who);
    int (*FriendState)(void*, uint64_t who);
    uint64_t (*CreateLobby)(void*, int kind, int most);
    uint64_t (*JoinLobby)(void*, uint64_t lobby);
    void (*LeaveLobby)(void*, uint64_t lobby);
    bool (*InviteToLobby)(void*, uint64_t lobby, uint64_t who);
    int (*MemberCount)(void*, uint64_t lobby);
    uint64_t (*MemberAt)(void*, uint64_t lobby, int index);
    const char* (*LobbyData)(void*, uint64_t lobby, const char* key);
    bool (*SetLobbyData)(void*, uint64_t lobby, const char* key, const char* value);
    bool (*AskLobbyData)(void*, uint64_t lobby);
    bool (*SetJoinable)(void*, uint64_t lobby, bool on);
    uint64_t (*LobbyOwner)(void*, uint64_t lobby);
    uint64_t (*AskList)(void*);
    void (*WantText)(void*, const char* key, const char* value, int how);
    void (*WantFar)(void*, int how);
    void (*WantMost)(void*, int count);
    uint64_t (*ListAt)(void*, int index);
    const char* (*MemberData)(void*, uint64_t lobby, uint64_t who, const char* key);
    void (*SetMemberData)(void*, uint64_t lobby, const char* key, const char* value);
    int (*Send)(void*, const void* who, const void* data, uint32_t bytes, int flags, int channel);
    int (*Receive)(void*, int channel, void** out, int most);
    bool (*Accept)(void*, const void* who);
    bool (*CloseSession)(void*, const void* who);
    int (*SessionInfo)(void*, const void* who, void* info, void* quick);
    void (*Release)(void* message);
    int (*RelayStatus)(void*, void* details);
    void (*StartRelay)(void*);
    bool (*SetNumber)(void*, int which, int value);
    int (*GetSetting)(void*, int which, int scope, intptr_t object, int* type, void* out, size_t* bytes);
    uint32_t (*AppId)(void*);
    bool (*CallDone)(void*, uint64_t call, bool* failed);
    bool (*CallResult)(void*, uint64_t call, void* out, int bytes, int number, bool* failed);
    bool (*OverlayOn)(void*);
    bool (*LoggedOn)(void*);
    uint64_t (*MyId)(void*);
    void (*Listen)(void* listener, int number);
};
constexpr int kSteamGives = -1, kSteamReleases = -2, kSteamListens = -3;
struct SteamNamed {
    const char* name;
    size_t at;
    int slot;
};
#define DS2COOP_STEAM(name, to, slot) {"SteamAPI_" name, offsetof(SteamCalls, to), slot}
constexpr SteamNamed kSteamNames[] = {
    DS2COOP_STEAM("SteamFriends_v017", friends, kSteamGives),
    DS2COOP_STEAM("SteamMatchmaking_v009", lobbies, kSteamGives),
    DS2COOP_STEAM("SteamNetworkingMessages_SteamAPI_v002", messages, kSteamGives),
    DS2COOP_STEAM("SteamNetworkingUtils_SteamAPI_v004", relay, kSteamGives),
    DS2COOP_STEAM("SteamUser_v023", user, kSteamGives),
    DS2COOP_STEAM("SteamUtils_v010", utils, kSteamGives),
    DS2COOP_STEAM("ISteamFriends_GetFriendCount", FriendCount, 3),
    DS2COOP_STEAM("ISteamFriends_GetFriendByIndex", FriendAt, 4),
    DS2COOP_STEAM("ISteamFriends_GetFriendGamePlayed", FriendPlays, 8),
    DS2COOP_STEAM("ISteamFriends_HasFriend", IsFriend, 17),
    DS2COOP_STEAM("ISteamFriends_ActivateGameOverlayInviteDialog", InviteWindow, 33),
    DS2COOP_STEAM("ISteamFriends_InviteUserToGame", InviteToGame, 49),
    DS2COOP_STEAM("ISteamFriends_GetFriendPersonaName", FriendName, 7),
    DS2COOP_STEAM("ISteamFriends_GetFriendPersonaState", FriendState, 6),
    DS2COOP_STEAM("ISteamMatchmaking_CreateLobby", CreateLobby, 13),
    DS2COOP_STEAM("ISteamMatchmaking_JoinLobby", JoinLobby, 14),
    DS2COOP_STEAM("ISteamMatchmaking_LeaveLobby", LeaveLobby, 15),
    DS2COOP_STEAM("ISteamMatchmaking_InviteUserToLobby", InviteToLobby, 16),
    DS2COOP_STEAM("ISteamMatchmaking_GetNumLobbyMembers", MemberCount, 17),
    DS2COOP_STEAM("ISteamMatchmaking_GetLobbyMemberByIndex", MemberAt, 18),
    DS2COOP_STEAM("ISteamMatchmaking_GetLobbyData", LobbyData, 19),
    DS2COOP_STEAM("ISteamMatchmaking_SetLobbyData", SetLobbyData, 20),
    DS2COOP_STEAM("ISteamMatchmaking_RequestLobbyData", AskLobbyData, 28),
    DS2COOP_STEAM("ISteamMatchmaking_SetLobbyJoinable", SetJoinable, 34),
    DS2COOP_STEAM("ISteamMatchmaking_GetLobbyOwner", LobbyOwner, 35),
    DS2COOP_STEAM("ISteamMatchmaking_RequestLobbyList", AskList, 4),
    DS2COOP_STEAM("ISteamMatchmaking_AddRequestLobbyListStringFilter", WantText, 5),
    DS2COOP_STEAM("ISteamMatchmaking_AddRequestLobbyListDistanceFilter", WantFar, 9),
    DS2COOP_STEAM("ISteamMatchmaking_AddRequestLobbyListResultCountFilter", WantMost, 10),
    DS2COOP_STEAM("ISteamMatchmaking_GetLobbyByIndex", ListAt, 12),
    DS2COOP_STEAM("ISteamMatchmaking_GetLobbyMemberData", MemberData, 24),
    DS2COOP_STEAM("ISteamMatchmaking_SetLobbyMemberData", SetMemberData, 25),
    DS2COOP_STEAM("ISteamNetworkingMessages_SendMessageToUser", Send, 0),
    DS2COOP_STEAM("ISteamNetworkingMessages_ReceiveMessagesOnChannel", Receive, 1),
    DS2COOP_STEAM("ISteamNetworkingMessages_AcceptSessionWithUser", Accept, 2),
    DS2COOP_STEAM("ISteamNetworkingMessages_CloseSessionWithUser", CloseSession, 3),
    DS2COOP_STEAM("ISteamNetworkingMessages_GetSessionConnectionInfo", SessionInfo, 5),
    DS2COOP_STEAM("SteamNetworkingMessage_t_Release", Release, kSteamReleases),
    DS2COOP_STEAM("ISteamNetworkingUtils_GetRelayNetworkStatus", RelayStatus, 1),
    DS2COOP_STEAM("ISteamNetworkingUtils_InitRelayNetworkAccess", StartRelay, 7),
    DS2COOP_STEAM("ISteamNetworkingUtils_SetGlobalConfigValueInt32", SetNumber, 16),
    DS2COOP_STEAM("ISteamNetworkingUtils_GetConfigValue", GetSetting, 17),
    DS2COOP_STEAM("ISteamUtils_GetAppID", AppId, 9),
    DS2COOP_STEAM("ISteamUtils_IsAPICallCompleted", CallDone, 11),
    DS2COOP_STEAM("ISteamUtils_GetAPICallResult", CallResult, 13),
    DS2COOP_STEAM("ISteamUtils_IsOverlayEnabled", OverlayOn, 17),
    DS2COOP_STEAM("ISteamUser_BLoggedOn", LoggedOn, 1),
    DS2COOP_STEAM("ISteamUser_GetSteamID", MyId, 2),
    DS2COOP_STEAM("RegisterCallback", Listen, kSteamListens),
};
#undef DS2COOP_STEAM
constexpr int kSteamCount = static_cast<int>(ARRAYSIZE(kSteamNames));
static_assert(sizeof(SteamCalls) == kSteamCount * sizeof(void*), "every function has its name");

using SteamFind = void* (*)(const char* name, void* with);
inline const char* LoadSteamCalls(SteamCalls* to, SteamFind find, void* with) {
    SteamCalls got = {};
    *to = got;
    for (const SteamNamed& n : kSteamNames) {
        void* const f = find(n.name, with);
        if (!f) return n.name;
        memcpy(reinterpret_cast<BYTE*>(&got) + n.at, &f, sizeof(f));
    }
    *to = got;
    return nullptr;
}

constexpr uint32_t kGameSteam = 0xA1BB5D8, kGameSteamTable = 0x3221200;
struct SteamUp { bool up; int why; };
inline bool SteamBytesFit(const BYTE* base) {
    static const BYTE kept[] = {0x48, 0x89, 0x05, 0xF2, 0x67, 0x4D, 0x09}, set[] = {0xC6, 0x87, 0x4C, 0x01, 0x00, 0x00, 0x01};
    return !memcmp(base + 0xCE4DDF, kept, sizeof(kept)) && !memcmp(base + 0xD0411E, set, sizeof(set));
}
inline SteamUp GameSteamUp() {
    if (!g_echo.base || !SteamBytesFit(g_echo.base)) return {false, -1};
    const BYTE* const s = Global(kGameSteam);
    if (!s || Rd<const BYTE*>(s, 0) != g_echo.base + kGameSteamTable) return {false, 0};
    return {s[0x14C] == 1, Rd<int>(s, 0x148)};
}
inline void* SteamFromGame(const char* name, void* lib) { return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(lib), name)); }

struct Steam {
    SteamCalls f = {};
    bool ready = false;
    bool up = false;
    bool overlay = false, logged_on = false, own_number = false;
    const char* missing = nullptr;
    int why = 0;
    int64_t asked = 0;
    volatile LONG dead = 0;
};
inline Steam g_steam;
constexpr uint32_t kGameNumber = 3280350;

template <class F> inline bool SteamCall(F f) {
    Guarded(&g_steam.dead, "Steam", f);
    return !g_steam.dead;
}
inline void LookForSteam(Steam& s, int64_t now, SteamFind find, void* with, const SteamUp& up) {
    if (s.up || s.missing || s.dead || (s.asked && now - s.asked < kSecond)) return;
    s.asked = now, s.why = up.why;
    if (!up.up) return;
    SteamCall([&] {
        if (!s.ready) {
            s.missing = LoadSteamCalls(&s.f, find, with);
            if (s.missing) return Event("steam: OFF: the game's Steam file has no %s. No playing online", s.missing);
            s.ready = true;
        }
        void *const utils = s.f.utils(), *const user = s.f.user();
        if (!utils || !user || !s.f.messages() || !s.f.relay() || !s.f.friends() || !s.f.lobbies()) return;
        s.overlay = s.f.OverlayOn(utils), s.logged_on = s.f.LoggedOn(user), s.own_number = s.f.AppId(utils) == kGameNumber, s.up = true;
        Event("steam: up, %d functions found, overlay %s, %s%s", kSteamCount, s.overlay ? "on" : "off", s.logged_on ? "logged on" : "NOT logged on", s.own_number ? "" : ", NOT under the game's own number");
    });
}

}
