#!/usr/bin/env python3
"""Offline verifier for the RpUVAnim patch sites in GTA:SA v2.10 libGTASA.so.

Checks that every word Patches::preApply() is about to overwrite still holds the
exact engine instruction the patch was measured against, for both ABIs:

  arm64-v8a    RpUVAnimParamKeyFrameApply 0x25E568   6 read-base sites
               RpMaterialUVAnimApplyUpdate 0x25F2FC  6 read-base sites
               RtAnimInterpolatorAddAnimTime / SetCurrentAnim flag tests (2 nops)
  armeabi-v7a  the same two flag tests only (ARM32 has no read-base defect)

The addresses below are derived from Addr.h the same way Patches.cpp derives them
(symbol base + intra-function delta), so a change in one place shows up here as a
mismatch instead of a silent .text corruption on a different engine build.

Zero third-party dependencies (stdlib `struct` only).

Examples:
  python tools/engine/verify_uvanim.py
  python tools/engine/verify_uvanim.py --abi arm64
  python tools/engine/verify_uvanim.py --quiet        # summary line only
"""

from __future__ import annotations

import argparse
import os
import struct
import sys
from dataclasses import dataclass

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SO_PATHS = {
    "arm64": os.path.join(REPO, "app", "src", "main", "jniLibs", "arm64-v8a", "libGTASA.so"),
    "arm32": os.path.join(REPO, "app", "src", "main", "jniLibs", "armeabi-v7a", "libGTASA.so"),
}

PT_LOAD = 1

# Must stay in sync with Addr.h
A64_PARAM_APPLY = 0x25E568
A64_APPLY_UPDATE = 0x25F2FC
A64_GATE_ADD_ANIM_TIME = 0x288874
A64_GATE_SET_CURRENT_ANIM = 0x28850C
A32_GATE_ADD_ANIM_TIME = 0x1EB5E8
A32_GATE_SET_CURRENT_ANIM = 0x1EB318

A64_NOP = 0xD503201F


@dataclass
class Site:
    addr: int
    orig: int
    repl: int
    note: str


SITES = {
    "arm64": [
        Site(A64_PARAM_APPLY + 0x30, 0xB9401268, 0xB9401668, "ldr w8,[x19,#0x14]  was #0x10"),
        Site(A64_PARAM_APPLY + 0x38, 0xB9401A68, 0xB9401E68, "ldr w8,[x19,#0x1C]  was #0x18"),
        Site(A64_PARAM_APPLY + 0x44, 0xB9401668, 0xB9401A68, "ldr w8,[x19,#0x18]  was #0x14"),
        Site(A64_PARAM_APPLY + 0x54, 0xB9401E68, 0xB9402268, "ldr w8,[x19,#0x20]  was #0x1C"),
        Site(A64_PARAM_APPLY + 0x5C, 0xB9402268, 0xB9402668, "ldr w8,[x19,#0x24]  was #0x20"),
        Site(A64_PARAM_APPLY + 0x80, 0xBD400E60, 0xBD401260, "ldr s0,[x19,#0x10]  was #0x0C  rotation"),
        Site(A64_APPLY_UPDATE + 0x1A0, 0xB94012C8, 0xB94016C8, "ldr w8,[x22,#0x14]  was #0x10"),
        Site(A64_APPLY_UPDATE + 0x1A8, 0xB9401AC8, 0xB9401EC8, "ldr w8,[x22,#0x1C]  was #0x18"),
        Site(A64_APPLY_UPDATE + 0x1B0, 0xB94016C8, 0xB9401AC8, "ldr w8,[x22,#0x18]  was #0x14"),
        Site(A64_APPLY_UPDATE + 0x1C4, 0xB9401EC8, 0xB94022C8, "ldr w8,[x22,#0x20]  was #0x1C"),
        Site(A64_APPLY_UPDATE + 0x1CC, 0xB94022C8, 0xB94026C8, "ldr w8,[x22,#0x24]  was #0x20"),
        Site(A64_APPLY_UPDATE + 0x1EC, 0xBD400EC0, 0xBD4012C0, "ldr s0,[x22,#0x10]  was #0x0C  rotation"),
        Site(A64_GATE_ADD_ANIM_TIME, 0x340006E8, A64_NOP, "cbz w8 -> nop (AddAnimTime gate)"),
        Site(A64_GATE_SET_CURRENT_ANIM, 0x34000269, A64_NOP, "cbz w9 -> nop (SetCurrentAnim gate)"),
    ],
    # Thumb-16 tests, patched as one aligned 32-bit word: low half becomes 0xBF00 (nop),
    # high half re-emits the following shipped instruction unchanged.
    "arm32": [
        Site(A32_GATE_SET_CURRENT_ANIM, 0xF8DAB1B8, 0xF8DABF00, "cbz r0 -> nop, keep 0xF8DA (ldr.w r0,[r10,#0x28])"),
        Site(A32_GATE_ADD_ANIM_TIME, 0x6868D04E, 0x6868BF00, "beq -> nop, keep 0x6868 ldr"),
    ],
}


def check_repl_invariants() -> int:
    """Validate how each arm32 site transforms the word it overwrites.

    Each arm32 site rewrites one aligned 32-bit word: the low half becomes a
    Thumb nop (0xBF00) and the high half must re-emit the shipped instruction
    halfword *verbatim*. Checking only `orig` against the file cannot catch a
    byte-swapped high half, because the file side stays correct while the
    payload silently decodes as a different instruction -- exactly the failure
    that turned `ldr.w r0,[r10,#0x28]` (F8DA 0028) into `bge` + `movs`.
    """
    failures = 0
    for site in SITES["arm32"]:
        low = site.repl & 0xFFFF
        kept = (site.repl >> 16) & 0xFFFF
        shipped = (site.orig >> 16) & 0xFFFF
        if low != 0xBF00:
            print("  arm32 0x%X  repl low half 0x%04X is not a Thumb nop (0xBF00)" % (site.addr, low))
            failures += 1
        if kept != shipped:
            print("  arm32 0x%X  repl keeps 0x%04X but the shipped halfword is 0x%04X (byte order?)" % (
                site.addr, kept, shipped))
            failures += 1
    return failures


def load_segments(path: str):
    with open(path, "rb") as fh:
        data = fh.read()
    if data[:4] != b"\x7fELF":
        raise ValueError("%s is not an ELF file" % path)
    is64 = data[4] == 2
    if is64:
        phoff = struct.unpack_from("<Q", data, 0x20)[0]
        phentsize = struct.unpack_from("<H", data, 0x36)[0]
        phnum = struct.unpack_from("<H", data, 0x38)[0]
    else:
        phoff = struct.unpack_from("<I", data, 0x1C)[0]
        phentsize = struct.unpack_from("<H", data, 0x2A)[0]
        phnum = struct.unpack_from("<H", data, 0x2C)[0]

    segs = []
    for i in range(phnum):
        off = phoff + i * phentsize
        p_type = struct.unpack_from("<I", data, off)[0]
        if p_type != PT_LOAD:
            continue
        if is64:
            p_offset, p_vaddr, _p_paddr, p_filesz = struct.unpack_from("<QQQQ", data, off + 8)
        else:
            p_offset, p_vaddr, _p_paddr, p_filesz = struct.unpack_from("<IIII", data, off + 4)
        segs.append((p_vaddr, p_offset, p_filesz))
    return data, segs


def vaddr_to_offset(segs, vaddr: int, size: int):
    for p_vaddr, p_offset, p_filesz in segs:
        if p_vaddr <= vaddr and vaddr + size <= p_vaddr + p_filesz:
            return p_offset + (vaddr - p_vaddr)
    return None


def check_abi(abi: str, quiet: bool) -> int:
    path = SO_PATHS[abi]
    if not os.path.isfile(path):
        print("%-6s MISSING %s" % (abi, path))
        return 1

    data, segs = load_segments(path)
    print("%s  %s  (%s bytes)" % (abi, path, format(len(data), ",")))

    failures = 0
    for site in SITES[abi]:
        off = vaddr_to_offset(segs, site.addr, 4)
        if off is None:
            print("  0x%X  not mapped by any PT_LOAD" % site.addr)
            failures += 1
            continue
        cur = struct.unpack_from("<I", data, off)[0]
        ok = cur == site.orig
        if not ok:
            failures += 1
        if not quiet or not ok:
            print("  0x%X  file=0x%-7X cur=%08X want=%08X -> %08X  %-4s %s" % (
                site.addr, off, cur, site.orig, site.repl, "OK" if ok else "FAIL", site.note))

    total = len(SITES[abi])
    print("  => %d/%d match%s" % (total - failures, total, "" if failures == 0 else "  <<< STOP: engine build differs"))
    print()
    return failures


def main() -> int:
    ap = argparse.ArgumentParser(description="Verify the RpUVAnim patch sites in libGTASA.so v2.10")
    ap.add_argument("--abi", choices=("arm64", "arm32", "both"), default="both")
    ap.add_argument("--quiet", action="store_true", help="only print the per-ABI summary and failures")
    args = ap.parse_args()

    abis = ("arm64", "arm32") if args.abi == "both" else (args.abi,)
    failures = sum(check_abi(abi, args.quiet) for abi in abis)
    failures += check_repl_invariants()
    if failures:
        print("FAILED: %d site(s) do not match the measured engine build" % failures)
        return 1
    print("OK: all UVAnim patch sites match the measured engine build")
    return 0


if __name__ == "__main__":
    sys.exit(main())
