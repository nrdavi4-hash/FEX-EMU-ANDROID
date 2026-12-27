#!/usr/bin/env bash
set -euo pipefail

ROOTFS="${FEXEMU_ROOTFS:-$HOME/fexemu/rootfs-arm64}"
BOX64="${FEXEMU_BOX64_IN_ROOTFS:-/usr/local/bin/box64}"
WINE_BIN="${FEXEMU_WINE_IN_ROOTFS:-/opt/wine-wow64/bin/wine}"
WINEBOOT_BIN="${FEXEMU_WINEBOOT_IN_ROOTFS:-/opt/wine-wow64/bin/wineboot}"
PREFIX="${FEXEMU_WINEPREFIX:-/root/.wine-wow64}"

fail() { echo "ERRO: $*" >&2; exit 1; }
command -v proot >/dev/null 2>&1 || fail "Instale PRoot no Termux."
[[ -d "$ROOTFS" ]] || fail "Rootfs ARM64 não encontrado: $ROOTFS"
[[ -x "$ROOTFS$BOX64" ]] || fail "Box64 não encontrado: $BOX64"
[[ -x "$ROOTFS$WINE_BIN" ]] || fail "Wine x86-64 WOW64 não encontrado: $WINE_BIN"
[[ -x "$ROOTFS$WINEBOOT_BIN" ]] || fail "wineboot não encontrado: $WINEBOOT_BIN"

echo "Verificando Wine WOW64 através de Box64..."
proot -0 -r "$ROOTFS" -b /dev -b /proc -b /sys -b /tmp -w /root \
  /usr/bin/env BOX64_LOG=1 WINEPREFIX="$PREFIX" WINEARCH=win64 \
  "$BOX64" "$WINE_BIN" --version

echo "Inicializando prefixo win64..."
proot -0 -r "$ROOTFS" -b /dev -b /proc -b /sys -b /tmp -w /root \
  /usr/bin/env BOX64_LOG=1 WINEPREFIX="$PREFIX" WINEARCH=win64 \
  "$BOX64" "$WINEBOOT_BIN" -u

echo "Wine respondeu e o prefixo foi inicializado. Isso ainda não valida jogos ou aceleração gráfica."
