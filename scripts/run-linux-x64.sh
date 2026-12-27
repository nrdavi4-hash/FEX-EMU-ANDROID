#!/usr/bin/env bash
set -euo pipefail

# Run this from Termux after installing proot and extracting the rootfs.
ROOTFS="${FEXEMU_ROOTFS:-$HOME/fexemu/rootfs-arm64}"
BOX64="${FEXEMU_BOX64:-/usr/local/bin/box64}"

if ! command -v proot >/dev/null 2>&1; then
  echo "PRoot não encontrado. Instale-o no Termux." >&2
  exit 127
fi
if [[ ! -x "$ROOTFS$BOX64" ]]; then
  echo "Box64 não encontrado em $ROOTFS$BOX64." >&2
  echo "Compile/instale o Box64 no rootfs antes de executar." >&2
  exit 127
fi
if [[ $# -lt 1 ]]; then
  echo "Uso: $0 /caminho/no/rootfs/programa-x86_64 [argumentos...]" >&2
  exit 2
fi

exec proot -0 -r "$ROOTFS" \
  -b /dev -b /proc -b /sys -b /tmp \
  -b "$HOME:/host-home" \
  -w /root \
  /usr/bin/env BOX64_LOG=1 "$BOX64" "$@"
