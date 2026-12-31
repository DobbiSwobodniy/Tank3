#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
DRIVER="$ROOT/woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe"
OUT="${TMPDIR:-/tmp}/tank3pro-ufs-dma-test"
cc -std=c11 -Wall -Wextra -Werror -DUFS_DMA_HOST_TEST -DMDE_CPU_LITTLE_ENDIAN -I"$ROOT/tools/host_test/include" -I"$DRIVER" "$DRIVER/MtkUfsDma.c" "$ROOT/tools/host_test/test_ufs_dma.c" -o "$OUT"
"$OUT"
MAP_OUT="${TMPDIR:-/tmp}/tank3pro-ufs-dma-map-test"
cc -std=c11 -Wall -Wextra -Werror -DUFS_DMA_HOST_TEST -DMDE_CPU_LITTLE_ENDIAN -I"$ROOT/tools/host_test/include" -I"$DRIVER" "$DRIVER/MtkUfsDmaMap.c" "$ROOT/tools/host_test/test_dma_map.c" -o "$MAP_OUT"
"$MAP_OUT"
