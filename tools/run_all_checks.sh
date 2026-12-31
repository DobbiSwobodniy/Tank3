#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "$ROOT"
sh tools/host_test/run.sh
sh tools/host_test/cross_compile_aarch64.sh
python3 tools/audit_v25_dma_queue_address.py
