#!/bin/bash
# Game Vault · Ikemen GO: packs xbox/out (host + ikemen.dll) with the runtime DLLs, our Xbox SDL3 / sdl2-compat / Mesa,
# the engine's own files (base\external, data, font) and the tiles into IkemenGOForGameVault_<version>_x64.appx,
# signed with Game Vault's certificate.   xbox/package.sh <version>
set -e
export MSYS2_ARG_CONV_EXCL="*"
V=${1:?version}
REPO=$(cd "$(dirname "$0")/.." && pwd); ROOT=$(dirname "$REPO")
MESA=${MESA:-$ROOT/release-staging/retroarch-test-1.22.2.171/w}
P=$REPO/build/xbox-pkg
SDK="/c/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/x64"
CRT=$(ls -d "/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Redist/MSVC/"*/x64/Microsoft.VC143.CRT | tail -1)
rm -rf "$P"; mkdir -p "$P/licenses" "$P/base"
cp "$REPO/xbox/AppxManifest.xml" "$P/"; cp -r "$REPO/xbox/Assets" "$P/"
cp "$REPO/xbox/host/out/IkemenGv.exe" "$REPO/xbox/out/ikemen.dll" "$P/"
for f in "$REPO"/lib/*.dll; do [ "$(basename "$f")" = SDL2.dll ] || cp "$f" "$P/"; done
cp "$ROOT/sdl2-compat/build-msvc/SDL2.dll" "$P/SDL2.dll"
cp "$ROOT/sdl3-uwp/build-uwp/RelWithDebInfo/SDL3.dll" "$P/SDL3.dll"
for f in opengl32.dll libgallium_wgl.dll dxil.dll spirv_to_dxil.dll; do cp "$MESA/$f" "$P/"; done
for f in vcruntime140.dll vcruntime140_1.dll msvcp140.dll; do cp "$CRT/$f" "$P/"; done
cp -r "$REPO/external" "$REPO/data" "$REPO/font" "$P/base/"
cp "$REPO/LICENCE.txt" "$P/licenses/IkemenGO-LICENCE.txt"
cp "$ROOT/sdl3-uwp/LICENSE.txt" "$P/licenses/SDL3-LICENSE.txt"; cp "$ROOT/sdl2-compat/LICENSE.txt" "$P/licenses/sdl2-compat-LICENSE.txt"
cat > "$P/licenses/SOURCE.txt" <<'SRC'
Game Vault · Ikemen GO is Ikemen GO (https://github.com/ikemen-engine/Ikemen-GO, MIT) built for Xbox by Skitzelles for
Game Vault, with its own Xbox host app. Source of this build: https://github.com/skitzellez/IkemenGO-GameVault.
FFmpeg (LGPL 2.1+, https://ffmpeg.org), libvpx (BSD), libxmp (MIT), SDL (zlib), Mesa (MIT) keep their own licences.
SRC
"$ROOT/../AppData/Local/Programs/Python/Python312/python.exe" -c "" 2>/dev/null || true
"/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/"*/bin/Hostx64/x64/editbin.exe //nologo //APPCONTAINER "$P/SDL2.dll" 2>/dev/null || true
sed -i "s/ Version=\"[0-9.]*\" ProcessorArchitecture/ Version=\"$V\" ProcessorArchitecture/" "$P/AppxManifest.xml"
mkdir -p "$REPO/xbox-dist"; OUT="$REPO/xbox-dist/IkemenGOForGameVault_${V}_x64.appx"; rm -f "$OUT"
"$SDK/makeappx.exe" pack /o /d "$(cygpath -w "$P")" /p "$(cygpath -w "$OUT")" > /dev/null
cmd /c "$(cygpath -w "$ROOT/Xenia/sign_next.bat")" "$(cygpath -w "$OUT")" > /dev/null || { echo "signing failed"; exit 1; }
ls -la "$OUT" | awk '{print $5, $9}'
