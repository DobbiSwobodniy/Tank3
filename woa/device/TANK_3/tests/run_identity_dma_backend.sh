#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DMA_OUT="/tmp/tank3-ufs-identity-dma-test"
PROBE_OUT="/tmp/tank3-ufs-probe-readonly-test"
cc -std=c11 -Wall -Wextra -Werror -I"$ROOT/tests/include" "$ROOT/edk2/Tank3ProPkg/Drivers/MtkUfsDmaIdentityBackend/MtkUfsDmaIdentityBackend.c" "$ROOT/tests/test_identity_dma_backend.c" -o "$DMA_OUT"
"$DMA_OUT"
cc -std=c11 -Wall -Wextra -Werror -I"$ROOT/tests/aarch64_include" -I"$ROOT/tests/include" "$ROOT/edk2/Tank3ProPkg/Drivers/Tank3UfsProbeDxe/Tank3UfsProbeDxe.c" "$ROOT/tests/test_ufs_probe_readonly.c" -o "$PROBE_OUT"
"$PROBE_OUT"
