#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ROOTFS="${ROOTFS:-$ROOT/out/rootfs-arm64}"
SRC="$ROOT/native/third_party/box64"
if [[ ! -f "$SRC/CMakeLists.txt" || ! -d "$ROOTFS" ]]; then
  echo "Box64 ou rootfs ausente. Execute init-submodules.sh e prepare-rootfs.sh." >&2
  exit 1
fi
if [[ "$(uname -m)" != "aarch64" ]]; then
  echo "A compilação deve ocorrer em host ARM64." >&2
  exit 1
fi

sudo cp -a "$SRC" "$ROOTFS/tmp/box64-src"
sudo chroot "$ROOTFS" /bin/bash -euc '
  export DEBIAN_FRONTEND=noninteractive
  apt-get update
  apt-get install -y --no-install-recommends build-essential cmake ninja-build git
  cmake -S /tmp/box64-src -B /tmp/box64-build -G Ninja \
    -DARM64=ON -DARM_DYNAREC=ON -DBOX32=ON -DBAD_SIGNAL=ON \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
  cmake --build /tmp/box64-build --parallel 2
  cmake --install /tmp/box64-build
  rm -rf /tmp/box64-src /tmp/box64-build /var/lib/apt/lists/*
  apt-get purge -y build-essential cmake ninja-build git
  apt-get autoremove -y
  apt-get clean
'
sudo test -x "$ROOTFS/usr/local/bin/box64"
echo "Box64 compilado dentro do rootfs Debian ARM64: $ROOTFS/usr/local/bin/box64"
