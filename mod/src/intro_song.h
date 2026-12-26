#pragma once
#include <mmsystem.h>

namespace ds2coop {

constexpr int kSongRate = 44100, kSongId = 7001, kSongPieces = 5, kSongPiece = 882;

struct SongCut {
    const int16_t* at = nullptr;
    int frames = 0;
};
inline SongCut SongInside() {
    HMODULE ours = nullptr;
    SongCut c;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&SongInside), &ours)) return c;
    const HRSRC r = FindResourceW(ours, MAKEINTRESOURCEW(kSongId), MAKEINTRESOURCEW(10));
    const HGLOBAL g = r ? LoadResource(ours, r) : nullptr;
    if (g) c.at = static_cast<const int16_t*>(LockResource(g)), c.frames = c.at ? static_cast<int>(SizeofResource(ours, r) / 4) : 0;
    return c;
}
inline void SongPiece(const SongCut& c, int from, float was, float loud, int16_t* to) {
    for (int i = 0; i < kSongPiece; ++i) {
        const float k = was + (loud - was) * static_cast<float>(i + 1) / kSongPiece;
        for (int side = 0; side < 2; ++side) to[i * 2 + side] = from + i < c.frames ? static_cast<int16_t>(static_cast<float>(c.at[(from + i) * 2 + side]) * k) : 0;
    }
}

struct Song {
    HANDLE thread = nullptr;
    volatile LONG stop = 0, loud = 1000, heard = -1;
    int16_t piece[kSongPieces][kSongPiece * 2];
    WAVEHDR head[kSongPieces];

    static DWORD WINAPI Run(void* p) {
        Song& s = *static_cast<Song*>(p);
        const HMODULE m = LoadLibraryExW(L"winmm.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        const SongCut cut = SongInside();
        if (!m || !cut.frames) return 0;
#define DS2_WAVE(name) const auto name##_ = reinterpret_cast<decltype(&::name)>(GetProcAddress(m, #name))
        DS2_WAVE(waveOutOpen);
        DS2_WAVE(waveOutPrepareHeader);
        DS2_WAVE(waveOutWrite);
        DS2_WAVE(waveOutGetPosition);
        DS2_WAVE(waveOutReset);
        DS2_WAVE(waveOutUnprepareHeader);
        DS2_WAVE(waveOutClose);
#undef DS2_WAVE
        if (!waveOutOpen_ || !waveOutPrepareHeader_ || !waveOutWrite_ || !waveOutGetPosition_ || !waveOutReset_ || !waveOutUnprepareHeader_ || !waveOutClose_) return 0;
        WAVEFORMATEX how = {WAVE_FORMAT_PCM, 2, kSongRate, kSongRate * 4, 4, 16, 0};
        HWAVEOUT out = nullptr;
        if (waveOutOpen_(&out, WAVE_MAPPER, &how, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return 0;
        bool good = true;
        for (int i = 0; i < kSongPieces; ++i) {
            s.head[i] = {}, s.head[i].lpData = reinterpret_cast<LPSTR>(s.piece[i]), s.head[i].dwBufferLength = sizeof(s.piece[i]);
            good = waveOutPrepareHeader_(out, &s.head[i], sizeof(WAVEHDR)) == MMSYSERR_NOERROR && good;
            s.head[i].dwFlags |= WHDR_DONE;
        }
        float was = 1;
        for (int from = 0; good && !s.stop;) {
            for (WAVEHDR& h : s.head) {
                if (!(h.dwFlags & WHDR_DONE) || from >= cut.frames) continue;
                const float now = static_cast<float>(s.loud) / 1000;
                SongPiece(cut, from, was, now, reinterpret_cast<int16_t*>(h.lpData));
                was = now, from += kSongPiece, h.dwFlags &= ~static_cast<DWORD>(WHDR_DONE);
                if (waveOutWrite_(out, &h, sizeof(WAVEHDR)) != MMSYSERR_NOERROR) { good = false; break; }
            }
            MMTIME t = {};
            t.wType = TIME_SAMPLES;
            if (waveOutGetPosition_(out, &t, sizeof(t)) == MMSYSERR_NOERROR && t.wType == TIME_SAMPLES && t.u.sample) InterlockedExchange(&s.heard, static_cast<LONG>(t.u.sample));
            Sleep(5);
        }
        waveOutReset_(out);
        for (WAVEHDR& h : s.head) waveOutUnprepareHeader_(out, &h, sizeof(WAVEHDR));
        waveOutClose_(out);
        return 0;
    }
    void Begin() { thread = CreateThread(nullptr, 0, &Run, this, 0, nullptr); }
    void Loud(float k) { InterlockedExchange(&loud, static_cast<LONG>(intro::Clamp(k) * 1000)); }
    double Heard() const { return heard < 0 ? -1 : static_cast<double>(heard) / kSongRate; }
    bool Playing() const { return thread && WaitForSingleObject(thread, 0) == WAIT_TIMEOUT; }
    void End() {
        if (!thread) return;
        InterlockedExchange(&stop, 1);
        WaitForSingleObject(thread, 2000);
        CloseHandle(thread), thread = nullptr;
    }
};
inline Song g_song;

}
