// Connexion directe a l'Akai Fire (WinMM). Aucun appel systeme depuis le fil audio.
#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

template <class T, unsigned N> struct Ring {               // un producteur, un consommateur
    T d[N]; std::atomic<unsigned> w{0}, r{0};
    bool push(const T& v) { unsigned a = w.load(std::memory_order_relaxed); if (a - r.load(std::memory_order_acquire) >= N) return false; d[a % N] = v; w.store(a + 1, std::memory_order_release); return true; }
    bool pop(T& v) { unsigned a = r.load(std::memory_order_relaxed); if (a == w.load(std::memory_order_acquire)) return false; v = d[a % N]; r.store(a + 1, std::memory_order_release); return true; }
};
struct SysexMsg { uint16_t n; uint8_t d[1200]; };

class FireLink {
public:
    std::atomic<bool> inOk{false}, outOk{false}, justOpened{false};
    Ring<uint32_t, 1024> in;
    Ring<SysexMsg, 16> out;

    ~FireLink() { stop(); }
    void want(bool on) { wanted.store(on); }               // appelable depuis tout fil
    void start() { if (th.joinable()) return; quit = false; th = std::thread([this] { run(); }); }
    void stop() { quit = true; if (th.joinable()) th.join(); }

private:
    std::atomic<bool> wanted{false}, quit{false};
    std::thread th;
    HMIDIIN hin = nullptr; HMIDIOUT hout = nullptr;

    static bool match(const wchar_t* n) {
        std::wstring s(n); for (auto& c : s) c = (wchar_t)towlower(c);
        if (s.find(L"fl studio fire") != s.npos || s.find(L"akai fire") != s.npos) return true;
        return s.size() >= 4 && s.compare(s.size() - 4, 4, L"fire") == 0;
    }
    static int findIn() { MIDIINCAPSW c; for (UINT i = 0, n = midiInGetNumDevs(); i < n; ++i) if (!midiInGetDevCapsW(i, &c, sizeof c) && match(c.szPname)) return (int)i; return -1; }
    static int findOut() { MIDIOUTCAPSW c; for (UINT i = 0, n = midiOutGetNumDevs(); i < n; ++i) if (!midiOutGetDevCapsW(i, &c, sizeof c) && match(c.szPname)) return (int)i; return -1; }
    static void CALLBACK cb(HMIDIIN, UINT msg, DWORD_PTR self, DWORD_PTR p1, DWORD_PTR) { if (msg == MIM_DATA) ((FireLink*)self)->in.push((uint32_t)p1); }

    bool sendNow(SysexMsg& m) {
        MIDIHDR h{}; h.lpData = (LPSTR)m.d; h.dwBufferLength = h.dwBytesRecorded = m.n;
        if (midiOutPrepareHeader(hout, &h, sizeof h)) return false;
        bool ok = midiOutLongMsg(hout, &h, sizeof h) == MMSYSERR_NOERROR;
        if (ok) { int t = 0; while (!(h.dwFlags & MHDR_DONE) && t++ < 500) Sleep(1); }
        if (!(h.dwFlags & MHDR_DONE) && ok) midiOutReset(hout);
        midiOutUnprepareHeader(hout, &h, sizeof h);
        return ok;
    }
    void dark() {                                          // eteint les 64 pads
        SysexMsg m; int n = 0; const uint8_t hd[] = {0xF0, 0x47, 0x7F, 0x43, 0x65, 2, 0};
        for (uint8_t b : hd) m.d[n++] = b;
        for (int i = 0; i < 64; ++i) { m.d[n++] = (uint8_t)i; m.d[n++] = 0; m.d[n++] = 0; m.d[n++] = 0; }
        m.d[n++] = 0xF7; m.n = (uint16_t)n; sendNow(m);
    }
    void closeIn() { if (hin) { midiInStop(hin); midiInReset(hin); midiInClose(hin); hin = nullptr; } inOk = false; }
    void closeOut(bool off) { if (hout) { if (off) dark(); midiOutReset(hout); midiOutClose(hout); hout = nullptr; } outOk = false; }

    void run() {
        DWORD last = GetTickCount() - 5000;
        static thread_local SysexMsg m;
        while (!quit) {
            if (!wanted) { closeIn(); closeOut(true); last = GetTickCount() - 5000; while (out.pop(m)) {} Sleep(20); continue; }
            if (GetTickCount() - last > 1500) {
                last = GetTickCount();
                int i = findIn(), o = findOut();
                if (i < 0) closeIn();
                if (o < 0) closeOut(false);
                if (i >= 0 && !hin) {
                    if (midiInOpen(&hin, (UINT)i, (DWORD_PTR)&cb, (DWORD_PTR)this, CALLBACK_FUNCTION) == MMSYSERR_NOERROR) { midiInStart(hin); inOk = true; } else hin = nullptr;
                }
                if (o >= 0 && !hout) {
                    if (midiOutOpen(&hout, (UINT)o, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) { outOk = true; justOpened = true; } else hout = nullptr;
                }
            }
            bool any = false;
            while (!quit && out.pop(m)) { any = true; if (hout && !sendNow(m)) closeOut(false); }
            if (!any) Sleep(3);
        }
        closeIn(); closeOut(true);
    }
};
