// Copyright (c) 2026 Skitzelles - part of Game Vault, https://github.com/skitzellez/xbox-game-vault
// MIT, like Ikemen GO.
//
// Game Vault · Ikemen GO, the Xbox host app: runs SDL's Xbox (WinRT) app, reads Game Vault's link
// (ikemen:?game=<the game's folder>&launchOnExit=<link back>), makes the OpenGL context with our Mesa (OpenGL on
// Direct3D 12; SDL has no desktop OpenGL on the Xbox) and starts Ikemen GO (ikemen.dll, built with -tags gvxbox).
// When Ikemen GO quits it calls back(): Game Vault opens again.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.System.h>
#include "../../src/xbox_gamevault_host.h"

#pragma comment(lib, "windowsapp.lib")

namespace {

HMODULE g_sdl3;
template <typename T> T Sdl(const char* name) {
    return reinterpret_cast<T>(::GetProcAddress(g_sdl3, name));
}

std::string g_dir;        // LocalState\Ikemen\ (SDL's pref path)
std::string g_back_link;  // launchOnExit

void Log(const char* line) {
    if (g_dir.empty()) {
        return;
    }
    if (FILE* f = fopen((g_dir + "ikemen_start.txt").c_str(), "a")) {
        fprintf(f, "%s\n", line);
        fclose(f);
    }
}
void Log(const std::string& line) { Log(line.c_str()); }

std::string UrlDecode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            out += static_cast<char>(strtol(s.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else {
            out += s[i] == '+' ? ' ' : s[i];
        }
    }
    return out;
}

std::string LinkValue(const std::string& link, const char* key) {
    const std::string k = std::string(key) + "=";
    size_t at = link.find("?" + k);
    if (at == std::string::npos) {
        at = link.find("&" + k);
    }
    if (at == std::string::npos) {
        return "";
    }
    at += k.size() + 1;
    const size_t end = link.find('&', at);
    return UrlDecode(link.substr(at, end == std::string::npos ? std::string::npos : end - at));
}

// ---- OpenGL through our Mesa (opengl32.dll in the package) on the window's CoreWindow
HMODULE g_gl;
HDC g_hdc; // the CoreWindow, passed to Mesa's WGL as its "device context"
HGLRC g_ctx;
BOOL(WINAPI* p_make_current)(HDC, HGLRC);
BOOL(WINAPI* p_swap)(HDC);
BOOL(WINAPI* p_interval)(int);

int GlCreate(void* sdl_window) {
    g_gl = LoadPackagedLibrary(L"opengl32.dll", 0);
    if (!g_gl) {
        Log("gl: opengl32.dll (Mesa) did not load, error " + std::to_string(GetLastError()));
        return 0;
    }
    auto p_create = reinterpret_cast<HGLRC(WINAPI*)(HDC)>(::GetProcAddress(g_gl, "wglCreateContext"));
    auto p_get_proc = reinterpret_cast<PROC(WINAPI*)(LPCSTR)>(::GetProcAddress(g_gl, "wglGetProcAddress"));
    p_make_current = reinterpret_cast<BOOL(WINAPI*)(HDC, HGLRC)>(::GetProcAddress(g_gl, "wglMakeCurrent"));
    p_swap = reinterpret_cast<BOOL(WINAPI*)(HDC)>(::GetProcAddress(g_gl, "wglSwapBuffers"));
    // sdl2-compat hands out SDL3's own windows: SDL3 knows the window's CoreWindow
    auto props = Sdl<unsigned(__cdecl*)(void*)>("SDL_GetWindowProperties");
    auto ptr = Sdl<void*(__cdecl*)(unsigned, const char*, void*)>("SDL_GetPointerProperty");
    g_hdc = (props && ptr) ? static_cast<HDC>(ptr(props(sdl_window), "SDL.window.winrt.window", nullptr)) : nullptr;
    if (!p_create || !p_make_current || !p_swap || !g_hdc) {
        Log(std::string("gl: missing ") + (g_hdc ? "WGL functions" : "the CoreWindow"));
        return 0;
    }
    // one context, on the window (a second one made current on the CoreWindow would take the picture over)
    g_ctx = p_create(g_hdc);
    if (!g_ctx || !p_make_current(g_hdc, g_ctx)) {
        Log("gl: the window's context could not be made");
        return 0;
    }
    p_interval = reinterpret_cast<BOOL(WINAPI*)(int)>(p_get_proc ? p_get_proc("wglSwapIntervalEXT") : nullptr);
    using GetString = const char*(WINAPI*)(unsigned);
    auto get_string = reinterpret_cast<GetString>(::GetProcAddress(g_gl, "glGetString"));
    Log(std::string("gl: ") + (get_string ? get_string(0x1F01) : "?") + " | " + (get_string ? get_string(0x1F02) : "?"));
    return 1;
}

void GlSwap() { p_swap(g_hdc); }
void GlInterval(int interval) {
    if (p_interval) {
        p_interval(interval);
    }
}

// ---- back to Game Vault (Ikemen GO ends the app right after this)
void Back() {
    static bool done = false;
    if (done || g_back_link.empty()) {
        return;
    }
    done = true;
    Log("back to Game Vault: " + g_back_link);
    std::thread([] {
        try {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            winrt::Windows::System::Launcher::LaunchUriAsync(
                winrt::Windows::Foundation::Uri(winrt::to_hstring(g_back_link)))
                .get();
        } catch (...) {
        }
    }).join();
}

void HostLog(const char* line) { Log(line); }

int __cdecl HostMain(int, char**) {
    auto set_hint = Sdl<bool(__cdecl*)(const char*, const char*)>("SDL_SetHint");
    auto get_hint = Sdl<const char*(__cdecl*)(const char*)>("SDL_GetHint");
    auto pump = Sdl<void(__cdecl*)()>("SDL_PumpEvents");
    auto delay = Sdl<void(__cdecl*)(unsigned)>("SDL_Delay");
    auto pref = Sdl<char*(__cdecl*)(const char*, const char*)>("SDL_GetPrefPath");
    auto sdl_free = Sdl<void(__cdecl*)(void*)>("SDL_free");
    auto init_sub = Sdl<bool(__cdecl*)(unsigned)>("SDL_InitSubSystem");
    // the Xbox controller through Windows.Gaming.Input only (SDL's XInput fallback re-enters it mid-dispatch)
    set_hint("SDL_JOYSTICK_WGI", "1");
    set_hint("SDL_XINPUT_ENABLED", "0");
    init_sub(0x20u); // video
    if (char* p = pref("", "Ikemen")) {
        g_dir = p;
        sdl_free(p);
        DeleteFileA((g_dir + "ikemen_start.txt").c_str());
    }
    const char* uri = nullptr;
    for (int i = 0; i < 300 && (uri = get_hint("SDL_WINRT_ACTIVATION_URI")) == nullptr; i++) {
        pump();
        delay(10);
    }
    const std::string link = uri ? uri : "";
    Log("Game Vault · Ikemen GO, link: " + link);
    std::string game = LinkValue(link, "game");
    g_back_link = LinkValue(link, "launchOnExit");
    if (game.empty()) {
        // test hook: LocalState\Ikemen\gvtest_game.txt holds a game folder for a start from the tile
        if (FILE* f = fopen((g_dir + "gvtest_game.txt").c_str(), "r")) {
            char line[1024] = {};
            if (fgets(line, sizeof(line), f)) {
                game = line;
                while (!game.empty() && (game.back() == '\n' || game.back() == '\r')) {
                    game.pop_back();
                }
            }
            fclose(f);
        }
    }
    if (game.empty()) {
        Log("no game: started from the tile without one");
        return 0;
    }
    // our Mesa first: ikemen.dll imports opengl32.dll, which must be the package's (OpenGL on Direct3D 12)
    if (!LoadPackagedLibrary(L"opengl32.dll", 0)) {
        Log("opengl32.dll (Mesa) did not load, error " + std::to_string(GetLastError()));
    }
    HMODULE ikemen = LoadPackagedLibrary(L"ikemen.dll", 0);
    using MainFn = int (*)(char*, GvIkemenHost*);
    auto ikemen_main = ikemen ? reinterpret_cast<MainFn>(::GetProcAddress(ikemen, "IkemenXboxMain")) : nullptr;
    if (!ikemen_main) {
        Log("ikemen.dll did not load, error " + std::to_string(GetLastError()));
        Back();
        return 1;
    }
    static GvIkemenHost host{};
    host.size = sizeof(host);
    host.gl_create = GlCreate;
    host.gl_swap = GlSwap;
    host.gl_interval = GlInterval;
    host.back = Back;
    host.log = HostLog;
    Log("starting Ikemen GO in " + game);
    const int ret = ikemen_main(game.data(), &host);
    Log("Ikemen GO ended, " + std::to_string(ret));
    Back();
    return ret;
}

} // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    g_sdl3 = LoadPackagedLibrary(L"SDL3.dll", 0);
    auto run = g_sdl3 ? Sdl<int(__cdecl*)(int, char**, int(__cdecl*)(int, char**), void*)>("SDL_RunApp") : nullptr;
    if (!run) {
        return 1;
    }
    return run(0, nullptr, HostMain, nullptr);
}
