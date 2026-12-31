#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
DRIVER="$ROOT/woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe"
OUT="${TMPDIR:-/tmp}/MtkUfsDma-aarch64.o"
clang --target=aarch64-none-elf -ffreestanding -fno-builtin -std=c11 -Wall -Wextra -Werror -DUFS_DMA_HOST_TEST -DMDE_CPU_LITTLE_ENDIAN -I"$ROOT/tools/host_test/include" -I"$DRIVER" -c "$DRIVER/MtkUfsDma.c" -o "$OUT"
file "$OUT"
clang --target=aarch64-none-elf -ffreestanding -fno-builtin -std=c11 -Wall -Wextra -Werror -DUFS_DMA_HOST_TEST -DMDE_CPU_LITTLE_ENDIAN -I"$ROOT/tools/host_test/include" -I"$DRIVER" -c "$DRIVER/MtkUfsDmaMap.c" -o "${OUT%.o}-map.o"
file "${OUT%.o}-map.o"
SIP_OUT="${TMPDIR:-/tmp}/MtkUfsSipLib-aarch64.o"
clang --target=aarch64-none-elf -ffreestanding -fno-builtin -std=c11 -Wall -Wextra -Werror -I"$ROOT/tools/host_test/include" -I"$ROOT/woa/device/TANK_3/edk2/Tank3ProPkg/Include" -c "$ROOT/woa/device/TANK_3/edk2/Tank3ProPkg/Library/MtkUfsSipLib/MtkUfsSipLib.c" -o "$SIP_OUT"
file "$SIP_OUT"
