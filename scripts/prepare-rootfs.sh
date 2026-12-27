#!/usr/bin/env bash
set -euo pipefail

# Execute only on a native ARM64 Linux host (e.g. an ARM64 GitHub runner).
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${OUT:-$ROOT/out}"
ROOTFS="$OUT/rootfs-arm64"
SUITE="${DEBIAN_SUITE:-bookworm}"
MIRROR="${DEBIAN_MIRROR:-http://deb.debian.org/debian}"

if [[ "$(uname -m)" != "aarch64" ]]; then
  echo "Este script exige host Linux ARM64 nativo." >&2
  exit 1
fi
command -v debootstrap >/dev/null || { echo "Instale debootstrap." >&2; exit 1; }
command -v proot >/dev/null || echo "Aviso: proot não instalado no host; instale-o no Termux para usar o rootfs."

mkdir -p "$OUT"
sudo debootstrap --arch=arm64 --variant=minbase "$SUITE" "$ROOTFS" "$MIRROR"

sudo chroot "$ROOTFS" /usr/bin/env DEBIAN_FRONTEND=noninteractive apt-get update
sudo chroot "$ROOTFS" /usr/bin/env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
  ca-certificates locales bash coreutils file xz-utils python3 \
  libstdc++6 libgcc-s1 libc6 libz1 libvulkan1 \
  libgl1 libegl1 libx11-6 libxext6 libxrender1 libxfixes3 \
  libxcursor1 libxi6 libxrandr2 libxinerama1 libxkbcommon0 \
  libasound2 libpulse0 libsdl2-2.0-0

sudo chroot "$ROOTFS" /usr/sbin/locale-gen en_US.UTF-8 || true
sudo chroot "$ROOTFS" /usr/bin/apt-get clean
echo "Rootfs ARM64 preparado em: $ROOTFS"
