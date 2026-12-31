#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/tank3-ufs-identity-dma-test"
cc -std=c11 -Wall -Wextra -Werror -I"$ROOT/tests/include" "$ROOT/edk2/Tank3ProPkg/Drivers/MtkUfsDmaIdentityBackend/MtkUfsDmaIdentityBackend.c" "$ROOT/tests/test_identity_dma_backend.c" -o "$OUT"
"$OUT"
