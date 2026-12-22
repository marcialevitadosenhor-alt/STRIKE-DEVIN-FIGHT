// STRIKE DEVIN FIGHT - PC (Windows): XInput (controle do Xbox 360) ou teclado, GDI e waveOut.
#include <windows.h>
#include <mmsystem.h>
#include <xinput.h>
#include <cstdint>
#include "raster.hpp"
using namespace strike;
namespace {
std::uint32_t fb[1280 * 720];
bool running = true;
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_DESTROY) { running = false; PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, msg, w, l);
}
bool key(int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; }
// P1: WASD, U I J K (X Y A B), O=RB, L=LB, ESPACO=RT, SHIFT=LT, ENTER=START, ESC=BACK
// P2: setas, numpad 4 5 1 2, 6=RB, 3=LB, 0=RT, .=LT
Pad read_pad(int player, bool focused) {
    XINPUT_STATE s{}; std::uint16_t b = 0; bool connected = false;
    if (XInputGetState(player, &s) == ERROR_SUCCESS) {
        const auto& g = s.Gamepad;
        b = make_pad(g.wButtons, g.bLeftTrigger, g.bRightTrigger, g.sThumbLX, g.sThumbLY).buttons; connected = true;
    }
    if (!focused) return {b, connected};
    struct Map { int vk; std::uint16_t bit; };
    static const Map k1[] = {{'W', BTN_UP}, {'S', BTN_DOWN}, {'A', BTN_LEFT}, {'D', BTN_RIGHT}, {'U', BTN_X}, {'I', BTN_Y}, {'J', BTN_A}, {'K', BTN_B},
                             {'O', BTN_RB}, {'L', BTN_LB}, {VK_SPACE, BTN_RT}, {VK_SHIFT, BTN_LT}, {VK_RETURN, BTN_START}, {VK_ESCAPE, BTN_BACK}};
    static const Map k2[] = {{VK_UP, BTN_UP}, {VK_DOWN, BTN_DOWN}, {VK_LEFT, BTN_LEFT}, {VK_RIGHT, BTN_RIGHT}, {VK_NUMPAD4, BTN_X}, {VK_NUMPAD5, BTN_Y},
                             {VK_NUMPAD1, BTN_A}, {VK_NUMPAD2, BTN_B}, {VK_NUMPAD6, BTN_RB}, {VK_NUMPAD3, BTN_LB}, {VK_NUMPAD0, BTN_RT}, {VK_DECIMAL, BTN_LT}};
    if (player == 0) { for (const Map& m : k1) if (key(m.vk)) b |= m.bit; }
    else for (const Map& m : k2) if (key(m.vk)) b |= m.bit;
    return {b, true};
}
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    WNDCLASSA wc{}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = "StrikeDevin"; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);
    RECT r{0, 0, 1280, 720}; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND win = CreateWindowA("StrikeDevin", "STRIKE DEVIN FIGHT", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                             r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, nullptr);
    if (!win) return 1;
    ShowWindow(win, show);

    constexpr int kBlocks = 4, kFrames = 1024;
    HWAVEOUT out{}; WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0};
    static short pcm[kBlocks][kFrames * 2]; static float mix[kFrames * 2]; WAVEHDR hdr[kBlocks]{};
    const bool sound = waveOutOpen(&out, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR;
    if (sound) for (int i = 0; i < kBlocks; ++i) {
        hdr[i].lpData = reinterpret_cast<LPSTR>(pcm[i]); hdr[i].dwBufferLength = sizeof pcm[i];
        waveOutPrepareHeader(out, &hdr[i], sizeof(WAVEHDR)); hdr[i].dwFlags |= WHDR_DONE;
    }
    static App app; static DrawList list; list.reserve(60000);
    BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 1280; bi.bmiHeader.biHeight = -720;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    timeBeginPeriod(1);
    LARGE_INTEGER freq, next, now; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&next);
    while (running && !app.quit) {
        MSG msg; while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        const bool focus = GetForegroundWindow() == win;
        app_step(app, read_pad(0, focus), read_pad(1, focus));
        if (sound) for (auto& h : hdr) if (h.dwFlags & WHDR_DONE) {
            audio_mix(mix, kFrames);
            short* p = reinterpret_cast<short*>(h.lpData);
            for (int i = 0; i < kFrames * 2; ++i) p[i] = short(mix[i] * 30000);
            h.dwFlags &= ~DWORD(WHDR_DONE); waveOutWrite(out, &h, sizeof(WAVEHDR));
        }
        app_draw(app, list); rasterize(list, fb);
        RECT c; GetClientRect(win, &c);
        HDC dc = GetDC(win); StretchDIBits(dc, 0, 0, c.right, c.bottom, 0, 0, 1280, 720, fb, &bi, DIB_RGB_COLORS, SRCCOPY); ReleaseDC(win, dc);
        next.QuadPart += freq.QuadPart / 60;
        for (;;) { QueryPerformanceCounter(&now); if (now.QuadPart >= next.QuadPart) break; Sleep(1); }
        if (now.QuadPart - next.QuadPart > freq.QuadPart / 10) next = now;
    }
    if (sound) { waveOutReset(out); for (auto& h : hdr) waveOutUnprepareHeader(out, &h, sizeof(WAVEHDR)); waveOutClose(out); }
    timeEndPeriod(1);
    return 0;
}
