#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BOX64_DIR="$ROOT/native/third_party/box64"
BUILD_DIR="$BOX64_DIR/build-arm64-linux"
JOBS="${JOBS:-2}"

if [[ ! -f "$BOX64_DIR/CMakeLists.txt" ]]; then
  echo "Box64 não encontrado. Execute primeiro: bash scripts/init-submodules.sh" >&2
  exit 1
fi
if [[ "$(uname -m)" != "aarch64" && "$(uname -m)" != "arm64" ]]; then
  echo "Este script deve rodar em um ambiente Linux ARM64 (aarch64), não no host atual." >&2
  exit 1
fi
if ! command -v cmake >/dev/null 2>&1 || ! command -v ninja >/dev/null 2>&1; then
  echo "Instale cmake e ninja no Linux ARM64 antes de continuar." >&2
  exit 1
fi

echo "Configurando Box64 para Linux ARM64 + DynaRec..."
echo "ATENÇÃO: compile dentro de uma distro Linux ARM64 com glibc (por exemplo, PRoot)."
cmake -S "$BOX64_DIR" -B "$BUILD_DIR" -G Ninja \
  -DARM64=ON \
  -DARM_DYNAREC=ON \
  -DBAD_SIGNAL=ON \
  -DCMAKE_BUILD_TYPE=Release

cmake --build "$BUILD_DIR" --parallel "$JOBS"
echo
echo "Build concluído. Binário esperado: $BUILD_DIR/box64"
echo "Este binário é para o ambiente Linux ARM64; ainda não é um runtime Android pronto."
