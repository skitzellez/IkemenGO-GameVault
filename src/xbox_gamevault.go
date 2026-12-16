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
	gvBeforeExit = func() { C.gv_back() }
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
	gvBeforeExit()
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
