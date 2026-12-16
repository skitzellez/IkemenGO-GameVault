#!/bin/bash
# Game Vault (Xbox): builds Ikemen GO as ikemen.dll (Go c-shared, -tags gvxbox) after one normal build/build.sh
# (which makes FFmpeg, the delay-load libs and lib/). Run from MSYS2's shell (see xbox/build_all.sh).
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd -W)
export PKG_CONFIG_PATH="$ROOT/build/ffmpeg/lib/pkgconfig"
LIBS="libavformat libavcodec libavutil libswscale libswresample libavfilter libxmp sdl2"
export CGO_ENABLED=1
export CGO_CFLAGS="$(pkg-config --cflags $LIBS)"
export CGO_LDFLAGS="-L$ROOT/build/delaylib $(pkg-config --libs $LIBS)"
mkdir -p xbox/out
go build -buildmode=c-shared -trimpath -tags gvxbox \
  -ldflags "-s -w -X 'main.Version=${APP_VERSION:-gv}' -X 'main.BuildTime=$(date '+%Y.%m.%d')'" \
  -o xbox/out/ikemen.dll ./src
echo "built xbox/out/ikemen.dll"
