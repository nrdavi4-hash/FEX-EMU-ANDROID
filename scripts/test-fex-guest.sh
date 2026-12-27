
#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SOURCE="$ROOT/native/fex/tests/guest_exit.S"
OUT="$ROOT/build/fex-guest-test"

mkdir -p "$OUT"

echo "[1/4] Verificando ferramentas"

command -v as
command -v ld
command -v readelf

if [[ ! -f "$SOURCE" ]]; then
    echo "ERRO: arquivo guest_exit.S não encontrado."
    exit 1
fi

echo "[2/4] Montando ELF x86-64"

as --64 "$SOURCE" -o "$OUT/guest_exit.o"

echo "[3/4] Ligando executável"

ld -m elf_x86_64 \
   -static \
   -e _start \
   --build-id=none \
   -o "$OUT/guest_exit" \
   "$OUT/guest_exit.o"

echo "[4/4] Validando arquitetura"

readelf -h "$OUT/guest_exit"

readelf -h "$OUT/guest_exit" |
    grep -q "Advanced Micro Devices X86-64"

echo "ELF_TEST_BUILD_OK"
echo "Arquivo: $OUT/guest_exit"
echo "ATENÇÃO: isso valida a geração do ELF, não sua execução pelo FEXCore."
