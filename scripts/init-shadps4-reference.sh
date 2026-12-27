#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

EXPECTED="cc8e0583ecf37cfe1f6c48934e055ba8bda1196c"
PATH_IN_REPO="native/third_party/shadPS4-reference"

git submodule sync -- "$PATH_IN_REPO"
git submodule update --init --depth 1 -- "$PATH_IN_REPO"

ACTUAL="$(git -C "$PATH_IN_REPO" rev-parse HEAD)"
if [[ "$ACTUAL" != "$EXPECTED" ]]; then
  echo "Erro: shadPS4 está em $ACTUAL; esperado $EXPECTED" >&2
  exit 1
fi

echo "shadPS4 de referência clonado em:"
echo "  $PATH_IN_REPO"
echo "  commit: $ACTUAL"
echo
echo "ATENÇÃO: este código é uma referência de portabilidade, não um backend Android pronto."
