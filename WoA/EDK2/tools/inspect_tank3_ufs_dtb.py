#!/usr/bin/env python3
"""Inspect the UFS node in a Tank3 Android vendor_boot v4 image (stdlib only).

CI asserts the Android 16 UFS resource and RTFF/MCQ flags from the stock release.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
from pathlib import Path

VENDOR_BOOT_MAGIC = b"VNDRBOOT"
DT_TABLE_MAGIC = 0xD7B7AB1E
FDT_MAGIC = 0xD00DFEED
FDT_BEGIN_NODE, FDT_END_NODE, FDT_PROP, FDT_NOP, FDT_END = 1, 2, 3, 4, 9
UFS_PATH = "/soc/ufshci@112b0000"


def le32(data: bytes, off: int) -> int:
    return struct.unpack_from("<I", data, off)[0]


def be32(data: bytes, off: int) -> int:
    return struct.unpack_from(">I", data, off)[0]


def align(value: int, alignment: int) -> int:
    return (value + alignment - 1) & ~(alignment - 1)


def parse_fdt(blob: bytes):
    if len(blob) < 40 or be32(blob, 0) != FDT_MAGIC:
        raise ValueError("Invalid FDT blob")
    (_, total, struct_off, strings_off, _rsv_off, _version, _last,
     _bootcpu, strings_size, struct_size) = struct.unpack_from(">10I", blob, 0)
    if total > len(blob) or struct_off + struct_size > total or strings_off + strings_size > total:
        raise ValueError("FDT offsets exceed blob bounds")
    strings = blob[strings_off:strings_off + strings_size]
    block = blob[struct_off:struct_off + struct_size]
    root, stack, pos = None, [], 0
    while pos + 4 <= len(block):
        token = be32(block, pos)
        pos += 4
        if token == FDT_BEGIN_NODE:
            end = block.find(b"\0", pos)
            if end < 0:
                raise ValueError("Unterminated FDT node name")
            name = block[pos:end].decode("utf-8", "replace")
            pos = align(end + 1, 4)
            node = {"name": name, "props": {}, "children": []}
            if stack:
                stack[-1]["children"].append(node)
            else:
                root = node
            stack.append(node)
        elif token == FDT_END_NODE:
            if not stack:
                raise ValueError("Unbalanced FDT END_NODE")
            stack.pop()
        elif token == FDT_PROP:
            if not stack or pos + 8 > len(block):
                raise ValueError("Malformed FDT property")
            length, name_off = struct.unpack_from(">II", block, pos)
            pos += 8
            if name_off >= len(strings) or pos + length > len(block):
                raise ValueError("FDT property out of bounds")
            end = strings.find(b"\0", name_off)
            if end < 0:
                raise ValueError("Unterminated FDT property name")
            name = strings[name_off:end].decode("utf-8", "replace")
            stack[-1]["props"][name] = block[pos:pos + length]
            pos = align(pos + length, 4)
        elif token == FDT_NOP:
            continue
        elif token == FDT_END:
            break
        else:
            raise ValueError(f"Unknown FDT token 0x{token:x}")
    if root is None:
        raise ValueError("FDT has no root node")
    return root, total


def find_node(root, path):
    current = root
    for part in [p for p in path.split("/") if p]:
        current = next((n for n in current["children"] if n["name"] == part), None)
        if current is None:
            return None
    return current


def all_nodes(root):
    yield root
    for child in root["children"]:
        yield from all_nodes(child)


def cells(raw):
    if raw is None:
        return None
    if len(raw) % 4:
        return {"raw_hex": raw.hex()}
    return [be32(raw, i) for i in range(0, len(raw), 4)]


def strings(raw):
    if raw is None:
        return None
    return [x.decode("utf-8", "replace") for x in raw.rstrip(b"\0").split(b"\0")]


def phandle_map(root):
    result = {}
    for node in all_nodes(root):
        raw = node["props"].get("phandle") or node["props"].get("linux,phandle")
        if raw and len(raw) >= 4:
            result[be32(raw, 0)] = node
    return result


def provider_ref(phandles, handle):
    node = phandles.get(handle)
    if not node:
        return {"phandle": f"0x{handle:x}", "node": None}
    p = node["props"]
    return {
        "phandle": f"0x{handle:x}",
        "node": node["name"],
        "compatible": strings(p.get("compatible")),
        "reg_cells": cells(p.get("reg")),
    }


def parse_vendor_boot(path: Path):
    data = path.read_bytes()
    if len(data) < 2136 or data[:8] != VENDOR_BOOT_MAGIC:
        raise ValueError("Input is not a valid vendor_boot image")
    version, page_size, ramdisk_size = le32(data, 8), le32(data, 12), le32(data, 24)
    if version < 4:
        raise ValueError(f"Expected vendor_boot v4+, found v{version}")
    dtb_size = le32(data, 2100)
    dtb_off = align(page_size + ramdisk_size, page_size)
    if not page_size or dtb_off + dtb_size > len(data):
        raise ValueError("vendor_boot DTB range is invalid")
    table = data[dtb_off:dtb_off + dtb_size]
    if len(table) < 32 or be32(table, 0) != DT_TABLE_MAGIC:
        raise ValueError("vendor_boot DTB is not a MediaTek dt_table")
    (magic, total, header_size, entry_size, count,
     entries_off, table_page_size, table_version) = struct.unpack_from(">8I", table, 0)
    if total > len(table) or entry_size < 8 or count < 1:
        raise ValueError("Invalid DT table header")
    fdt_size, fdt_off = struct.unpack_from(">II", table, entries_off)
    if fdt_off + fdt_size > total:
        raise ValueError("DT table entry exceeds table bounds")
    fdt_blob = table[fdt_off:fdt_off + fdt_size]
    root, fdt_total = parse_fdt(fdt_blob)
    info = {
        "vendor_boot_size_bytes": len(data),
        "vendor_boot_version": version,
        "page_size": page_size,
        "vendor_ramdisk_size": ramdisk_size,
        "dtb_offset_in_vendor_boot": dtb_off,
        "dtb_container_size": dtb_size,
        "dtb_container_sha256": hashlib.sha256(table).hexdigest(),
        "dt_table": {
            "magic": f"0x{magic:08x}", "total_size": total,
            "header_size": header_size, "entry_size": entry_size,
            "entry_count": count, "entries_offset": entries_off,
            "page_size": table_page_size, "version": table_version,
        },
        "fdt_entry_size": fdt_size,
        "fdt_total_size": fdt_total,
        "fdt_sha256": hashlib.sha256(fdt_blob).hexdigest(),
    }
    return root, info


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vendor_boot", type=Path)
    args = parser.parse_args()
    root, image = parse_vendor_boot(args.vendor_boot)
    ufs = find_node(root, UFS_PATH)
    if ufs is None:
        raise SystemExit(f"UFS node not found: {UFS_PATH}")
    p = ufs["props"]
    reg, irq = cells(p.get("reg")) or [], cells(p.get("interrupts")) or []
    clocks, resets = cells(p.get("clocks")) or [], cells(p.get("resets")) or []
    phandles = phandle_map(root)
    clock_pairs = [{"provider": provider_ref(phandles, clocks[i]), "id": clocks[i + 1]}
                   for i in range(0, len(clocks) - 1, 2)]
    reset_pairs = [{"provider": provider_ref(phandles, resets[i]), "id": resets[i + 1]}
                   for i in range(0, len(resets) - 1, 2)]
    result = {
        "image": image,
        "ufs": {
            "path": UFS_PATH,
            "compatible": strings(p.get("compatible")),
            "reg_cells": reg,
            "interrupt_cells": irq,
            "gsiv_candidate": irq[1] + 32 if len(irq) >= 3 and irq[0] == 0 else None,
            "interrupt_trigger": "level-high" if len(irq) >= 3 and irq[2] == 4 else "review-required",
            "clock_names": strings(p.get("clock-names")),
            "clocks": clock_pairs,
            "reset_names": strings(p.get("reset-names")),
            "resets": reset_pairs,
            "power_domains": cells(p.get("power-domains")),
            "iommus": cells(p.get("iommus")),
            "has_dma_coherent": "dma-coherent" in p,
            "flags": sorted(k for k in p if k.startswith("mediatek,")),
        },
    }
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
