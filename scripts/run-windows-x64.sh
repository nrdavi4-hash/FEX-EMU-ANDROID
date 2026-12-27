#!/usr/bin/env bash
set -euo pipefail

# Runs a Windows x86-64 PE executable with an externally installed Wine WOW64 build.
ROOTFS="${FEXEMU_ROOTFS:-$HOME/fexemu/rootfs-arm64}"
BOX64_IN_ROOTFS="${FEXEMU_BOX64_IN_ROOTFS:-/usr/local/bin/box64}"
WINE_IN_ROOTFS="${FEXEMU_WINE_IN_ROOTFS:-/opt/wine-wow64/bin/wine}"
HOST_HOME="${FEXEMU_HOST_HOME:-$HOME}"
WINEPREFIX_IN_ROOTFS="${FEXEMU_WINEPREFIX:-/root/.wine-wow64}"

fail() { echo "ERRO: $*" >&2; exit 1; }
command -v proot >/dev/null 2>&1 || fail "PRoot não encontrado no host Android/Termux."
[[ -d "$ROOTFS" ]] || fail "Rootfs não encontrado: $ROOTFS"
[[ -x "$ROOTFS$BOX64_IN_ROOTFS" ]] || fail "Box64 não encontrado no rootfs."
[[ -x "$ROOTFS$WINE_IN_ROOTFS" ]] || fail "Wine WOW64 x86-64 não instalado em $WINE_IN_ROOTFS. Veja docs/WINE_WOW64.md."
[[ $# -ge 1 ]] || fail "Uso: $0 /host-home/jogo.exe [argumentos...]"

EXE="$1"; shift
[[ "$EXE" == /host-home/* ]] || fail "O executável deve estar em /host-home/ (pasta compartilhada com o host)."
[[ -f "$ROOTFS$EXE" ]] || fail "Executável não encontrado: $EXE"

exec proot -0 -r "$ROOTFS" \
  -b /dev -b /proc -b /sys -b /tmp \
  -b "$HOST_HOME:/host-home" \
  -w /root \
  /usr/bin/env BOX64_LOG="${BOX64_LOG:-1}" WINEPREFIX="$WINEPREFIX_IN_ROOTFS" \
  "$BOX64_IN_ROOTFS" "$WINE_IN_ROOTFS" "$EXE" "$@"
