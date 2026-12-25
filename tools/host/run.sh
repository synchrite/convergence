#!/bin/sh
# Compile part or all of the DOS game with the ordinary C compiler and run it on a key script.
#   tools/host/run.sh OUTDIR "KEYS..." [SEED] -- FILE.c ...
# OUTDIR gets the pictures (PNG if ImageMagick is there). FILE.c list: the sources to link besides the host
# layer; one of them must define  void host_test(void).  With no list, the whole game is built.
set -e
here="$(cd "$(dirname "$0")" && pwd)"; root="$here/../.."
out="$1"; keys="$2"; shift 2; seed=1
if [ $# -gt 0 ] && [ "$1" != "--" ]; then seed="$1"; shift; fi
[ "$1" = "--" ] && shift
mkdir -p "$out"; out="$(cd "$out" && pwd)"
[ $# -eq 0 ] && set -- "$here/t_game.c" $(ls "$root"/dos/src/*.c | grep -v '/\(main\|vid\|sys\|snd\|sintab\)\.c$')
[ -f "$here/vgafont.bin" ] || python3 -I "$here/getfont.py" "$here/vgafont.bin"
gcc -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=bounds -I"$here/fake" -I"$root/dos/src" -o "$out/game" "$here/host.c" "$root/dos/src/sintab.c" "$@" -lm
printf '%s' "$keys" > "$out/keys.scr"
( cd "$out" && HOSTFONT="$here/vgafont.bin" ASAN_OPTIONS=detect_leaks=0 ./game keys.scr "$seed" )
if command -v convert >/dev/null; then for b in "$out"/*.BMP; do [ -f "$b" ] && convert "$b" "${b%.BMP}.png" && rm "$b"; done; fi
ls "$out"
