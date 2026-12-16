#!/bin/bash
# Game Vault (Xbox): official build (FFmpeg + lib/), then ikemen.dll, then the host app. From Git Bash.
cd "$(dirname "$0")/.."
export PATH=/c/msys64/ucrt64/bin:/c/msys64/usr/bin:$PATH
/c/msys64/usr/bin/bash.exe -c 'export CI=1 TMP=/tmp TEMP=/tmp MSYSTEM=UCRT64 GOROOT=C:/msys64/ucrt64/lib/go GOPATH=C:/Users/GamerDad/go GOMODCACHE=C:/Users/GamerDad/go/pkg/mod GOCACHE=C:/Users/GamerDad/AppData/Local/go-build; '"${SKIP_OFFICIAL:+:}"' bash build/build.sh && bash xbox/build_dll.sh' || exit 1
/c/Windows/System32/cmd.exe //c "$(cygpath -w xbox/host/build_host.bat)" | tail -1
