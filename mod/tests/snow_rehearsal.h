static int g_stamp_calls = 0;
static BYTE* g_stamp_self = nullptr;
static float g_stamp_t = 0;
static uint64_t FakeStampStart(BYTE* self, float t) { return ++g_stamp_calls, g_stamp_self = self, g_stamp_t = t, 5; }
static void Flip(BYTE* img, uint32_t at) {
    DWORD was;
    VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &was);
    img[at] ^= 1;
    VirtualProtect(img + at, 1, was, &was);
}
static void PutList(BYTE* holder, size_t at, std::initializer_list<BYTE*> items, BYTE** store) {
    int i = 0;
    for (BYTE* x : items) store[i++] = x;
    Put32(holder, at, static_cast<uint32_t>(items.size())), Put32(holder, at + 4, static_cast<uint32_t>(items.size()));
    Put(holder, at + 8, reinterpret_cast<uint64_t>(store));
}

static void SnowRehearsal(BYTE* img) {
    Snow& w = g_snow;
    using Start = uint64_t (*)(BYTE*, float);
    Check(!w.dead && Rd<const void*>(img, kStampVtable + 0x28) == reinterpret_cast<const void*>(&StampHook) &&
              Rd<const void*>(img, kPressVtable + 0x28) == reinterpret_cast<const void*>(&PressHook) && w.original[0] == reinterpret_cast<uint64_t>(img + kStampStart) &&
              w.original[1] == reinterpret_cast<uint64_t>(img + kPressStart),
          "snow: both stamp starts in the game's tables go through the count, and the way back to the game's own is kept");
    CloseSnow();
    const bool closed = Rd<BYTE*>(img, kStampVtable + 0x28) == img + kStampStart && Rd<BYTE*>(img, kPressVtable + 0x28) == img + kPressStart;
    bool caught = true;
    for (uint32_t at : {kStampStart + 3, 0x1DD9FB4u + 3, 0x1DD9FBBu + 2, kPressStart + 8, 0x453CD9u + 3}) {
        Flip(img, at);
        InterlockedExchange(&w.dead, 0), CheckSnow();
        caught = caught && w.dead && !g_files.dead && !g_placer.dead && !g_load.dead;
        Flip(img, at);
    }
    InterlockedExchange(&w.dead, 0), CheckSnow();
    Check(closed && caught && !w.dead, "snow: closed, the game's own starts are back; one different byte switches only the snow count off");
    OpenSnow();
    Check(Rd<const void*>(img, kStampVtable + 0x28) == reinterpret_cast<const void*>(&StampHook) && Rd<const void*>(img, kPressVtable + 0x28) == reinterpret_cast<const void*>(&PressHook),
          "snow: ...and opened again");

    alignas(16) static BYTE sam[0x100], him[0x100], comp[0x40], art[0x40], other[8][0x10];
    static BYTE* comps[1];
    void* const was_sam = g_echo.sam_entity;
    BYTE* const was_him = g_body.entity;
    comps[0] = comp;
    Put32(sam, 0xA0, 1), Put(sam, 0xA8, reinterpret_cast<uint64_t>(comps));
    for (int i = 0; i < 8; ++i) Put(other[i], 0, reinterpret_cast<uint64_t>(img + 0x111110 + 0x10 * i));
    g_echo.sam_entity = sam, g_body.entity = him;
    alignas(16) static BYTE res[0x40], eff[0x40], tr[0x40], odd_res[0x40], inst[0x60];
    Put(res, 0, reinterpret_cast<uint64_t>(img + kStampResVtable)), Put(res, 0x38, reinterpret_cast<uint64_t>(eff));
    Put(eff, 0, reinterpret_cast<uint64_t>(img + kStampEffectVtable)), Put(eff, 0x20, reinterpret_cast<uint64_t>(tr));
    Put(tr, 0, reinterpret_cast<uint64_t>(img + kTargetsVtable)), Put32(tr, 0x20, kTargetSnow | kTargetTar);
    Put(odd_res, 0, reinterpret_cast<uint64_t>(img + 0x111100));
    const uint64_t originals[2] = {w.original[0], w.original[1]};
    w.original[0] = w.original[1] = reinterpret_cast<uint64_t>(&FakeStampStart);
    const Start stamp = Rd<Start>(img, kStampVtable + 0x28), press = Rd<Start>(img, kPressVtable + 0x28);
    auto by = [&](BYTE* owner, BYTE* r, Start s) { Put(inst, 0x38, reinterpret_cast<uint64_t>(r)), Put(inst, 0x40, reinterpret_cast<uint64_t>(owner)); return s(inst, 0.25f); };
    const uint64_t back = by(sam, res, stamp);
    Check(back == 5 && g_stamp_calls == 1 && g_stamp_self == inst && g_stamp_t == 0.25f, "snow: the game's own start runs with the same stamp and time, and its answer comes back");
    Check(w.n[0][0] == 1 && w.snow[0] == 1 && w.tar[0] == 1 && w.flags == static_cast<LONG>(kTargetSnow | kTargetTar), "snow: a stamp Sam starts is counted with what it presses");
    by(comp, res, stamp);
    Check(w.n[0][0] == 2, "snow: ...also when one of Sam's components starts it");
    by(him, res, stamp);
    Check(w.n[0][1] == 1 && w.snow[1] == 1, "snow: a stamp he starts is counted as his");
    by(other[0], res, stamp), by(other[0], res, stamp);
    Check(w.n[0][2] == 2 && w.owner_type[0] == 0x111110 && w.owner_n[0] == 2, "snow: someone else's stamp is counted, with what they are");
    for (int i = 1; i < 8; ++i) by(other[i], res, stamp);
    Check(w.owner_n[kOwners - 1] == 1 && w.more_owners == 2, "snow: six kinds of someone else are kept, the rest only counted");
    by(sam, odd_res, stamp);
    Check(w.n[0][0] == 3 && w.unread == 1 && w.snow[0] == 2, "snow: a stamp whose targets cannot be read is counted without them");
    by(sam, odd_res, press);
    Check(w.n[1][0] == 1 && w.n[0][0] == 3 && w.unread == 1, "snow: a position start is counted apart");
    const int calls = g_stamp_calls;
    by(reinterpret_cast<BYTE*>(0x10), res, stamp);
    Check(w.dead && !g_files.dead && !g_load.dead && g_stamp_calls == calls + 1, "snow: a fault switches only the count off; the game's start still runs");
    by(sam, res, stamp);
    Check(w.n[0][0] == 3 && g_stamp_calls == calls + 2, "snow: ...and nothing more is counted");
    InterlockedExchange(&w.dead, 0);

    TidyIds(true);
    alignas(16) static BYTE part[5][0x100], t_snow[0x30], t_tar[0x30], t_both[0x30], junk[0x40], model[0x80], look[0x80], main_m[0x60], cover_m[0x60], cover[0x40];
    alignas(16) static BYTE bad_look[0x80];
    static BYTE* lists[8][4];
    for (int i = 0; i < 5; ++i) memset(part[i], 0, 0x100), Put(part[i], 0, reinterpret_cast<uint64_t>(img + kModelPartVtable));
    Put(t_snow, 0, reinterpret_cast<uint64_t>(img + kTargetsVtable)), Put32(t_snow, 0x20, kTargetSnow);
    Put(t_tar, 0, reinterpret_cast<uint64_t>(img + kTargetsVtable)), Put32(t_tar, 0x20, kTargetTar);
    Put(t_both, 0, reinterpret_cast<uint64_t>(img + kTargetsVtable)), Put32(t_both, 0x20, kTargetSnow | kTargetTar);
    Put(junk, 0, reinterpret_cast<uint64_t>(img + 0x111100));
    Put(part[0], 0x68, reinterpret_cast<uint64_t>(t_snow));
    Put(part[2], 0x68, reinterpret_cast<uint64_t>(t_tar)), PutList(part[2], 0x80, {part[3], part[0]}, lists[0]);
    Put(part[3], 0x68, reinterpret_cast<uint64_t>(t_snow));
    Put(part[4], 0x68, reinterpret_cast<uint64_t>(t_both));
    Put(main_m, 0, reinterpret_cast<uint64_t>(img + kArtModelVtable)), PutList(main_m, 0x20, {part[0], part[1]}, lists[1]), PutList(main_m, 0x38, {part[2]}, lists[2]);
    Put(cover_m, 0, reinterpret_cast<uint64_t>(img + kArtModelVtable)), PutList(cover_m, 0x20, {part[4]}, lists[3]);
    Put(cover, 0, reinterpret_cast<uint64_t>(img + kCoverSettingVtable)), Put(cover, 0x28, reinterpret_cast<uint64_t>(cover_m));
    Put(look, 0, reinterpret_cast<uint64_t>(img + kArtPartsResourceVtable)), Put(look, 0x10, 0x5E0A1), Put(look, 0x20, reinterpret_cast<uint64_t>(main_m));
    PutList(look, 0x28, {cover}, lists[4]), Put(look, 0x40, reinterpret_cast<uint64_t>(junk));
    Put(model, 0, reinterpret_cast<uint64_t>(img + kModelResourceVtable)), Put(model, 0x10, 0x5E0A2), PutList(model, 0x28, {part[4], junk}, lists[5]);
    Put(art, 0, reinterpret_cast<uint64_t>(img + kArtPartsComponentVtable)), Put(art, 0x30, reinterpret_cast<uint64_t>(look));
    Put(sam, 0xD8, reinterpret_cast<uint64_t>(art)), Put(him, 0xD8, reinterpret_cast<uint64_t>(art));
    Name(look), Name(model);
    w.frames = 0, w.censuses = 0;
    SnowStep(false, sam);
    Check(w.censuses == 0 && w.frames == 0, "snow: nothing is read while the world is not calm");
    SnowStep(true, sam);
    Check(w.censuses == 1 && w.all.looks == 2 && w.all.parts == 5 && w.all.snow == 3 && w.all.tar == 2 && w.all.flags == (kTargetSnow | kTargetTar) && w.all.odd == 1,
          "snow: the held looks' parts are counted once each, with their children and covers, by what they press");
    Check(w.sam.looks == 1 && w.sam.parts == 5 && w.sam.snow == 3 && w.sam.tar == 2 && w.same_look == 1, "snow: Sam's body look is counted alone; his look is the same");
    for (int i = 0; i < kCensusEvery - 1; ++i) SnowStep(true, sam);
    const int once = w.censuses;
    SnowStep(true, sam);
    Check(once == 1 && w.censuses == 2, "snow: the parts are read again every 600 calm frames");
    Put(him, 0xD8, 0), w.frames = 0;
    SnowStep(true, sam);
    const int other_look = w.same_look;
    g_body.entity = nullptr, w.frames = 0;
    SnowStep(true, sam);
    Check(other_look == 0 && w.same_look == -1, "snow: another look on him, or no him, is said so");
    memcpy(bad_look, look, 0x80), Put(bad_look, 0x10, 0x5E0A3), Put(bad_look, 0x20, 0x20);
    Name(bad_look), w.frames = 0;
    const int before = w.censuses;
    SnowStep(true, sam);
    by(sam, res, stamp);
    Check(w.parts_dead && w.censuses == before && !w.dead && w.n[0][0] == 4, "snow: a fault while reading parts switches only that off; stamps are still counted");

    InterlockedExchange(&w.parts_dead, 0);
    TidyIds(true);
    w.original[0] = originals[0], w.original[1] = originals[1];
    g_echo.sam_entity = was_sam, g_body.entity = was_him;
}
