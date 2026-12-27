#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

git submodule sync --recursive
git submodule update --init --recursive

BOX64_EXPECTED="e2738036495d00516e805ff6430075d83ec78b87"
FEX_EXPECTED="7a1cbc1257ac92980b51d440840c9d8eaf8575c3"

BOX64_ACTUAL="$(git -C native/third_party/box64 rev-parse HEAD)"
FEX_ACTUAL="$(git -C native/third_party/FEX rev-parse HEAD)"

if [[ "$BOX64_ACTUAL" != "$BOX64_EXPECTED" ]]; then
  echo "Erro: Box64 está em $BOX64_ACTUAL; esperado $BOX64_EXPECTED" >&2
  exit 1
fi
if [[ "$FEX_ACTUAL" != "$FEX_EXPECTED" ]]; then
  echo "Erro: FEX está em $FEX_ACTUAL; esperado $FEX_EXPECTED" >&2
  exit 1
fi

echo "Submódulos sincronizados:"
echo "  Box64: $BOX64_ACTUAL"
echo "  FEX:   $FEX_ACTUAL"
