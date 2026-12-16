// Copyright (c) 2026 Skitzelles - part of Game Vault, https://github.com/skitzellez/xbox-game-vault
// MIT, like Ikemen GO. Game Vault (Xbox): what the Xbox host app gives Ikemen GO (xbox_gamevault.go).
#pragma once
typedef struct GvIkemenHost {
	unsigned size;
	int (*gl_create)(void* sdl_window); // the window's OpenGL context (Mesa), made current; 0 = failed
	void (*gl_swap)(void);              // shows the frame
	void (*gl_interval)(int interval);  // vsync
	void (*back)(void);                 // back to Game Vault (before the app ends)
	void (*log)(const char* line);      // the host's start log
	int (*audio_open)(int rate);        // XAudio2, 16-bit stereo; 0 = failed
	unsigned (*audio_queued)(void);     // bytes not played yet
	void (*audio_queue)(const void* data, unsigned bytes);
} GvIkemenHost;

void gv_set_host(const GvIkemenHost* host);
int gv_gl_create(void* sdl_window);
void gv_gl_swap(void);
void gv_gl_interval(int interval);
void gv_back(void);
void gv_log(const char* line);
int gv_audio_open(int rate);
unsigned gv_audio_queued(void);
void gv_audio_queue(const void* data, unsigned bytes);
