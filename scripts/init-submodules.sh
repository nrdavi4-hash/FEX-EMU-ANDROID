#!/usr/bin/env bash
set -euo pipefail
git submodule update --init --recursive
PIN=e2738036495d00516e805ff6430075d83ec78b87
if [ -d native/third_party/box64/.git ]; then git -C native/third_party/box64 fetch origin "$PIN"; git -C native/third_party/box64 checkout --detach "$PIN"; fi
