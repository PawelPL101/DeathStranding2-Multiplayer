#pragma once

static BYTE g_el_sam[0x340], g_el_him[0x340], g_el_bandit[0x340], g_el_part[0x270], g_el_brain_part[0xA0], *g_el_body = nullptr;
static void* ElFind(BYTE* parts, const void* type) {
    const auto t = static_cast<uint32_t>(static_cast<const BYTE*>(type) - g_echo.base);
    return parts == g_el_sam + 0xA0 && t == kTypeHumanoidPart ? g_el_part : parts == g_el_bandit + 0xA0 && t == kTypeIndividualPart ? g_el_brain_part : nullptr;
}
static uint32_t ElTable(const char* name) {
    for (uint32_t at = 0x3100000; at < 0x3480000; at += 8) {
        const BYTE* f = Rd<const BYTE*>(g_echo.base, at);
        if (f <= g_echo.base || f >= g_echo.base + 0x2AC0000 || !(f[0] == 0x48 && f[1] == 0x8D && f[2] == 0x05 && f[7] == 0xC3)) continue;
        const BYTE* type = f + 7 + Rd<int>(f, 3);
        if (type > g_echo.base + 0x3B00000 && type < g_echo.base + 0x6100000 && KindOf(type) == kClass && !strcmp(NameOf(type), name)) return at;
    }
    return 0;
}
static size_t ElRead(char* text, size_t room) {
    wchar_t path[MAX_PATH * 2];
    GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    wcscpy_s(wcsrchr(path, L'\\') + 1, 40, L"ds2coop\\enemies.txt");
    FILE* f = nullptr;
    const size_t n = !_wfopen_s(&f, path, L"r") && f ? fread(text, 1, room - 1, f) : 0;
    if (f) fclose(f), DeleteFileW(path);
    return text[n] = 0, n;
}
static void EnemyRehearsal(BYTE* img) {
    PrepareEnemyLook();
    bool on = g_enemy_look.on, off = true;
    for (uint32_t at : {0x4F959Au, 0x7F13D3u, 0x4F09D6u}) {
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old), img[at] ^= 1;
        PrepareEnemyLook(), off = off && !g_enemy_look.on;
        img[at] ^= 1, VirtualProtect(img + at, 1, old, &old);
    }
    PrepareEnemyLook();
    Check(on && off && g_enemy_look.on, "enemies: the game's code is as it was read; one byte that differs, and nothing is looked at");

    static BYTE world[0x100], rules[0x178], list[0x30], memory[0x60], mark[0xC8], sight[0x58], own[0x38], brain[0x98], feel[0x38], sense[0x28];
    static const BYTE* memories[1] = {memory};
    static const BYTE owners[2] = {47, 0};
    const auto make = [&](BYTE* o, size_t n, const char* type) {
        const uint32_t at = ElTable(type);
        memset(o, 0, n), Put(o, 0, reinterpret_cast<uint64_t>(img + at));
        return at != 0;
    };
    const bool made = make(rules, sizeof(rules), "AIManagerResourceGame") && make(list, sizeof(list), "DSKnowledgeDefinitionListResource") && make(memory, sizeof(memory), "DSKnowledgeDecoyVisualDefinition") &&
                      make(sight, sizeof(sight), "AIVisualStimulusResource") && make(brain, sizeof(brain), "DSAIIndividualResource") && make(feel, sizeof(feel), "AIPerceptionResource") &&
                      make(sense, sizeof(sense), "DSAISensingModuleResource");
    Check(made, "enemies: the game's own tables of all seven types are found");
    const auto fill = [](BYTE* o, int at, const void* what, int n) { memcpy(o + at, &n, 4), memcpy(o + at + 4, &n, 4), Put(o, static_cast<uint32_t>(at) + 8, reinterpret_cast<uint64_t>(what)); };
    fill(list, 0x20, memories, 1), fill(memory, 0x30, owners, 2), memory[0x20] = 7;
    Put(rules, 0x130, reinterpret_cast<uint64_t>(list)), Put(world, 0x68, reinterpret_cast<uint64_t>(rules));
    const float size = 0.75f;
    memcpy(sight + 0x40, &size, 4);
    Put(mark, 8, reinterpret_cast<uint64_t>(sight)), Put(mark, 0x98, 0x00000A0000000007), Put(g_el_part, 0x148, reinterpret_cast<uint64_t>(mark));
    Put(g_el_sam, 0x320, 0x00000A0000000007), Put(g_el_him, 0x320, 0x1800000000000009), Put(g_el_bandit, 0x320, 0x0100000000000011);
    PutD(g_el_sam, 0xE8, 1000), PutD(g_el_sam, 0xF0, 50);
    Put(g_el_brain_part, 0x30, reinterpret_cast<uint64_t>(own)), Put(own, 0x28, reinterpret_cast<uint64_t>(brain)), Put(brain, 0x40, reinterpret_cast<uint64_t>(feel)), Put(brain, 0x78, reinterpret_cast<uint64_t>(sense));

    BYTE find[14], of_id[14];
    BYTE* const kept = Global(kStimuli);
    memcpy(find, img + kFindComponent, 14), memcpy(of_id, img + kEntityOfId, 14);
    StandIn(kFindComponent, reinterpret_cast<const void*>(&ElFind)), StandIn(kEntityOfId, reinterpret_cast<const void*>(+[](void*, const uint64_t* id) { return *id == 0x0100000000000011 ? g_el_body : nullptr; }));
    wchar_t dir[MAX_PATH * 2];
    GetModuleFileNameW(nullptr, dir, ARRAYSIZE(dir)), wcscpy_s(wcsrchr(dir, L'\\') + 1, 40, L"ds2coop");
    const bool new_dir = CreateDirectoryW(dir, nullptr) != 0;
    static char text[200000];
    ElRead(text, sizeof(text));
    static Person people[kPeople];
    memcpy(people, g_people.mine, sizeof(people)), memset(g_people.mine, 0, sizeof(g_people.mine));

    static EnemyLook e;
    e = {};
    SetGlobal(kStimuli, nullptr), EnemyLookStep(e, g_el_sam, nullptr);
    const bool waits = !e.rules && !ElRead(text, sizeof(text));
    SetGlobal(kStimuli, world), EnemyLookStep(e, g_el_sam, nullptr);
    ElRead(text, sizeof(text));
    const auto has = [&](const char* what) { return strstr(text, what) != nullptr; };
    const bool all = has("Sam: owner type 0") && has("Sam's sight mark: owner type 0") && has("AIVisualStimulusResource") && has("= 0.75") && has("DefinitionList: 1 of") && has("DSKnowledgeDecoyVisualDefinition") && has("= 47 (EDSContentType)");
    if (!all) printf("%.2500s\n", text);
    Check(waits && e.rules && all && !e.cut, "enemies: once the game's rules are there, the memories with their owner types and Sam's own mark are written, one time");

    Person& p = g_people.mine[3];
    p.id = 0x0100000000000011, p.state = 2, p.here = true, p.kind = 1 | 6 << 8, p.at[0] = 1070, p.at[1] = 50;
    EnemyLookStep(e, g_el_sam, g_el_him);
    p.at[0] = 1040, EnemyLookStep(e, g_el_sam, g_el_him);
    const bool not_yet = e.him && !e.bandit && !ElRead(text, sizeof(text));
    g_el_body = g_el_bandit, p.kind = 33, EnemyLookStep(e, g_el_sam, g_el_him);
    const bool not_him = !e.bandit;
    p.kind = 1 | 6 << 8, EnemyLookStep(e, g_el_sam, g_el_him), ElRead(text, sizeof(text));
    const bool senses = e.bandit && has("a bandit: owner type 1") && has("brain: DSAIIndividualResource") && has("perception: AIPerceptionResource") && has("sensing: DSAISensingModuleResource");
    if (!senses) printf("%.2500s\n", text);
    EnemyLookStep(e, g_el_sam, g_el_him);
    Check(not_yet && not_him && senses && !ElRead(text, sizeof(text)), "enemies: the first bandit within 60 m is described once; nobody else, and nobody who is not there");

    memcpy(g_people.mine, people, sizeof(people));
    PutBack(img + kFindComponent, find, 14), PutBack(img + kEntityOfId, of_id, 14), SetGlobal(kStimuli, kept);
    if (new_dir) RemoveDirectoryW(dir);
    g_enemy_look = {}, PrepareEnemyLook();
}
