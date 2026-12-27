#!/usr/bin/env bash
set -euo pipefail

ROOTFS="${FEXEMU_ROOTFS:-$HOME/fexemu/rootfs-arm64}"
BOX64="${FEXEMU_BOX64:-/usr/local/bin/box64}"
WINE="${FEXEMU_WINE:-/opt/wine/bin/wine}"
if ! command -v proot >/dev/null 2>&1; then
  echo "PRoot não encontrado. Instale-o no Termux." >&2
  exit 127
fi
if [[ ! -x "$ROOTFS$BOX64" ]]; then
  echo "Box64 não encontrado dentro do rootfs." >&2
  exit 127
fi
if [[ ! -x "$ROOTFS$WINE" ]]; then
  echo "Wine x86_64 WOW64 não encontrado em $ROOTFS$WINE." >&2
  echo "Instale uma distribuição Wine x86_64 WOW64 compatível no rootfs." >&2
  exit 127
fi
if [[ $# -lt 1 ]]; then
  echo "Uso: $0 /host-home/arquivo.exe [argumentos...]" >&2
  exit 2
fi

exec proot -0 -r "$ROOTFS" \
  -b /dev -b /proc -b /sys -b /tmp \
  -b "$HOME:/host-home" \
  -w /root \
  /usr/bin/env BOX64_LOG=1 WINEPREFIX=/root/.wine \
  "$BOX64" "$WINE" "$@"
