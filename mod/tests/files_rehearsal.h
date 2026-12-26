#include <initializer_list>

alignas(16) static BYTE g_fsys[0x1502A0], g_fgraph[0x100], g_froots[96][16];
static BYTE g_ftab[6000 * 0x21];
alignas(16) static BYTE g_fdata[96][0x50], g_fgi[96][0x40];
static BYTE* g_flist[96][4];
static uint32_t g_fneeds[96][4];
alignas(16) static BYTE g_fthing[40][0x40];
static int g_nfdata = 0, g_nroots = 0;

static void Put32(void* p, size_t off, uint32_t v) { memcpy(static_cast<BYTE*>(p) + off, &v, 4); }
static BYTE* FThing(int i) {
    BYTE* t = g_fthing[i];
    memset(t, 0, 0x40);
    Put(t, 0, reinterpret_cast<uint64_t>(g_img + 0x1234590)), Put(t, 8, 1), Put(t, 0x10, 0xF11E0000u + i), Put(t, 0x18, 3);
    return t;
}
static BYTE* FFile(uint32_t f, std::initializer_list<BYTE*> objs, bool loaded, int root, int64_t size, std::initializer_list<uint32_t> needs = {}, bool to_the_end = false) {
    const int k = g_nfdata++;
    BYTE* const data = g_fdata[k];
    memset(data, 0, 0x50);
    Put32(data, 0, f), Put32(data, 4, static_cast<uint32_t>(objs.size())), memcpy(data + 8, &size, 8);
    Put32(data, 0x18, static_cast<uint32_t>(g_nroots)), Put32(data, 0x1C, 0);
    if (root >= 0) memcpy(g_froots[g_nroots++], objs.begin()[root] + 0x10, 16), Put32(data, 0x1C, to_the_end ? 0x7FFFFFFFu : 1u);
    Put(g_fgraph, 0xF0, static_cast<uint64_t>(g_nroots));
    int i = 0;
    for (BYTE* o : objs) g_flist[k][i++] = o;
    BYTE* const gi = g_fgi[k];
    memset(gi, 0, 0x40);
    Put32(gi, 0x20, static_cast<uint32_t>(objs.size())), Put32(gi, 0x24, static_cast<uint32_t>(objs.size())), Put(gi, 0x28, reinterpret_cast<uint64_t>(g_flist[k]));
    BYTE* const e = g_ftab + static_cast<size_t>(f) * 0x21;
    Put(e, 0, reinterpret_cast<uint64_t>(data)), Put(e, 8, loaded ? reinterpret_cast<uint64_t>(gi) : 0);
    i = 0;
    for (uint32_t n : needs) g_fneeds[k][i++] = n;
    Put(e, 0x11, reinterpret_cast<uint64_t>(g_fneeds[k])), Put32(e, 0x19, static_cast<uint32_t>(needs.size()));
    return gi;
}
static BYTE* FRootFile(const Id& id) {
    for (int k = 0; k < g_nfdata; ++k) {
        const uint32_t first = Rd<uint32_t>(g_fdata[k], 0x18), n = Rd<uint32_t>(g_fdata[k], 0x1C);
        if (n && first < 96 && !memcmp(g_froots[first], &id, 16)) return g_fdata[k];
    }
    return nullptr;
}
static IdEntry EntryOf(const BYTE* t) {
    Grab(&g_ids.lock);
    IdEntry* s = IdSlot(IdOf(t));
    IdEntry copy = s && s->what ? *s : IdEntry{};
    Release(&g_ids.lock);
    return copy;
}
static Cover* CoverFor(const BYTE* t) { return EntryOf(t).cover ? CoverOf(EntryOf(t).cover - 1) : nullptr; }
static void FFrames(int n) {
    for (int i = 0; i < n; ++i) LStream(), LoadStep(true, nullptr), FilesStep(true);
}
static void FilesRehearsal(BYTE* img) {
    Placer& p = g_placer;
    Files& w = g_files;
    g_lroot_file = &FRootFile;
    Check(!w.dead && !p.dead, "files: the game's bytes for its file table, loaded files and roots are where we expect them");
    const uint32_t spots[] = {0x26F6A20 + 6, 0x26F8C00 + 21, 0x26F8924 + 9, 0x26F85D0 + 13, 0x26F6A65 + 5};
    bool caught = true;
    for (uint32_t at : spots) {
        DWORD was;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &was);
        img[at] ^= 1;
        InterlockedExchange(&w.dead, 0), InterlockedExchange(&p.dead, 0), CheckFiles();
        caught = caught && w.dead && p.dead && !g_load.dead;
        img[at] ^= 1;
        VirtualProtect(img + at, 1, was, &was);
    }
    InterlockedExchange(&w.dead, 0), InterlockedExchange(&p.dead, 0), CheckFiles();
    Check(caught && !w.dead && !p.dead, "files: one different byte switches only the file places off (the loader stays on)");

    TidyIds(true);
    g_load = Loader{}, g_placer = Placer{}, g_files = Files{};
    g_pass_work = 2500;
    Put(g_lm, 0, reinterpret_cast<uint64_t>(img + kManagerVtable)), Put(g_lm, 0x578, reinterpret_cast<uint64_t>(g_fsys));
    Put(g_fsys, 0, reinterpret_cast<uint64_t>(img + kSystemVtable)), Put(g_fsys, 0xC8, reinterpret_cast<uint64_t>(g_fgraph));
    Put(g_fgraph, 0, reinterpret_cast<uint64_t>(img + kGraphVtable)), Put(g_fgraph, 0xF8, reinterpret_cast<uint64_t>(g_froots));
    Put(g_fsys, kFileTable, reinterpret_cast<uint64_t>(g_ftab)), Put32(g_fsys, kFileCount, 6000);
    SetGlobal(kStreamingManager, g_lm);
    BYTE *const a0 = FThing(0), *const a1 = FThing(1), *const a2 = FThing(2), *const a3 = FThing(3);
    BYTE *const b0 = FThing(4), *const b1 = FThing(5), *const c0 = FThing(6), *const d0 = FThing(7), *const e0 = FThing(8);
    BYTE *const g0 = FThing(9), *const f7 = FThing(10), *const h0 = FThing(11), *const k0 = FThing(12), *const m0 = FThing(13), *const n0 = FThing(14);
    BYTE *const q0 = FThing(15), *const z = FThing(16), *const w0 = FThing(17), *const r0 = FThing(18);
    FFile(1, {a0, a1, a2, a3}, true, 0, 4 << 20);
    FFile(2, {b0, b1}, true, -1, 1 << 20);
    FFile(3, {c0}, true, 0, 5 << 20, {2});
    FFile(4, {d0}, true, 0, 1 << 20, {2});
    FFile(5, {e0}, false, 0, 1 << 19, {2});
    FFile(6, {g0}, true, -1, 1 << 20);
    FFile(7, {f7}, true, -1, 1 << 20, {6});
    FFile(8, {h0}, true, 0, 2 << 20, {7});
    FFile(9, {k0}, true, -1, 1 << 20);
    FFile(10, {m0}, true, -1, 1 << 20);
    FFile(11, {n0}, false, 0, 300ll << 20, {10});
    BYTE* const odd = FFile(12, {w0}, true, -1, 1 << 20);
    Put32(odd, 0x24, 2);
    FFile(13, {r0}, false, 0, 1 << 20);
    FFile(5000, {q0}, true, 0, 1 << 20, {}, true);
    LFileOf(a0, 2), LFileOf(d0, 1), LFileOf(h0, 1), LFileOf(q0, 1);
    LoadStep(true, nullptr);

    for (BYTE* t : {a1, a2, b1, g0, k0, m0, q0, z, w0}) Name(t);
    FilesStep(true);
    Check(p.running && p.steps >= 2500 && p.steps <= 2501 && p.next > 2450 && p.next < 2500 && !EntryOf(a1).placed,
          "files: a frame reads at most its steps (a file or an object each); nothing is placed before the pass ends");
    Name(a3);
    FilesStep(true), FilesStep(true);
    const IdEntry ea1 = EntryOf(a1), eb1 = EntryOf(b1), eq0 = EntryOf(q0), ez = EntryOf(z), ew0 = EntryOf(w0);
    Check(!p.running && p.passes == 1 && ea1.placed == 1 && ea1.file == 1 && ea1.number == 1 && eb1.file == 2 && eb1.number == 1 && eq0.placed == 1 && eq0.file == 5000,
          "files: after a whole pass each thing has its file and its number in it");
    Check(ez.placed == 2 && p.placeless == 2 && (p.first_placeless == IdOf(z) || p.first_placeless == IdOf(w0)) && p.first_type == 0x1234590, "files: a thing in no file is marked so, and the first is written down");
    Check(ew0.placed == 2, "files: a loaded file that does not match the game's map is not read");
    Check(!EntryOf(a3).placed, "files: a thing named during a pass waits for the next pass");
    FilesStep(true), FilesStep(true), FilesStep(true);
    Check(EntryOf(a3).placed == 1 && EntryOf(a3).number == 3 && p.passes == 2, "files: ... and gets its place in that one");
    const int passes = p.passes;
    FilesStep(true), FilesStep(true), FilesStep(true);
    Check(p.passes == passes && Count(a1) == 2, "files: with nothing new no pass runs; nothing is held by the places");

    static BYTE* big_list[100];
    BYTE *const filler = FThing(19), *const b90 = FThing(20);
    for (int i = 0; i < 100; ++i) big_list[i] = i == 90 ? b90 : filler;
    FFile(5500, {filler}, true, -1, 1 << 20);
    Put32(g_fdata[g_nfdata - 1], 4, 100), Put32(g_fgi[g_nfdata - 1], 0x20, 100), Put32(g_fgi[g_nfdata - 1], 0x24, 100);
    Put(g_fgi[g_nfdata - 1], 0x28, reinterpret_cast<uint64_t>(big_list));
    Name(b90);
    g_pass_us = 0;
    const LONG cut = p.cut_by_time;
    FilesStep(true);
    Check(p.running && p.steps >= 64 && p.steps <= 65 && p.cut_by_time == cut + 1, "files: once the frame's time is used up the pass stops (the clock is looked at every 64 steps)");
    g_pass_us = kPassUs, g_pass_work = 40;
    int frames = 0, inside = 0;
    while (p.running && frames < 1000) FilesStep(true), ++frames, inside += p.running && p.next == 5500 && p.next_obj > 0;
    Check(!p.running && inside >= 2 && EntryOf(b90).placed == 1 && EntryOf(b90).file == 5500 && EntryOf(b90).number == 90,
          "files: a pass stops inside a big file and goes on there in the next frame; the number is still right");
    g_pass_work = 2500;

    Check(AtPlace(g_fsys, 1, 1, IdOf(a1)) == a1 && !AtPlace(g_fsys, 1, 1, IdOf(a2)) && !AtPlace(g_fsys, 1, 4, IdOf(a1)) && !AtPlace(g_fsys, 13, 0, IdOf(r0)) &&
              !AtPlace(g_fsys, 6000, 0, IdOf(a1)) && !AtPlace(g_fsys, 12, 0, IdOf(w0)),
          "files: file and number give the thing only with its own id, from a loaded file that matches the map");
    Put32(g_fgi[0], 0x20, 3);
    Check(!AtPlace(g_fsys, 1, 1, IdOf(a1)), "files: nothing is read from a file whose objects are still being made");
    Put32(g_fgi[0], 0x20, 4);

    const Id inner = g_linner;
    const LONG asked_before = w.asked, none_before = w.none;
    const int wanted = g_lwant;
    g_linner = IdOf(a0);
    Find(IdOf(a1), Kind::Any);
    Check(w.asked == asked_before && g_lwant == wanted && w.none == none_before + 1 && EntryOf(a1).checked == 2, "files: a root the game's files do not name is never asked for");
    g_linner = inner, w.none = none_before, SetChecked(IdOf(a1), 0, 0);

    for (int i = 0; i < 4 && w.parents.phase != 3; ++i) FilesStep(true);
    const Parents& r = w.parents;
    bool parents_ok = r.phase == 3 && r.total == 6 && r.start[3] - r.start[2] == 3;
    for (uint32_t i = r.start[2]; parents_ok && i < r.start[3]; ++i) parents_ok = r.list[i] >= 3 && r.list[i] <= 5;
    Check(parents_ok && r.list[r.start[7]] == 8 && r.list[r.start[10]] == 11, "files: the list of who needs whom is made over frames and is right");

    const int regs = g_lreg;
    Find(IdOf(a1), Kind::Any);
    Cover* const ca = CoverFor(a1);
    Check(ca && ca->root == IdOf(a0) && EntryOf(a1).checked == 1 && w.own == 1 && g_lreg == regs + 1 && g_lpath_ok, "files: a thing in a file with a root: that root is asked for by its id alone");
    Find(IdOf(a2), Kind::Any);
    Check(CoverFor(a2) == ca && ca->users == 2 && g_lreg == regs + 1, "files: another thing in the same file uses the same request");
    Find(IdOf(a1), Kind::Any);
    Check(EntryOf(a1).checked == 1 && !w.same, "files: the file is not read before the request has been met");
    FFrames(2);
    Find(IdOf(a1), Kind::Any), Find(IdOf(a2), Kind::Any);
    Check(ca->arrived && w.same == 2 && EntryOf(a1).checked == 2 && w.arrived == 1, "files: when it has been met, file and number give back the same thing");
    Find(IdOf(b1), Kind::Any);
    Cover* const cb = CoverFor(b1);
    Check(cb && cb->root == IdOf(d0) && w.above == 1 && w.deepest == 1 && !w.above_unloaded, "files: a file without a root is held through the smallest loaded file that needs it");
    Find(IdOf(g0), Kind::Any);
    Check(CoverFor(g0) && CoverFor(g0)->root == IdOf(h0) && w.deepest == 2, "files: ... also two steps up");
    Find(IdOf(k0), Kind::Any), Find(IdOf(m0), Kind::Any);
    Check(w.none == 1 && w.too_big == 1 && EntryOf(k0).checked == 2 && EntryOf(m0).checked == 2 && !CoverFor(m0), "files: no file brings it, or only one too big to load for him: nothing is asked");
    Find(IdOf(q0), Kind::Any);
    Check(CoverFor(q0) && CoverFor(q0)->root == IdOf(q0), "files: a root count \"to the end\" is read as the game reads it");
    Find(IdOf(z), Kind::Any);
    Check(EntryOf(z).checked == 2 && !CoverFor(z), "files: a thing in no file needs nothing held");
    FFrames(2);
    Find(IdOf(b1), Kind::Any), Find(IdOf(g0), Kind::Any), Find(IdOf(q0), Kind::Any);
    Check(w.same == 5 && !w.another && !w.absent, "files: through the bigger files too, file and number give back the same thing");

    const int resets = g_lreset;
    for (IdEntry& en : g_ids.e)
        if (en.what == a1) en.asked -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    g_ids.tidied = 0, TidyIds(false);
    Check(ca->file && ca->users == 1 && g_lreset == resets, "files: a request stays while another thing still needs it");
    for (IdEntry& en : g_ids.e)
        if (en.what == a2 || en.what == a3) en.asked -= static_cast<LONG64>((kIdKeep + 1) * static_cast<double>(g_echo.freq));
    g_ids.tidied = 0, TidyIds(false);
    Check(!CoverOf(1) && g_lreset == resets + 1, "files: ... and goes, the game's way, with the last one");

    BYTE* lone[9];
    for (int i = 0; i < 9; ++i) lone[i] = FThing(24 + i);
    for (int i = 0; i < 9; ++i) FFile(14 + i, {lone[i]}, true, 0, 1 << 20), Name(lone[i]);
    for (int i = 0; i < 4; ++i) FilesStep(true);
    const int asked = w.asked;
    for (int i = 0; i < 9; ++i) Find(IdOf(lone[i]), Kind::Any);
    Check(w.asked == asked + 8 && w.waited == 1, "files: at most 8 requests are on their way at the same time; the others wait");
    Cover* const never = CoverFor(lone[0]);
    never->asked -= static_cast<LONG64>((kLoadWait + 1) * static_cast<double>(g_echo.freq));
    const int resets2 = g_lreset;
    FilesStep(true);
    Find(IdOf(lone[0]), Kind::Any);
    Check(never->failed && g_lreset == resets2 + 1 && w.gave_up == 1 && w.cover_failed == 1 && EntryOf(lone[0]).checked == 2, "files: a request not met in 15 s is given up the game's way");
    Check(never->file && never->users == 1, "files: ... its place is kept until the thing that needed it is given back");

    const int resets3 = g_lreset;
    InterlockedExchange(&w.dead, 1);
    FilesStep(true);
    bool kept = false;
    for (const Cover& c : w.cover) kept = kept || c.file;
    const bool kept_while_calm = kept && g_lreset == resets3;
    LoadStep(false, nullptr), FilesStep(false);
    InterlockedExchange(&w.dead, 0);
    bool none = true;
    for (const Cover& c : w.cover) none = none && !c.file;
    Check(kept_while_calm && none && g_lreset > resets3 && !w.give_back_dead, "files: when the world goes away every request is let go, also after a fault that switched the part off");
    const int resets4 = g_lreset;
    TidyIds(true);
    Check(g_lreset == resets4, "files: ... and is not let go a second time when my table is emptied");
    LoadStep(true, nullptr);
    BYTE* const late = FThing(4);
    Name(late);
    Put(g_fsys, kFileTable, 0x10);
    FilesStep(true);
    Check(p.dead && !w.dead && Find(IdOf(late), Kind::Any) == late, "files: after a fault only the places are off; what my table has is still found");
    Put(g_fsys, kFileTable, reinterpret_cast<uint64_t>(g_ftab));
    InterlockedExchange(&p.dead, 0);
    TidyIds(true), LoadStep(false, nullptr), FilesStep(false);
    Put(g_lm, 0x578, reinterpret_cast<uint64_t>(g_ls));
    SetGlobal(kStreamingManager, nullptr);
}
