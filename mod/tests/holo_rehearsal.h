#pragma once

static double g_ho_sam[3];
static int g_ho_asked = 0, g_ho_bent = 0;
static const double* HoSam() {
    ++g_ho_asked;
    if ((reinterpret_cast<uintptr_t>(_AddressOfReturnAddress()) & 15) != 8) ++g_ho_bent;
    return g_ho_sam;
}
static const double* HoNobody() { return reinterpret_cast<const double*>(static_cast<uintptr_t>(0x3C0)); }

static void HoloRehearsal(BYTE* img) {
    Holo& h = g_holo;
    Check(h.ready, "holograms: the bytes of their update are as expected");
    const BYTE* one = img + kHoloSees + 8 + Rd<int32_t>(img, kHoloSees + 4);
    const BYTE* two = img + kHoloLooks + 8 + Rd<int32_t>(img, kHoloLooks + 4);
    Check(img[kHoloSees] == 0x48 && img[kHoloSees + 1] == 0x8B && img[kHoloSees + 2] == 0xF9 && img[kHoloSees + 3] == 0xE8 && Rd<uint32_t>(one, 0) == 0x28EC8348 &&
              Rd<const BYTE*>(one, 23) == img + kHoloSeen && Rd<const void*>(one, 32) == reinterpret_cast<const void*>(&HoloSeesHook) &&
              img[kHoloLooks] == 0x02 && img[kHoloLooks + 3] == 0xE8 && two[0] == 0x48 && two[1] == 0x8B && two[2] == 0xCF &&
              Rd<const void*>(two, 9) == reinterpret_cast<const void*>(&HoloLooksHook),
          "holograms: both spots call our piece of code, which knows its way back");

    BYTE* code = static_cast<BYTE*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    BYTE* a = code;
    const BYTE sees[] = {0x53, 0x56, 0x57, 0x41, 0x54, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCB, 0x49, 0x89, 0xE4, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0,
                         0x4C, 0x39, 0xE4, 0x75, 0x0A, 0x48, 0x39, 0xDF, 0x75, 0x05, 0x48, 0x89, 0xF0, 0xEB, 0x02, 0x31, 0xC0,
                         0x48, 0x83, 0xC4, 0x28, 0x41, 0x5C, 0x5F, 0x5E, 0x5B, 0xC3};
    memcpy(a, sees, sizeof(sees));
    const BYTE* in_a = img + kHoloSees;
    memcpy(a + 17, &in_a, 8);
    BYTE* b = code + 0x80;
    const BYTE looks[] = {0x53, 0x56, 0x57, 0x41, 0x54, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCF, 0x49, 0x89, 0xE4, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0,
                          0x4C, 0x39, 0xE4, 0x74, 0x02, 0x31, 0xC0, 0x48, 0x83, 0xC4, 0x28, 0x41, 0x5C, 0x5F, 0x5E, 0x5B, 0xC3};
    memcpy(b, looks, sizeof(looks));
    const BYTE* in_b = img + kHoloLooks + 3;
    memcpy(b + 17, &in_b, 8);
    BYTE keep_seen[14], keep_after[14], keep_sam[14];
    memcpy(keep_seen, img + kHoloSeen, 14), memcpy(keep_after, img + kHoloLooks + 8, 14), memcpy(keep_sam, img + kSamPlace, 14);
    StandIn(kHoloSeen, a + 27), StandIn(kHoloLooks + 8, b + 27), StandIn(kSamPlace, reinterpret_cast<const void*>(&HoSam));
    auto see = reinterpret_cast<const double* (*)(BYTE*)>(a);
    auto look = reinterpret_cast<const double* (*)(BYTE*)>(b);

    static BYTE holo[0x100], figure[0x200];
    Put(holo, 0x48, reinterpret_cast<uint64_t>(figure));
    PutD(figure, 0xE8, 1000), PutD(figure, 0xF0, 2000), PutD(figure, 0xF8, 50);
    g_ho_sam[0] = 1010, g_ho_sam[1] = 2000, g_ho_sam[2] = 50;
    static BYTE body[0x200];
    alignas(16) BYTE place[0x40] = {};
    const float one_f = 1;
    memcpy(place + 0x18, &one_f, 4), memcpy(place + 0x28, &one_f, 4), memcpy(place + 0x38, &one_f, 4);
    auto him_at = [&](double x) { PutD(place, 0, x), PutD(place, 8, 2000), PutD(place, 16, 50), HeIsAt(place, body); };

    HeIsAt(nullptr, body);
    const LONG asked = h.asked, turned = h.turned;
    Check(see(holo) == g_ho_sam && look(holo) == g_ho_sam && h.asked == asked + 1 && h.turned == turned + 1 && !h.his && !h.turned_his,
          "holograms: without him they get Sam's place, through the game's own bytes");
    him_at(1002);
    const double* s = see(holo);
    const double* l = look(holo);
    Check(s && s != g_ho_sam && s[0] == 1002 && s[1] == 2000 && l && l != g_ho_sam && l[0] == 1002 && h.his == 1 && h.turned_his == 1,
          "holograms: he is nearer, so they pop up for him and turn to him");
    him_at(1030);
    Check(see(holo) == g_ho_sam && look(holo) == g_ho_sam && h.his == 1, "holograms: Sam is nearer, so they stay with Sam");
    him_at(990);
    Check(see(holo) == g_ho_sam && look(holo) == g_ho_sam, "holograms: as near as Sam: Sam keeps them");
    him_at(1002);
    Put(holo, 0x48, 0);
    const bool no_figure = see(holo) == g_ho_sam;
    Put(holo, 0x48, reinterpret_cast<uint64_t>(figure));
    g_echo.off = true;
    const bool off = see(holo) == g_ho_sam && look(holo) == g_ho_sam;
    g_echo.off = false;
    StandIn(kSamPlace, reinterpret_cast<const void*>(&HoNobody));
    const bool nobody = see(holo) == HoNobody() && look(holo) == HoNobody();
    StandIn(kSamPlace, reinterpret_cast<const void*>(&HoSam));
    Check(no_figure && off && nobody, "holograms: no figure, the test switched off, or no player: the game's own answer, untouched");
    Check(g_ho_asked > 0 && !g_ho_bent, "holograms: our pieces of code keep the stack even");

    const uint64_t ours = Rd<uint64_t>(img, kHoloSees), ours2 = Rd<uint64_t>(img, kHoloLooks);
    CloseHolo();
    const bool back = Rd<uint64_t>(img, kHoloSees) == 0x3874C08548F98B48ull && Rd<uint64_t>(img, kHoloLooks) == 0xFFA34598E8000002ull;
    Check(back && OpenHolo() && Rd<uint64_t>(img, kHoloSees) == ours && Rd<uint64_t>(img, kHoloLooks) == ours2, "holograms: closing gives the game its bytes back");

    PutBack(img + kHoloSeen, keep_seen, 14), PutBack(img + kHoloLooks + 8, keep_after, 14), PutBack(img + kSamPlace, keep_sam, 14);
    CloseHolo();
    const Holo kept = h;
    NearPage page;
    page.Allocate(img, 0x10000000);
    h = Holo{};
    const bool whole = PrepareHolo(page) && h.ready && page.used == 128;
    const uint32_t spots[] = {0x136C299, 0x136C2DA, 0x136CD1F, kSamPlace + 3, kHoloSees + 6, kHoloLooks + 4};
    bool left = true;
    for (uint32_t at : spots) {
        h = Holo{}, page.used = 0;
        DWORD old;
        VirtualProtect(img + at, 1, PAGE_EXECUTE_READWRITE, &old);
        img[at] ^= 1;
        left = left && PrepareHolo(page) && !h.ready && page.used == 0;
        img[at] ^= 1;
        VirtualProtect(img + at, 1, old, &old);
    }
    VirtualFree(page.mem, 0, MEM_RELEASE);
    h = kept;
    Check(whole && left && OpenHolo() && Rd<uint64_t>(img, kHoloSees) == ours, "holograms: one byte that differs, and they stay as the game has them");
    HeIsAt(nullptr, body);
    VirtualFree(code, 0, MEM_RELEASE);
}
