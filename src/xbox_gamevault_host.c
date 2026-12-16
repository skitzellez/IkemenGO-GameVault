// Copyright (c) 2026 Skitzelles - part of Game Vault, https://github.com/skitzellez/xbox-game-vault
// MIT, like Ikemen GO. Game Vault (Xbox): calls into the host's functions (Go cannot call C function pointers).
#ifdef GVXBOX
#include <string.h>
#include "xbox_gamevault_host.h"

static GvIkemenHost g_host;

void gv_set_host(const GvIkemenHost* host) {
	memset(&g_host, 0, sizeof(g_host));
	if (host) {
		memcpy(&g_host, host, host->size < sizeof(g_host) ? host->size : sizeof(g_host));
	}
}
int gv_gl_create(void* sdl_window) { return g_host.gl_create ? g_host.gl_create(sdl_window) : 0; }
void gv_gl_swap(void) { if (g_host.gl_swap) g_host.gl_swap(); }
void gv_gl_interval(int interval) { if (g_host.gl_interval) g_host.gl_interval(interval); }
void gv_back(void) { if (g_host.back) g_host.back(); }
void gv_log(const char* line) { if (g_host.log) g_host.log(line); }
#endif
