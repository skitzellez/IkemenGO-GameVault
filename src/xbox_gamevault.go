// Copyright (c) 2026 Skitzelles - part of Game Vault, https://github.com/skitzellez/xbox-game-vault
// MIT, like Ikemen GO.
//
// Game Vault (Xbox): Ikemen GO built as a library (go build -buildmode=c-shared -tags gvxbox) that Game Vault's own
// Xbox host app starts, the way the Android and iOS builds are started by their hosts. The host runs SDL's Xbox app
// and calls IkemenXboxMain on SDL's main thread with the game's folder (the one with data\select.def) and its
// functions: SDL has no desktop OpenGL on the Xbox, so the host makes the OpenGL context and shows the frames.

//go:build windows && gvxbox

package main

/*
#cgo CFLAGS: -DGVXBOX
#include <stdlib.h>
#include "xbox_gamevault_host.h"
*/
import "C"

import (
	"bytes"
	"errors"
	"io/fs"
	"os"
	"path/filepath"
	"runtime"
	"strconv"
	"time"
	"unsafe"

	"github.com/veandco/go-sdl2/sdl"
)

func gvLog(line string) {
	c := C.CString(line)
	C.gv_log(c)
	C.free(unsafe.Pointer(c))
}

//export IkemenXboxMain
func IkemenXboxMain(gameDir *C.char, host *C.GvIkemenHost) C.int {
	runtime.LockOSThread()
	C.gv_set_host(host)
	gvXbox = true
	gvGLCreate = func(w *sdl.Window) error {
		if C.gv_gl_create(unsafe.Pointer(w)) == 0 {
			return errors.New("the Xbox OpenGL context could not be made")
		}
		return nil
	}
	gvGLSwap = func() { C.gv_gl_swap() }
	gvGLSwapInterval = func(n int) { C.gv_gl_interval(C.int(n)) }
	gvAudioOpen = func(rate int) error {
		if C.gv_audio_open(C.int(rate)) == 0 {
			return errors.New("the Xbox sound (XAudio2) could not start")
		}
		return nil
	}
	gvAudioQueued = func() uint32 { return uint32(C.gv_audio_queued()) }
	gvAudioQueue = func(b []byte) {
		if len(b) > 0 {
			C.gv_audio_queue(unsafe.Pointer(&b[0]), C.uint(len(b)))
		}
	}
	var comboSince time.Time
	testQuit := filepath.Join(os.Getenv("GV_LOCAL"), "gvtest_quit.txt")
	gvFrame = func() {
		// Menu + LB + RB held 2 s: back to Game Vault (the same combo in every Game Vault emulator)
		held := false
		for _, st := range input.controllerstate {
			if st != nil && st.Buttons[sdl.CONTROLLER_BUTTON_START] != 0 &&
				st.Buttons[sdl.CONTROLLER_BUTTON_LEFTSHOULDER] != 0 && st.Buttons[sdl.CONTROLLER_BUTTON_RIGHTSHOULDER] != 0 {
				held = true
			}
		}
		if !held {
			comboSince = time.Time{}
		} else if comboSince.IsZero() {
			comboSince = time.Now()
		}
		quit := held && time.Since(comboSince) >= 2*time.Second
		// console test: LocalState\Ikemen\gvtest_quit.txt does the same
		if !quit && sys.frameCounter%60 == 0 && os.Getenv("GV_LOCAL") != "" {
			if _, err := os.Stat(testQuit); err == nil {
				os.Remove(testQuit)
				quit = true
			}
		}
		if quit {
			gvLog("ikemen: back to Game Vault (Menu + LB + RB)")
			handleExit()
		}
	}
	dir := C.GoString(gameDir)
	if err := os.Chdir(dir); err != nil {
		gvLog("ikemen: cannot open the game folder " + dir + ": " + err.Error())
		return 2
	}
	gvLog("ikemen: game folder " + dir)
	gvEngineFiles(dir)
	os.Args = []string{"Ikemen_GO.exe"}
	realMain()
	gvLog("ikemen: main returned")
	return 0
}

// The engine's own files (the package's base\external, data and font: what an official Ikemen GO release has next to
// its program) in the game's folder: a MUGEN pack has only its own data, and a pack made for an older Ikemen GO has
// older scripts. external\ is brought up to date (its scripts must match this engine); in data\ and font\ only
// missing files are added, so a pack's own files stay as they are.
func gvEngineFiles(gameDir string) {
	exe, err := os.Executable()
	if err != nil {
		return
	}
	base := filepath.Join(filepath.Dir(exe), "base")
	added, updated, failed := 0, 0, 0
	for _, top := range []string{"external", "data", "font"} {
		overwrite := top == "external"
		filepath.WalkDir(filepath.Join(base, top), func(path string, d fs.DirEntry, err error) error {
			if err != nil || d.IsDir() {
				return nil
			}
			rel, _ := filepath.Rel(base, path)
			dst := filepath.Join(gameDir, rel)
			want, err := os.ReadFile(path)
			if err != nil {
				return nil
			}
			have, err := os.ReadFile(dst)
			if err == nil && (!overwrite || bytes.Equal(have, want)) {
				return nil
			}
			os.MkdirAll(filepath.Dir(dst), 0755)
			if os.WriteFile(dst, want, 0644) != nil {
				failed++
			} else if err == nil {
				updated++
			} else {
				added++
			}
			return nil
		})
	}
	gvLog("ikemen: engine files: " + strconv.Itoa(added) + " added, " + strconv.Itoa(updated) + " brought up to date, " +
		strconv.Itoa(failed) + " could not be written")
}
