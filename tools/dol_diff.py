#!/usr/bin/env python3
"""Where a trial link's DOL differs from the original: section, symbol, offset and both words.

    python3 tools/dol_diff.py build/link_check/<name>.elf    # an ELF that link_check.py linked

For a unit that matches everywhere and still does not link identical. Sections of another size are
listed first: everything after such a section is shifted, so read the first difference only.
"""

import bisect
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ORIG, SYMBOLS, DTK = Path("orig/sys/main.dol"), Path("config/G4SE01/symbols.txt"), "build/tools/dtk"


def sections(dol):
    """(file offset, address, size) of the 18 DOL sections."""
    return [tuple(struct.unpack_from(">I", dol, base + 4 * i)[0] for base in (0, 0x48, 0x90)) for i in range(18)]


def diff(a, b):
    """(address, original word, our word) for every differing word of the sections' common part."""
    for (o1, ad, n1), (o2, _, n2) in zip(sections(a), sections(b)):
        for i in range(0, min(n1, n2), 4):
            x, y = a[o1 + i:o1 + i + 4], b[o2 + i:o2 + i + 4]
            if x != y:
                yield ad + i, x, y


def header_diff(a, b):
    for offset, name in ((0xd8, "BSS address"), (0xdc, "BSS size"), (0xe0, "entry point")):
        x, y = (struct.unpack_from(">I", dol, offset)[0] for dol in (a, b))
        if x != y:
            yield f"{name}: original {x:#x}, ours {y:#x}"


def main():
    if len(sys.argv) != 2 or sys.argv[1] in ("-h", "--help"):
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory() as d:
        out = Path(d) / "trial.dol"
        subprocess.run([DTK, "elf2dol", sys.argv[1], str(out)], check=True)
        ours = out.read_bytes()
    orig = ORIG.read_bytes()
    header = list(header_diff(orig, ours))
    for change in header:
        print(change)
    for (off, ad, n1), (off2, ad2, n2) in zip(sections(orig), sections(ours)):
        if (off, ad, n1) != (off2, ad2, n2):
            print(f"section {ad:#x} offset {off:#x} size {n1:#x}: ours {ad2:#x} offset {off2:#x} size {n2:#x}")
    syms = sorted((int(m[2], 16), m[1]) for m in re.finditer(r"(?m)^(\S+) = \.\S+:0x([0-9A-F]+)", SYMBOLS.read_text()))
    starts, words = [s[0] for s in syms], list(diff(orig, ours))
    for ad, x, y in words[:40]:
        base, name = syms[max(0, bisect.bisect_right(starts, ad) - 1)]
        print(f"{ad:#x} {name}+{ad - base:#x}: original {x.hex()}, ours {y.hex()}")
    print(f"{len(words)} words differ" + (", first 40 shown" if len(words) > 40 else ""))
    if orig != ours and not words and sections(orig) == sections(ours) and not header:
        print("DOL differs outside section contents (header or padding)")
    return orig != ours


if __name__ == "__main__":
    sys.exit(main())
