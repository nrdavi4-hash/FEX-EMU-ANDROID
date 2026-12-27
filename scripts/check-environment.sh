#!/usr/bin/env bash
set -euo pipefail
for t in git cmake ninja; do command -v "$t" >/dev/null || { echo "Falta: $t"; exit 1; }; done
echo "Ferramentas básicas encontradas. Configure Android SDK/NDK separadamente."
