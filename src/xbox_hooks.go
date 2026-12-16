// Copyright (c) 2026 Skitzelles - part of Game Vault, https://github.com/skitzellez/xbox-game-vault
// MIT, like Ikemen GO.
//
// Game Vault (Xbox) hooks: nil everywhere but in the Xbox build (xbox_gamevault.go, -tags gvxbox). There SDL has
// no desktop OpenGL, so the host app makes the OpenGL context (Mesa on Direct3D 12) and shows the frames.

package main

import "github.com/veandco/go-sdl2/sdl"

var (
	gvXbox           bool                   // the Xbox build: the window is made without SDL's OpenGL
	gvGLCreate       func(*sdl.Window) error // makes the window's OpenGL context and makes it current
	gvGLSwap         func()                 // shows the frame
	gvGLSwapInterval func(int)              // vsync
	gvBeforeExit     func()                 // the host goes back to Game Vault before the app ends
)
