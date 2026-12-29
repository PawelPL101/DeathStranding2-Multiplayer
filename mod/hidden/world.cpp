// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#include "world.hpp"

namespace st2 {
World g_world;
}
namespace st2::game {

bind::Var<u8*> GameModule{"platform", "g_GameModule"};
bind::Var<u8*> RenderConfig{"title", "g_RenderConfig"};
bind::Var<u8*> GameState{"platform", "g_DSGameState"};
namespace {
bind::Fn<bool(u8* game)> IsLoadBusyAny{"platform", "IsLoadBusyAny"};
bind::Fn<u16(u8* game)> GetCurrentArea{"platform", "GetCurrentArea"};
bind::Fn<u8*(int index)> GetLocalPlayer{"platform", "GetLocalPlayer"};
u64 g_ready_since = 0;
}

const char* const kBitNames[128] = {
    "TerminalOperation", nullptr, "PauseMenu", "PrivateRoom", nullptr, nullptr, "Cutscene", nullptr, nullptr, nullptr, "KnotSpace", nullptr, "Result", "FastTravel", "GameOver", nullptr,
    nullptr, nullptr, nullptr, nullptr, "InGameCutscene", nullptr, nullptr, nullptr, "Loading", nullptr, nullptr, nullptr, "b28", nullptr, "SystemPause", "AreaChanging",
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "WaitCloseLoadingScreen", "PlayerDied", "PlayerFainted", nullptr, nullptr, nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr, "WaitOnTitle", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "PhotoMode"};

int StateId() {
    if (!GameModule || !*GameModule) return 0;
    void* s = At<void*>(*GameModule, 0x490);
    if (!s) return 0;
    return (*reinterpret_cast<int (***)(void*)>(s))[1](s);
}
bool LoadBusy() { return GameModule && *GameModule && IsLoadBusyAny && IsLoadBusyAny(*GameModule); }
bool SaveEntryOpen() { return GameModule && *GameModule && (At<u32>(*GameModule, 0x340) != 0 || At<u32>(*GameModule, 0x298 + 0xC0) != 0); }

void Observe() {
    World w = g_world;
    w.changed = false;
    u8* gm = GameModule ? *GameModule : nullptr;
    u8* gs = GameState ? *GameState : nullptr;
    w.bits[0] = gs ? At<u64>(gs, 0x160) : 0;
    w.bits[1] = gs ? At<u64>(gs, 0x168) : 0;
    w.player = nullptr;
    w.entity = nullptr;
    const int state = gm ? StateId() : 0;
    const bool busy = LoadBusy();
    if (gm && GetCurrentArea) w.area = GetCurrentArea(gm);
    if (state >= 4 && GetLocalPlayer) {
        w.player = GetLocalPlayer(0);
        if (w.player) w.entity = At<u8*>(w.player, 0x48);
        if (w.entity) for (int i = 0; i < 3; ++i) w.pos[i] = At<double>(w.entity, 0xE8 + i * 8u);
    }
    const bool dark = RenderConfig && *RenderConfig && At<u8>(*RenderConfig, 0xAA9);
    const bool loading = dark || state != 5 || busy || w.bit(24) || w.bit(28) || w.bit(31) || w.bit(40);
    const bool ready = !loading && !w.bit(67) && w.entity;
    if (!ready) g_ready_since = 0;
    else if (!g_ready_since) g_ready_since = NowMs();
    const bool in = ready && NowMs() - g_ready_since > 700;
    w.phase = !gm ? Phase::boot : w.bit(67) ? Phase::title : loading || !in ? (state == 0 ? Phase::boot : Phase::loading)
              : w.bit(14) || w.bit(41) ? Phase::dead : w.bit(6) || w.bit(20) ? Phase::cutscene
              : w.bit(10) ? Phase::dead
              : w.bit(3) ? Phase::room : Phase::world;
    if (in != g_world.in || (in && w.area != g_world.area)) {
        w.changed = true;
        if (in) ++w.serial;
        Log("world: %s, area %u, state %d, at %.1f %.1f %.1f", in ? "in" : "out", w.area, state, w.pos[0], w.pos[1], w.pos[2]);
    }
    if (w.phase != g_world.phase) Log("phase %s -> %s", kPhaseNames[static_cast<int>(g_world.phase)], kPhaseNames[static_cast<int>(w.phase)]);
    w.in = in;
    g_world = w;
}

}
