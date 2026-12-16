#!/bin/bash
# gvrun.sh <label> [seconds=40] [game name]: on the SERIES X, Game Vault starts a MUGEN game (autoplay hook), then a
# screenshot and the host's start log. Out: ikemen-gv-src/xbox/out/<label>_*
cd /c/Users/GamerDad/XboxEmu; export MSYS_NO_PATHCONV=1 XB_HOST=192.168.1.70
PY=/c/Users/GamerDad/AppData/Local/Programs/Python/Python312/python.exe; X="$PY -I XemuUWP/tools/xb.py"; O=ikemen-gv-src/xbox/out
L=$1; SECS=${2:-40}; AP=${3:-Ikemen Test}
for f in GamerDad.IkemenGOForGameVault GamerDad.GameVault; do XB_FAMILY=$f $X stop >/dev/null 2>&1; done; sleep 3
XB_FAMILY=GamerDad.GameVault $X launch >/dev/null; sleep 25
printf '%s' "$AP" > $O/autoplay.txt
XB_FAMILY=GamerDad.GameVault XB_DIR=/LocalState $X put "$(cygpath -w $O/autoplay.txt)" >/dev/null
sleep $SECS
echo "running: $(XB_FAMILY='*' $X procs | grep -ic 'IkemenGv.exe')"
$X shot "$(cygpath -w $O/${L}.png)" >/dev/null 2>&1
XB_FAMILY=GamerDad.IkemenGOForGameVault XB_DIR=/LocalState/Ikemen $X get ikemen_start.txt "$(cygpath -w $O/${L}_log.txt)" >/dev/null 2>&1
grep -v 'link:' $O/${L}_log.txt | tail -${TAILN:-15} | cut -c1-200
