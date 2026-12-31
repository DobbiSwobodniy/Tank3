#!/usr/bin/env python3
"""Static fail-closed policy audit for the Tank 3 Pro UFS bring-up."""

from __future__ import annotations

import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]

FILES = {
    "probe": ROOT / "WoA/Drivers/MtkUfsProbeDxe/MtkUfsProbeDxe.c",
    "platform": ROOT / "WoA/Windows/mtkufs_tank3_platform.h",
    "miniport": ROOT / "WoA/Windows/MediaTekWOA/mtkufs_tank3.c",
    "acpi": ROOT / "WoA/EDK2/Acpi/Tank3Ufs.asl",
}

def read(name: str) -> str:
    path = FILES[name]
    if not path.is_file():
        raise SystemExit(f"required source missing: {path}")
    return path.read_text(encoding="utf-8")

def require_macro(source: str, name: str, expected: str) -> None:
    match = re.search(rf"^\s*#\s*define\s+{re.escape(name)}\s+([^\s/]+)", source, re.M)
    if not match or match.group(1) != expected:
        raise SystemExit(f"{name} must remain {expected}; found {match.group(1) if match else 'missing'}")

def strip_c_comments(source: str) -> str:
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.S)
    source = re.sub(r"//.*", "", source)
    return source

def main() -> None:
    src = {name: read(name) for name in FILES}
    require_macro(src["probe"], "TANK3_UFS_HCI_MMIO_PREINITIALIZED", "0")
    require_macro(src["miniport"], "TANK3_ENABLE_CONTROLLER_HANDOFF", "0")

    platform = src["platform"]
    for macro in (
        "TANK3_UFS_ENABLE_DMA",
        "TANK3_UFS_ENABLE_TRANSFER_DOORBELL",
        "TANK3_UFS_ENABLE_WRITE_COMMANDS",
        "TANK3_UFS_ENABLE_CONTROLLER_RESET",
        "TANK3_UFS_ENABLE_GPT_VIRTUALIZATION",
        "TANK3_UFS_ALLOW_HARDCODED_MMIO",
    ):
        require_macro(platform, macro, "0")

    acpi = src["acpi"]
    if not re.search(r"Method\s*\(\s*_STA\s*,\s*0.*?Return\s*\(\s*Zero\s*\)", acpi, re.S):
        raise SystemExit("ACPI UFS _STA must keep returning Zero")

    # Strip comments before checking executable statements.
    probe_code = strip_c_comments(src["probe"])
    forbidden = (
        r"\bMmio(?:Read|Write)\d+\s*\(",
        r"\bArmCallSmc\s*\(",
        r"\barm_smccc_smc\s*\(",
        r"\bIo(?:Read|Write)\d+\s*\(",
        r"\bAllocatePages\s*\(",
    )
    for pattern in forbidden:
        if re.search(pattern, probe_code):
            raise SystemExit(f"probe contains forbidden hardware/DMA operation: {pattern}")

    result = {
        "status": "pass",
        "policy": "fail-closed",
        "assertions": [
            "UEFI probe does not access UFS MMIO, SMC, reset, clocks, or DMA",
            "Storport controller handoff remains disabled",
            "DMA, doorbell, writes, reset, GPT virtualization, and hardcoded MMIO remain disabled",
            "ACPI _STA remains Zero",
        ],
        "sha256": {
            name: hashlib.sha256(path.read_bytes()).hexdigest()
            for name, path in FILES.items()
        },
    }
    print(json.dumps(result, indent=2))

if __name__ == "__main__":
    main()
