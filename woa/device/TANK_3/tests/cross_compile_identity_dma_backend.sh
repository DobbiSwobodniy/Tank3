#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="/tmp/tank3-ufs-identity-dma-aarch64.o"
PROBE_OUT="/tmp/tank3-ufs-probe-aarch64.o"
clang --target=aarch64-none-elf -ffreestanding -std=c11 -Wall -Wextra -Werror -I"$ROOT/tests/aarch64_include" -I"$ROOT/tests/include" -c "$ROOT/edk2/Tank3ProPkg/Drivers/MtkUfsDmaIdentityBackend/MtkUfsDmaIdentityBackend.c" -o "$OUT"
clang --target=aarch64-none-elf -ffreestanding -std=c11 -Wall -Wextra -Werror -I"$ROOT/tests/aarch64_include" -I"$ROOT/tests/include" -c "$ROOT/edk2/Tank3ProPkg/Drivers/Tank3UfsProbeDxe/Tank3UfsProbeDxe.c" -o "$PROBE_OUT"
file "$OUT" "$PROBE_OUT"
