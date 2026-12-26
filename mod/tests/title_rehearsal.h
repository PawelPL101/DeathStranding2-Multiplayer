#pragma once

static BYTE g_tl_menu[0xD8], g_tl_panel[0x230], g_tl_list[0x2E0], g_tl_item[2][0x250], g_tl_text[0x250], g_tl_words[0x28], g_tl_press[0xD0], g_tl_does[0x40];
static int g_tl_calls = 0;
static uint64_t TlOpens(BYTE* self, uint64_t a, uint64_t, uint64_t) { return ++g_tl_calls, reinterpret_cast<uint64_t>(self) + a; }

static void TitleRehearsal(BYTE* img) {
    const auto make = [&](BYTE* o, size_t n, uint32_t table, uint64_t id) { memset(o, 0, n), Put(o, 0, reinterpret_cast<uint64_t>(img + table)), Put(o, 0x10, id); };
    static const BYTE *in_menu[2], *in_panel[1] = {g_tl_list}, *in_list[2] = {g_tl_item[0], g_tl_item[1]}, *in_item[1] = {g_tl_text}, *presses[1] = {g_tl_press}, *does[1] = {g_tl_does};
    const auto list = [](BYTE* o, int at, const BYTE** what, int n) { memcpy(o + at, &n, 4), memcpy(o + at + 4, &n, 4), Put(o, at + 8, reinterpret_cast<uint64_t>(what)); };
    make(g_tl_menu, sizeof(g_tl_menu), 0x32C5568, 0xA1), make(g_tl_panel, sizeof(g_tl_panel), 0x317F2D8, 0xA2), make(g_tl_list, sizeof(g_tl_list), 0x32F3438, 0xA3);
    make(g_tl_item[0], 0x250, 0x340B658, 0xA4), make(g_tl_item[1], 0x250, 0x340B658, 0xA5), make(g_tl_text, sizeof(g_tl_text), 0x3400268, 0xA6), make(g_tl_words, sizeof(g_tl_words), 0x34004A8, 0xA7);
    make(g_tl_does, sizeof(g_tl_does), 0x3407DF0, 0xA8);
    uint32_t press = 0;
    for (uint32_t at = 0x3400000; at < 0x3410000 && !press; at += 8) {
        const BYTE* f = Rd<const BYTE*>(img, at);
        if (f <= img || f >= img + 0x2AC0000 || !(f[0] == 0x48 && f[1] == 0x8D && f[2] == 0x05 && f[7] == 0xC3)) continue;
        const BYTE* type = f + 7 + Rd<int>(f, 3);
        if (type == img + 0x45108A0) press = at;
    }
    Check(press != 0, "title menu: the game's table for a button's press is found");
    make(g_tl_press, sizeof(g_tl_press), press, 0xA9);
    Put(g_tl_menu, 0x38, reinterpret_cast<uint64_t>(g_tl_panel)), Put(g_tl_menu, 0x40, reinterpret_cast<uint64_t>(g_tl_panel));
    list(g_tl_panel, 0x210, in_panel, 1), list(g_tl_list, 0x210, in_list, 2), list(g_tl_item[0], 0x210, in_item, 1), list(g_tl_item[0], 0x188, presses, 1), list(g_tl_press, 0x38, does, 1);
    Put(g_tl_text, 0x210, reinterpret_cast<uint64_t>(g_tl_words)), Put(g_tl_words, 0x20, reinterpret_cast<uint64_t>("Load Game")), Put(g_tl_does, 0x28, reinterpret_cast<uint64_t>("OnSelectLoadSlot"));
    const float turn = 1.5f;
    const int accept = 12;
    memcpy(g_tl_text + 0xA4, &turn, 4), memcpy(g_tl_press + 0x20, &accept, 4), g_tl_list[0x234] = 1;

    FILE* out = nullptr;
    static char text[200000];
    TitleState s;
    size_t n = 0;
    if (!tmpfile_s(&out) && out) WriteTitleLook(s, g_tl_menu, out), rewind(out), n = fread(text, 1, sizeof(text) - 1, out), fclose(out);
    text[n] = 0;
    const auto has = [&](const char* what) { return strstr(text, what) != nullptr; };
    const bool all = has("the title menu: DSUITitleMenuFunctionResource") && has("TitleMainMenuElementResource: MenuPanelResource") && has("ChildElements: 2 of Ref_MenuElementResource") &&
                     has("ChildElements[1]: MenuListItemResource") && has("Text: MenuStringBinding") && has("Value = \"Load Game\"") && has("Function = \"OnSelectLoadSlot\"") &&
                     has("Event = 12 (EMenuEvent)") && has("Wrapping = 1 (bool)") && has("= 1.5");
    if (!all) printf("%.3000s\n", text);
    Check(all && s.objects == 9 && !s.cut, "title menu: every element, word, press and action of a made-up menu is written, with the game's own names");
    Check(has("TitleDialogElementResource: MenuPanelResource") && has("(seen above)"), "title menu: what is met twice is written once: a circle ends");

    static BYTE font[0x200], glyphs[5 * 0x200];
    make(font, sizeof(font), 0x341DDB0, 0xAA);
    for (int at = 0x20; at < 0x200 - 16; at += 16) { const int five = 5; memcpy(font + at, &five, 4), Put(font, static_cast<uint32_t>(at) + 8, reinterpret_cast<uint64_t>(glyphs)); }
    static const BYTE* met[kLookSeen];
    TitleLook f;
    f.seen = met;
    char said[4000] = {};
    if (!tmpfile_s(&f.out) && f.out) LookObject(f, 0, "Font", font), rewind(f.out), said[fread(said, 1, sizeof(said) - 1, f.out)] = 0, fclose(f.out);
    Check(strstr(said, "Font: FontResource") && f.lines == 1 && !has("ObjectUUID"), "title menu: a font is only named, and ids are not written a second time byte by byte");

    BYTE* const slot = img + kTitleTable + kTitleOpensAt * 8;
    Check(Rd<uint64_t>(slot, 0) == reinterpret_cast<uint64_t>(&TitleOpensHook) && g_title.original == reinterpret_cast<uint64_t>(img + kTitleOpens), "title menu: starting the mod puts it in");
    const uint64_t kept = g_title.original;
    Write8(slot, kept);
    g_title = {};
    OpenTitleLook();
    const bool in = g_title.on && Rd<uint64_t>(slot, 0) == reinterpret_cast<uint64_t>(&TitleOpensHook);
    g_title.original = reinterpret_cast<uint64_t>(&TlOpens), g_title.done = true;
    BYTE self[0x160] = {};
    const uint64_t r = TitleOpensHook(self, 7, 0, 0);
    Check(in && r == reinterpret_cast<uint64_t>(self) + 7 && g_tl_calls == 1 && g_title.opened == 1, "title menu: the game's own function runs first and its answer goes back");
    g_title.original = kept, CloseTitleLook();
    const bool back = Rd<uint64_t>(slot, 0) == kept;
    Write8(slot, kept + 1), g_title = {}, OpenTitleLook();
    const bool stays_out = !g_title.on && Rd<uint64_t>(slot, 0) == kept + 1;
    Write8(slot, kept), g_title = {};
    Check(back && stays_out, "title menu: taken out again; where the game's code differs nothing is put in");
}
