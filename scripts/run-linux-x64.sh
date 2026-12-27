#!/usr/bin/env bash
set -euo pipefail

# Launch an x86-64 Linux ELF through Box64 inside an ARM64 glibc rootfs.
ROOTFS="${FEXEMU_ROOTFS:-$HOME/fexemu/rootfs-arm64}"
BOX64_IN_ROOTFS="${FEXEMU_BOX64_IN_ROOTFS:-/usr/local/bin/box64}"
HOST_HOME="${FEXEMU_HOST_HOME:-$HOME}"

fail() { echo "ERRO: $*" >&2; exit 1; }
command -v proot >/dev/null 2>&1 || fail "PRoot não encontrado no host Android/Termux."
[[ -d "$ROOTFS" ]] || fail "Rootfs não encontrado: $ROOTFS"
[[ -x "$ROOTFS$BOX64_IN_ROOTFS" ]] || fail "Box64 não executável no rootfs: $BOX64_IN_ROOTFS"
[[ $# -ge 1 ]] || fail "Uso: $0 /host-home/caminho/programa-x86_64 [argumentos...]"

# Accept only an absolute path inside the guest or a path below /host-home.
ELF="$1"; shift
[[ "$ELF" = /* ]] || fail "Informe o caminho absoluto do ELF dentro do rootfs."
[[ -e "$ROOTFS$ELF" ]] || [[ "$ELF" == /host-home/* ]] || fail "Arquivo não encontrado no rootfs: $ELF"

exec proot -0 -r "$ROOTFS" \
  -b /dev -b /proc -b /sys -b /tmp \
  -b "$HOST_HOME:/host-home" \
  -w /root \
  /usr/bin/env BOX64_LOG="${BOX64_LOG:-1}" "$BOX64_IN_ROOTFS" "$ELF" "$@"
