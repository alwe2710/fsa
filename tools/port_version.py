#!/usr/bin/env python3
"""Carry the config of one game version over to another (US G4SE01 -> EU G4SP01).

The decomp's names and unit boundaries (config/<from>/symbols.txt and
splits.txt) are written against one DOL. Another release of the game is
almost the same program with shifted addresses and a handful of changed
functions (language selection, PAL video, localized tables), so this maps
every address of the source version onto the target DOL from the two
original DOLs alone:

  1. Functions (.init/.text). Each source function is compared with the
     target bytes after masking what a relocation changes (branch targets,
     `lis` halves, low halves off a `lis` register, r2/r13 small-data
     offsets). Functions are walked in address order, first at the place the
     running offset predicts, then through an index of the whole target
     section (nearest candidate wins; tiny functions only nearby).
     Functions that don't match anywhere are placed between their matched
     neighbours when the gap has the same size in both DOLs ("changed in
     place"), resized when they are alone in a gap of another size, and left
     out of symbols.txt otherwise ("unplaced", dtk re-finds them as fn_...).
  2. Data. Every matched function pair is walked in parallel and each
     address it forms (lis/addi pairs, r2/r13 offsets, branch targets) gives
     a (source, target) address pair; extabindex entries, .ctors entries and
     data words holding a function address that occurs exactly once in each
     DOL (vtables) give more. Each data symbol takes the offset most of its
     pairs agree on, otherwise its neighbours' offset, checked against the
     bytes where the section has any.
  3. splits.txt, symbols.txt, config.yml, build.sha1 and the address
     columns of the per-version TSVs are written for the target, together
     with port_report.md (what changed, what is a guess) and port_units.tsv
     (per unit: are all its functions byte-identical after masking, i.e. can
     its source be tried unchanged).

Without the source DOL, --source-objects takes the source bytes from the
compiled objects of the source version's units (tools/source_objects.py
makes them) and their relocations name what each instruction refers to;
--target-symbols restricts function matches to the starts dtk's own
analysis of the target finds, matches unit by unit (the target may link
units elsewhere), and makes the result something dtk accepts (see
docs/EU_PORT.md, "Without the US DOL").

Nothing here proves a match: a unit counts for the target only after
`ninja` links it byte-identically (configure.py --port-trial and
tools/link_check.py; see docs/EU_PORT.md).

Usage:
  python3 tools/port_version.py                       # G4SE01 -> G4SP01
  python3 tools/port_version.py --from G4SE01 --to G4SP01 \\
      --source-dol orig/sys/main.dol --target-dol orig/G4SP01/sys/main.dol
  python3 tools/port_version.py --self-test           # synthetic check of the mapping logic
"""

import argparse
import bisect
import collections
import csv
import hashlib
import io
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

DEFAULT_DOL = {
    "G4SE01": "orig/sys/main.dol",          # where the US setup has always kept it
    "G4SP01": "orig/G4SP01/sys/main.dol",
    "G4SJ01": "orig/G4SJ01/sys/main.dol",
}

BSS_NAMES = (".bss", ".sbss", ".sbss2")
CODE_NAMES = (".init", ".text")


# --------------------------------------------------------------------------
# DOL

class Dol:
    def __init__(self, data: bytes):
        self.data = data
        h = struct.unpack_from(">18I18I18I", data, 0)
        offs, addrs, sizes = h[0:18], h[18:36], h[36:54]
        self.segments = []  # (kind, index, addr, size, file_off)
        for i in range(18):
            if sizes[i]:
                kind = "text" if i < 7 else "data"
                self.segments.append((kind, i if i < 7 else i - 7, addrs[i], sizes[i], offs[i]))
        self.bss_addr, self.bss_size, self.entry = struct.unpack_from(">III", data, 0xD8)
        self.sha1 = hashlib.sha1(data).hexdigest()
        self.sections = {}  # name -> (start, end)

    def name_sections(self, names_by_segment):
        """names_by_segment: {(kind, index): name}; bss parts derived from .sdata/.sdata2."""
        for kind, idx, addr, size, _ in self.segments:
            name = names_by_segment.get((kind, idx))
            if name:
                self.sections[name] = (addr, addr + size)
        bss_end = self.bss_addr + self.bss_size
        sd = self.sections.get(".sdata")
        sd2 = self.sections.get(".sdata2")
        if sd and sd2:
            self.sections[".bss"] = (self.bss_addr, sd[0])
            self.sections[".sbss"] = (sd[1], sd2[0])
            self.sections[".sbss2"] = (sd2[1], bss_end)
        else:
            self.sections[".bss"] = (self.bss_addr, bss_end)
        # exact section sizes, as dtk reads them: _rom_copy_info in .init,
        # (rom, ram, size) triples ending with a zero; the DOL pads each to 32
        init = self.sections.get(".init")
        if init:
            b = self.read(init[0], init[1] - init[0]) or b""
            for k in range(0, len(b) - 11, 4):
                rom, ram, n = struct.unpack_from(">III", b, k)
                if rom == ram == init[0]:
                    while k + 12 <= len(b):
                        rom, ram, n = struct.unpack_from(">III", b, k)
                        if rom == 0:
                            break
                        for name, (x, y) in list(self.sections.items()):
                            if x == ram and ram + n <= y and name not in BSS_NAMES:
                                self.sections[name] = (x, x + n)
                        k += 12
                    break
        # the exact bss parts, as dtk reads them: _bss_init_info in .init,
        # (address, size) pairs ending with a zero
        init = self.sections.get(".init")
        if init:
            b = self.read(init[0], init[1] - init[0]) or b""
            for k in range(0, len(b) - 7, 4):
                if struct.unpack_from(">I", b, k)[0] == self.bss_addr:
                    parts = []
                    while k + 8 <= len(b):
                        a_, n_ = struct.unpack_from(">II", b, k)
                        if a_ == 0:
                            break
                        parts.append((a_, a_ + n_))
                        k += 8
                    if parts and all(self.bss_addr <= x < y <= bss_end for x, y in parts):
                        for name, rng in zip(BSS_NAMES, sorted(parts)):
                            self.sections[name] = rng
                        break

    def read(self, addr, size):
        for kind, idx, a, s, off in self.segments:
            if a <= addr and addr + size <= a + s:
                return self.data[off + addr - a: off + addr - a + size]
        return None

    def word(self, addr):
        b = self.read(addr, 4)
        return struct.unpack(">I", b)[0] if b else None

    def section_of(self, addr):
        for name, (s, e) in self.sections.items():
            if s <= addr < e:
                return name
        return None

    def sda_bases(self):
        """_SDA_BASE_ (r13) and _SDA2_BASE_ (r2) from `lis rX; ori/addi rX` in .init."""
        s, e = self.sections[".init"]
        regs = {}
        hi = {}
        for a in range(s, e, 4):
            w = self.word(a)
            op, rd, ra, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
            if op == 15 and ra == 0 and rd in (2, 13):
                hi[rd] = imm << 16
            elif op == 24 and rd == ra and ra in (2, 13) and ra in hi and ra not in regs:
                regs[ra] = hi[ra] | imm
            elif op == 14 and rd == ra and ra in (2, 13) and ra in hi and ra not in regs:
                regs[ra] = (hi[ra] + sext16(imm)) & 0xFFFFFFFF
            if len(regs) == 2:
                break
        return regs.get(13), regs.get(2)


def sext16(v):
    return v - 0x10000 if v & 0x8000 else v


def sext26(v):
    return v - 0x4000000 if v & 0x2000000 else v


# --------------------------------------------------------------------------
# Instruction masking

LOADSTORE = set(range(32, 56))
UPDATE_FORMS = {33, 35, 37, 39, 41, 43, 45, 47, 49, 51, 53, 55}
STORES = {36, 37, 38, 39, 44, 45, 47, 52, 53, 54, 55}


def lis_regs(words):
    return {(w >> 21) & 31 for w in words if w >> 26 == 15 and (w >> 16) & 31 == 0}


def mask_words(words):
    """Relocation-insensitive form of one function's instructions."""
    lr = lis_regs(words)
    out = []
    for w in words:
        op = w >> 26
        ra = (w >> 16) & 31
        if op == 18:
            w &= 0xFC000003
        elif op == 15 and ra == 0:
            w &= 0xFFFF0000
        elif (op == 14 or op in LOADSTORE) and ra in (2, 13):
            w &= 0xFFE00000  # base register too: an object file has r0 there (R_PPC_EMB_SDA21)
        elif (op == 14 or op in LOADSTORE) and ra in lr:
            w &= 0xFFFF0000
        elif op == 24 and ((w >> 21) & 31) in lr:
            w &= 0xFFFF0000
        out.append(w)
    return out


def coarse(w):
    """Context-free mask used only to index the target section."""
    op = w >> 26
    if op == 18:
        return w & 0xFC000003
    if op in (14, 15, 24) or op in LOADSTORE:
        return w & 0xFFFF0000
    return w


def words_at(dol, addr, size):
    b = dol.read(addr, size)
    if b is None:
        return None
    return list(struct.unpack(f">{size // 4}I", b))


def address_pairs(src, dst, a_src, a_dst, size, sda_src, sda_dst):
    """(src addr, dst addr) for every address both copies of a function form."""
    ws = words_at(src, a_src, size)
    wd = words_at(dst, a_dst, size)
    hs, hd = {}, {}
    pairs = []
    for i, (x, y) in enumerate(zip(ws, wd)):
        op = x >> 26
        rd, ra = (x >> 21) & 31, (x >> 16) & 31
        if op == 18 and not (x & 2):
            pairs.append(((a_src + 4 * i + sext26(x & 0x3FFFFFC)) & 0xFFFFFFFF,
                          (a_dst + 4 * i + sext26(y & 0x3FFFFFC)) & 0xFFFFFFFF, "branch"))
            continue
        if op == 15 and ra == 0:
            hs[rd] = (x & 0xFFFF) << 16
            hd[rd] = (y & 0xFFFF) << 16
            continue
        if op == 14 or op in LOADSTORE:
            base = None
            if ra in hs:
                base = (hs[ra], hd[ra])
            elif ra == 13 and sda_src is not None and sda_dst is not None:
                base = (sda_src, sda_dst)
            elif ra == 2 and address_pairs.sda2 is not None:
                base = address_pairs.sda2
            if base is not None:
                pairs.append(((base[0] + sext16(x & 0xFFFF)) & 0xFFFFFFFF,
                              (base[1] + sext16(y & 0xFFFF)) & 0xFFFFFFFF, "data"))
            # registers this instruction writes lose their `lis` half
            if op not in STORES:
                hs.pop(rd, None)
                hd.pop(rd, None)
            if op in UPDATE_FORMS:
                hs.pop(ra, None)
                hd.pop(ra, None)
            continue
        if op in (16, 19) or op == 11 or op == 10:  # branches, cmp
            continue
        hs.pop(rd, None)
        hd.pop(rd, None)
        hs.pop(ra, None)
        hd.pop(ra, None)
    return pairs


address_pairs.sda2 = None


# --------------------------------------------------------------------------
# symbols.txt / splits.txt

SYM_RE = re.compile(r"^(\S+) = (\S+):0x([0-9A-Fa-f]+);(.*)$")


class Sym:
    __slots__ = ("name", "section", "addr", "rest", "kind", "size", "line_no", "new_addr", "new_size", "status")

    def __init__(self, name, section, addr, rest, line_no):
        self.name, self.section, self.addr, self.rest, self.line_no = name, section, addr, rest, line_no
        m = re.search(r"type:(\w+)", rest)
        self.kind = m.group(1) if m else None
        m = re.search(r"size:0x([0-9A-Fa-f]+)", rest)
        self.size = int(m.group(1), 16) if m else 0
        self.new_addr = None
        self.new_size = None
        self.status = None

    def line(self):
        rest = self.rest
        if self.new_size is not None and self.new_size != self.size:
            rest = re.sub(r"size:0x[0-9A-Fa-f]+", f"size:0x{self.new_size:X}", rest)
        return f"{self.name} = {self.section}:0x{self.new_addr:08X};{rest}"


def read_symbols(path):
    syms = []
    for i, line in enumerate(path.read_text(encoding="utf-8").splitlines()):
        m = SYM_RE.match(line)
        if m:
            syms.append(Sym(m.group(1), m.group(2), int(m.group(3), 16), m.group(4), i))
    return syms


def read_splits(path):
    """(header lines, [(unit header line, [(section, start, end, rest)])])"""
    header, units = [], []
    cur = None
    for line in path.read_text(encoding="utf-8").splitlines():
        m = re.match(r"^\t(\S+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)(.*)$", line)
        if m and cur is not None:
            cur[1].append((m.group(1), int(m.group(2), 16), int(m.group(3), 16), m.group(4)))
        elif line and not line[0].isspace() and line.endswith(":") and line != "Sections:":
            cur = (line, [])
            units.append(cur)
        elif cur is None:
            header.append(line)
        elif line.strip():
            cur[1].append(("#raw", 0, 0, line))
    return header, units


# --------------------------------------------------------------------------
# Mapping

class Porter:
    def __init__(self, src: Dol, dst: Dol, syms, log):
        self.src, self.dst, self.syms, self.log = src, dst, syms, log
        self.pairs = collections.defaultdict(list)  # src addr -> [dst addr]
        self.strong = collections.defaultdict(list)
        self.fn_map = {}  # src fn addr -> dst fn addr (matched exactly after masking)
        self.notes = []
        self.target_functions = {}  # section -> [(addr, size)] from the target's own analysis
        self.unit_of = lambda sec, addr: None  # set by port() from the source splits
        self.target_named = {}  # real names dtk's analysis gives the target (SDK signatures)
        self.target_all = []
        self.target_objects = {}  # section -> [(addr, size)]: data dtk's analysis found (jump tables...)

    # ---- functions
    def map_functions(self):
        sda_s, sda2_s = self.src.sda_bases()
        sda_d, sda2_d = self.dst.sda_bases()
        self.dst_sda = (sda_d, sda2_d)
        self.sda = (sda_s, sda_d)
        address_pairs.sda2 = (sda2_s, sda2_d) if sda2_s is not None and sda2_d is not None else None
        self.notes.append(f"_SDA_BASE_ {fmt(sda_s)} -> {fmt(sda_d)}, _SDA2_BASE_ {fmt(sda2_s)} -> {fmt(sda2_d)}")
        for sec in CODE_NAMES:
            if sec not in self.src.sections or sec not in self.dst.sections:
                continue
            fns = sorted((s for s in self.syms if s.section == sec and s.kind == "function" and s.size),
                         key=lambda s: s.addr)
            seen = set()
            fns = [f for f in fns if not (f.addr in seen or seen.add(f.addr))]
            self._match_section(sec, fns)
            if self.target_functions:
                self._fill_gaps_units(sec, fns)
                self._fit_target_functions(sec, fns)
            else:
                self._fill_gaps(sec, fns)
            self._new_code(sec, fns)

    def _match_section(self, sec, fns):
        if self.target_functions:
            return self._match_anchored(sec, fns)
        ds, de = self.dst.sections[sec]
        ss, _ = self.src.sections[sec]
        index = collections.defaultdict(list)
        dwords = words_at(self.dst, ds, de - ds)
        K = 4
        for i in range(len(dwords) - K + 1):
            index[tuple(coarse(w) for w in dwords[i:i + K])].append(ds + 4 * i)
        delta = ds - ss
        claimed = set()
        for f in fns:
            sw = self.src_words(f)
            if sw is None or f.size % 4:
                continue
            ms = mask_words(sw)
            exp = f.addr + delta
            hit = None
            if self._same(ms, exp, f.size) and exp not in claimed:
                hit = exp
            else:
                k = min(K, len(sw))
                key = tuple(coarse(w) for w in sw[:k])
                if k == K:
                    cands = index.get(key, [])
                else:
                    cands = [a for a in range(max(ds, exp - 0x400), min(de - f.size, exp + 0x400) + 1, 4)]
                window = 0x400 if f.size <= 0x20 else (0x40000 if f.size <= 0x80 else None)
                best = None
                for c in cands:
                    if c in claimed or c + f.size > de:
                        continue
                    if window is not None and abs(c - exp) > window:
                        continue
                    if self._same(ms, c, f.size):
                        if best is None or abs(c - exp) < abs(best - exp):
                            best = c
                hit = best
            if hit is not None:
                claimed.add(hit)
                f.new_addr, f.status = hit, ("same" if hit == exp else "moved")
                self.fn_map[f.addr] = hit
                delta = hit - f.addr
                if isinstance(self.src, ObjSource):
                    for a_s, a_d in self.src.reloc_pairs(f, hit, self.dst, self.dst_sda):
                        self.pairs[a_s].append(a_d)
                    continue
                for a_s, a_d, kind in address_pairs(self.src, self.dst, f.addr, hit, f.size, *self.sda):
                    # branch targets only say something about code
                    if kind == "data":
                        self.pairs[a_s].append(a_d)

    def _accept(self, f, hit, exp):
        f.new_addr, f.status = hit, ("same" if hit == exp else "moved")
        self.fn_map[f.addr] = hit
        if isinstance(self.src, ObjSource):
            for a_s, a_d in self.src.reloc_pairs(f, hit, self.dst, self.dst_sda):
                self.pairs[a_s].append(a_d)
            return
        for a_s, a_d, kind in address_pairs(self.src, self.dst, f.addr, hit, f.size, *self.sda):
            if kind == "data":  # branch targets only say something about code
                self.pairs[a_s].append(a_d)

    def _match_anchored(self, sec, fns):
        """With the target's own function list (dtk's analysis of the target
        DOL), unit by unit. Source functions are compared only with target
        functions of the same size, by their masked words. Pass 1 keeps the
        pairs unique on both sides that lie in order within their unit
        (longest increasing run per unit) as anchors: the target may link
        whole units elsewhere (G4SP01 moved a block of actor units to the
        end of .text), so order only holds inside a unit. Pass 2 places every
        other function of a unit near its unit's anchors and placed
        neighbours, so a look-alike (a destructor, a __sinit) can't jump to a
        sibling unit."""
        ds, de = self.dst.sections[sec]
        tgt = collections.defaultdict(list)  # (size, masked words) -> [addr]
        self.tgt_sizes = getattr(self, "tgt_sizes", {})
        for a, size in self.target_functions.get(sec, ()):
            self.tgt_sizes[a] = size
            w = words_at(self.dst, a, size)
            if w is not None and size % 4 == 0:
                tgt[(size, tuple(mask_words(w)))].append(a)
        keys = {}
        src_count = collections.Counter()
        for f in fns:
            sw = self.src_words(f)
            if sw is not None and f.size % 4 == 0:
                keys[f.addr] = (f.size, tuple(mask_words(sw)))
                src_count[keys[f.addr]] += 1
        by_unit = collections.OrderedDict()
        for f in fns:
            by_unit.setdefault(self.unit_of(sec, f.addr), []).append(f)
        anchors = {}
        n_unique = 0
        for unit, members in by_unit.items():
            cand = [(f, tgt[keys[f.addr]][0]) for f in members if f.addr in keys
                    and src_count[keys[f.addr]] == 1 and len(tgt.get(keys[f.addr], ())) == 1]
            n_unique += len(cand)
            for i in longest_increasing(cand):
                anchors[cand[i][0].addr] = cand[i][1]
        # A lone small anchor that disagrees with both neighbouring units is
        # more likely a chance look-alike than a moved unit.
        self.notes.append(f"{sec}: {len(anchors)} anchors of {n_unique} unique pairs, {len(fns)} source functions, "
                          f"{len(by_unit)} units")
        claimed = set(anchors.values())
        delta = ds - self.src.sections[sec][0]
        for unit, members in by_unit.items():
            unit_anchors = [(f.addr, anchors[f.addr]) for f in members if f.addr in anchors]
            if unit_anchors:
                delta = unit_anchors[0][1] - unit_anchors[0][0]
            lo_dst = None
            for f in members:
                exp = f.addr + delta
                if f.addr in anchors:
                    hit = anchors[f.addr]
                    self._accept(f, hit, exp)
                    delta, lo_dst = hit - f.addr, hit + f.size
                    continue
                key = keys.get(f.addr)
                if key is None:
                    continue
                nxt = next((a for s_, a in unit_anchors if s_ > f.addr), None)
                lo = lo_dst if lo_dst is not None else max(ds, exp - 0x1000)
                hi = nxt if nxt is not None else min(de, exp + f.size + 0x1000)
                best = None
                for c in tgt.get(key, ()):
                    if lo <= c and c + f.size <= hi and c not in claimed:
                        if best is None or abs(c - exp) < abs(best - exp):
                            best = c
                # Only at starts dtk found: equal bytes inside a bigger target
                # function (code the target merged or inlined) aren't a match.
                if best is not None:
                    claimed.add(best)
                    self._accept(f, best, exp)
                    delta, lo_dst = best - f.addr, best + f.size

    def _fill_gaps_units(self, sec, fns):
        """_fill_gaps, within each unit: runs of unmatched functions between
        two placed ones of the same unit as before; runs at a unit's start or
        end keep the offset of the nearest placed function of the unit when
        the target's own analysis has a function starting there."""
        by_unit = collections.OrderedDict()
        for f in fns:
            by_unit.setdefault(self.unit_of(sec, f.addr), []).append(f)
        sizes = getattr(self, "tgt_sizes", {})
        for unit, members in by_unit.items():
            placed = [i for i, f in enumerate(members) if f.new_addr is not None]
            if not placed:
                for f in members:
                    f.status = "unplaced"
                continue
            # interior runs
            for a, b in zip(placed, placed[1:]):
                if b - a > 1:
                    self._fill_run(members[a], members[a + 1:b], members[b])
            # leading run, backwards from the first placed function
            first = members[placed[0]]
            for f in reversed(members[:placed[0]]):
                na = first.new_addr - (first.addr - f.addr)
                self._place_edge(f, na, sizes)
            last = members[placed[-1]]
            for f in members[placed[-1] + 1:]:
                na = last.new_addr + (f.addr - last.addr)
                self._place_edge(f, na, sizes)

    def _fit_target_functions(self, sec, fns):
        """dtk's analysis of the target decides where functions start and
        end: a guessed placement takes the size of the target function that
        starts there, and one that starts nowhere dtk sees is left out."""
        starts = sorted(a for a, _ in self.target_functions.get(sec, ()))
        sizes = getattr(self, "tgt_sizes", {})
        for f in fns:
            if f.new_addr is None or f.status not in ("changed", "resized"):
                continue
            size = sizes.get(f.new_addr)
            if size is None:
                f.new_addr, f.new_size, f.status = None, None, "unplaced"
            elif size != f.size:
                f.new_size, f.status = size, "resized"
            else:
                f.new_size = None
        self._drop_overlaps(fns)

    def _drop_overlaps(self, fns):
        # no two placed functions may overlap: the less certain one goes
        rank = {"same": 0, "moved": 0, "changed": 1, "resized": 2}
        placed = sorted((f for f in fns if f.new_addr is not None and f.status in rank), key=lambda f: f.new_addr)
        kept = []
        for f in placed:
            if kept:
                k = kept[-1]
                k_end = k.new_addr + (k.new_size if k.new_size is not None else k.size)
                if f.new_addr < k_end:
                    loser = f if rank[f.status] >= rank[k.status] else k
                    loser.new_addr, loser.new_size, loser.status = None, None, "unplaced"
                    if loser is k:
                        kept[-1] = f
                    continue
            kept.append(f)

    def _place_edge(self, f, na, sizes):
        if sizes.get(na) == f.size:
            f.new_addr, f.status = na, "changed"
        elif na in sizes:
            f.new_addr, f.new_size, f.status = na, sizes[na], "resized"
        else:
            f.status = "unplaced"

    def _fill_run(self, prev, run, nxt):
        s_lo, s_hi = prev.addr + prev.size, nxt.addr
        d_lo = prev.new_addr + (prev.new_size if prev.new_size is not None else prev.size)
        d_hi = nxt.new_addr
        if s_hi - s_lo == d_hi - d_lo:
            for f in run:
                f.new_addr, f.status = d_lo + (f.addr - s_lo), "changed"
            return
        sizes = getattr(self, "tgt_sizes", {})
        # follow the target's own function starts from d_lo
        a = d_lo
        ok = True
        layout = []
        for f in run:
            pad = f.addr - (s_lo if not layout else layout[-1][2])
            a += pad
            size = sizes.get(a)
            if size is None:
                ok = False
                break
            layout.append((f, a, f.addr + f.size))
            a += size
        if ok and layout and a <= d_hi and d_hi - a < 0x40:
            for f, na, _ in layout:
                f.new_addr = na
                f.status = "changed" if sizes[na] == f.size else "resized"
                if sizes[na] != f.size:
                    f.new_size = sizes[na]
            return
        if len(run) == 1 and d_hi > d_lo:
            f = run[0]
            pad = (s_hi - s_lo) - f.size
            f.new_addr = d_lo + (f.addr - s_lo)
            f.new_size = max(4, (d_hi - f.new_addr) - pad)
            f.status = "resized"
            return
        for f in run:
            f.status = "unplaced"

    def src_words(self, f):
        if isinstance(self.src, ObjSource):
            return self.src.func_words(f)
        return words_at(self.src, f.addr, f.size)

    def _same(self, masked_src, addr, size):
        dw = words_at(self.dst, addr, size)
        return dw is not None and mask_words(dw) == masked_src

    def _agree(self, masked_src, addr, size, from_end):
        """How many leading (or trailing) words agree after masking."""
        dw = words_at(self.dst, addr, size)
        if dw is None:
            return -1
        md = mask_words(dw)
        pairs = zip(reversed(masked_src), reversed(md)) if from_end else zip(masked_src, md)
        n = 0
        for x, y in pairs:
            if x != y:
                break
            n += 1
        return n

    def _new_code(self, sec, fns):
        """Gaps between placed functions that grew: code only the target has
        (a new function, or one that grew), which the unit before it absorbs
        in splits.txt until someone looks."""
        placed = [f for f in fns if f.new_addr is not None and f.status != "unplaced"]
        self.new_code = getattr(self, "new_code", [])
        for a, b in zip(placed, placed[1:]):
            if self.unit_of(sec, a.addr) != self.unit_of(sec, b.addr) and self.target_functions:
                continue
            a_size = a.new_size if a.new_size is not None else a.size
            grown = (b.new_addr - (a.new_addr + a_size)) - (b.addr - (a.addr + a.size))
            if grown > 0:
                self.new_code.append((sec, a.new_addr + a_size, grown, a.name, b.name))

    def _fill_gaps(self, sec, fns):
        ss, se = self.src.sections[sec]
        ds, de = self.dst.sections[sec]
        i = 0
        n = len(fns)
        while i < n:
            if fns[i].new_addr is not None:
                i += 1
                continue
            j = i
            while j < n and fns[j].new_addr is None:
                j += 1
            prev = fns[i - 1] if i > 0 else None
            nxt = fns[j] if j < n else None
            s_lo = prev.addr + prev.size if prev else ss
            d_lo = prev.new_addr + prev.size if prev else ds
            s_hi = nxt.addr if nxt else se
            d_hi = nxt.new_addr if nxt else de
            run = fns[i:j]
            if s_hi - s_lo == d_hi - d_lo:
                for f in run:
                    f.new_addr, f.status = d_lo + (f.addr - s_lo), "changed"
            elif len(run) == 1 and d_hi > d_lo:
                # Either the function itself changed size (its start stays
                # after `prev`) or code was added beside it (it stays in front
                # of `nxt`): whichever end of the source function lines up
                # with more of the target bytes decides.
                f = run[0]
                pad = (s_hi - s_lo) - f.size
                at_prev = d_lo + (f.addr - s_lo)
                at_next = d_hi - (s_hi - f.addr)
                sw = self.src_words(f)
                ms = mask_words(sw) if sw is not None else None
                lead = self._agree(ms, at_prev, f.size, from_end=False) if ms else 0
                trail = (self._agree(ms, at_next, f.size, from_end=True) if ms and at_next >= d_lo
                         else -1)
                if trail > lead:
                    f.new_addr, f.status = at_next, "changed"
                else:
                    f.new_addr = at_prev
                    f.new_size = max(4, (d_hi - at_prev) - pad)
                    f.status = "resized"
            else:
                for f in run:
                    f.status = "unplaced"
            i = j

    # ---- data
    def collect_data_pairs(self):
        src, dst = self.src, self.dst
        if isinstance(src, ObjSource):
            src.strong_pairs(self)
            return
        # extabindex: (function, size, extab) triples
        if "extabindex" in src.sections and "extabindex" in dst.sections:
            d_by_fn = {}
            s, e = dst.sections["extabindex"]
            for a in range(s, e - 11, 12):
                fn, _, ex = struct.unpack(">III", dst.read(a, 12))
                d_by_fn.setdefault(fn, (a, ex))
            s, e = src.sections["extabindex"]
            for a in range(s, e - 11, 12):
                fn, _, ex = struct.unpack(">III", src.read(a, 12))
                tf = self.fn_map.get(fn)
                if tf in d_by_fn:
                    da, dex = d_by_fn[tf]
                    self.strong[a].append(da)
                    self.strong[ex].append(dex)
        # data words holding a function address unique in each DOL
        src_words = self._fn_words(src, set(self.fn_map))
        dst_words = self._fn_words(dst, set(self.fn_map.values()))
        for fn, locs in src_words.items():
            t = self.fn_map[fn]
            dl = dst_words.get(t)
            if len(locs) == 1 and dl and len(dl) == 1:
                self.strong[locs[0]].append(dl[0])

    def _fn_words(self, dol, fn_addrs):
        out = collections.defaultdict(list)
        for name in (".ctors", ".dtors", ".rodata", ".data", ".sdata", ".sdata2", "extab"):
            if name not in dol.sections:
                continue
            s, e = dol.sections[name]
            b = dol.read(s, e - s)
            for k in range(0, len(b) - 3, 4):
                v = struct.unpack_from(">I", b, k)[0]
                if v in fn_addrs:
                    out[v].append(s + k)
        return out

    def map_data(self):
        by_sec = collections.defaultdict(list)
        for s in self.syms:
            if s.section in CODE_NAMES:
                continue
            by_sec[s.section].append(s)
        for sec, lst in by_sec.items():
            lst.sort(key=lambda s: (s.addr, -s.size))
            if sec not in self.src.sections or sec not in self.dst.sections:
                for s in lst:
                    s.status = "unplaced"
                continue
            ss, se = self.src.sections[sec]
            ds, de = self.dst.sections[sec]
            pkeys = sorted(k for k in set(self.pairs) | set(self.strong) if ss <= k < se)
            # pass 1: deltas from pairs inside each symbol
            for s in lst:
                lo = bisect.bisect_left(pkeys, s.addr)
                hi = bisect.bisect_left(pkeys, s.addr + max(s.size, 1))
                votes = collections.Counter()
                for k in pkeys[lo:hi]:
                    for t in self.strong.get(k, ()):
                        votes[t - k] += 3
                    for t in self.pairs.get(k, ()):
                        if ds <= t < de:
                            votes[t - k] += 1
                if votes:
                    d, n = votes.most_common(1)[0]
                    total = sum(votes.values())
                    if n * 3 >= total * 2:
                        s.new_addr, s.status = s.addr + d, "referenced"
            if isinstance(self.src, ObjSource):
                self._unit_deltas(sec, lst)
            # pass 2: neighbours
            known = [s for s in lst if s.new_addr is not None]
            kaddrs = [s.addr for s in known]
            for s in lst:
                if s.new_addr is not None:
                    continue
                i = bisect.bisect_left(kaddrs, s.addr)
                prev_d = known[i - 1].new_addr - known[i - 1].addr if i > 0 else ds - ss
                next_d = known[i].new_addr - known[i].addr if i < len(known) else de - se
                cands = [prev_d] if prev_d == next_d else [prev_d, next_d]
                pick = None
                if sec not in BSS_NAMES and s.size:
                    for d in cands:
                        if isinstance(self.src, ObjSource):
                            if self.src.data_matches(s, self.dst, s.addr + d):
                                pick = d
                                break
                            continue
                        a = self.src.read(s.addr, s.size)
                        b = self.dst.read(s.addr + d, s.size)
                        if a is not None and a == b:
                            pick = d
                            break
                if pick is not None:
                    s.new_addr, s.status = s.addr + pick, "same_bytes"
                elif prev_d == next_d:
                    s.new_addr, s.status = s.addr + prev_d, "between"
                else:
                    s.new_addr, s.status = s.addr + prev_d, "guess"
            for x in lst:
                if x.new_addr is not None and not (ds <= x.new_addr and x.new_addr + x.size <= de):
                    x.new_addr, x.status = None, "unplaced"
            lst = [x for x in lst if x.new_addr is not None]
            # sizes: a symbol that touched the next one in the source keeps touching it
            for a, b in zip(lst, lst[1:]):
                if a.size and a.addr + a.size == b.addr and a.new_addr is not None and b.new_addr is not None \
                        and self.unit_of(sec, a.addr) == self.unit_of(sec, b.addr):
                    ns = b.new_addr - a.new_addr
                    if ns != a.size and 0 < ns <= 2 * a.size + 0x20:
                        a.new_size = ns
                        if a.status in ("referenced", "same_bytes", "between"):
                            a.status += "+resized"

    def _unit_deltas(self, sec, lst):
        """A unit's data moves as one block unless the unit itself changed:
        where most of a unit's referenced symbols in a section agree on one
        offset, its other symbols in that section take it too."""
        by_unit = collections.defaultdict(list)
        for s in lst:
            u = self.src.unit_of(sec, s.addr)
            if u is not None:
                by_unit[u].append(s)
        for u, members in by_unit.items():
            votes = collections.Counter(s.new_addr - s.addr for s in members
                                        if s.new_addr is not None and s.status.startswith("referenced"))
            if not votes:
                continue
            d, n = votes.most_common(1)[0]
            if n * 3 < sum(votes.values()) * 2:
                continue
            for s in members:
                if s.new_addr is None:
                    s.new_addr, s.status = s.addr + d, "unit"

    def map_text_others(self):
        """Labels and objects in code sections follow their containing function."""
        for sec in CODE_NAMES:
            fns = sorted((s for s in self.syms if s.section == sec and s.kind == "function"
                          and s.new_addr is not None and s.status != "unplaced"), key=lambda s: s.addr)
            addrs = [f.addr for f in fns]
            for s in self.syms:
                if s.section != sec or s.new_addr is not None or s.status == "unplaced":
                    continue
                i = bisect.bisect_right(addrs, s.addr) - 1
                if i >= 0:
                    f = fns[i]
                    s.new_addr = f.new_addr + (s.addr - f.addr)
                    s.status = "in_function"
                else:
                    s.status = "unplaced"
        # duplicate function symbols (labels at the same address) follow the first
        first = {}
        for s in self.syms:
            if s.section in CODE_NAMES and s.kind == "function" and s.new_addr is not None:
                first.setdefault((s.section, s.addr), s)
        for s in self.syms:
            if s.section in CODE_NAMES and s.new_addr is None and s.status != "unplaced":
                f = first.get((s.section, s.addr))
                if f:
                    s.new_addr, s.new_size, s.status = f.new_addr, f.new_size, f.status

    def run(self):
        self.map_functions()
        self.collect_data_pairs()
        self.map_text_others()
        self.map_data()

    # ---- addresses outside symbols (split boundaries, single addresses)
    def map_addr(self, sec, addr, prefer="start"):
        src_range = self.src.sections.get(sec)
        dst_range = self.dst.sections.get(sec)
        if not src_range or not dst_range:
            return None, "no_section"
        if addr == src_range[1]:
            return dst_range[1], "section_end"
        if addr == src_range[0]:
            return dst_range[0], "section_start"
        starts = self._starts(sec)
        hit = starts.get(addr)
        if hit is not None:
            return hit, "symbol"
        # a word an exact pair placed (an extabindex entry, a .ctors pointer)
        targets = set(self.strong.get(addr, ()))
        if len(targets) == 1:
            return targets.pop(), "pair"
        keys = self._start_keys(sec)
        i = bisect.bisect_right(keys, addr) - 1
        # between two placed symbols that moved by the same offset (padding
        # at a unit's end): that offset, without doubt
        if i >= 0:
            d_prev = starts[keys[i]] - keys[i]
            d_next = (starts[keys[i + 1]] - keys[i + 1] if i + 1 < len(keys)
                      else dst_range[1] - src_range[1])
            if d_prev == d_next:
                return addr + d_prev, "between_symbols"
        if i >= 0:
            k = keys[i]
            sym = self._start_syms(sec)[k]
            size = sym.new_size if sym.new_size is not None else sym.size
            return starts[k] + min(addr - k, size if size else addr - k), "after_symbol"
        return addr + dst_range[0] - src_range[0], "section_offset"

    def unit_end(self, sec, s, e):
        """Target end of the source range [s, e) from its own last placed symbol."""
        cache = self.__dict__.setdefault("_placed_cache", {})
        if sec not in cache:
            lst = sorted((x for x in self.syms if x.section == sec and x.new_addr is not None
                          and x.status in ("same", "moved", "changed", "resized", "referenced",
                                           "referenced+resized", "unit", "same_bytes", "in_function")),
                         key=lambda x: (x.addr, x.size))
            cache[sec] = (lst, [x.addr for x in lst])
        lst, keys = cache[sec]
        i = bisect.bisect_left(keys, e) - 1
        last = lst[i] if i >= 0 and lst[i].addr >= s else None
        if last is None:
            return None
        size = last.new_size if last.new_size is not None else last.size
        return last.new_addr + size, max(0, e - (last.addr + last.size))  # (end of the symbol, source padding)

    def _starts(self, sec):
        cache = self.__dict__.setdefault("_starts_cache", {})
        if sec not in cache:
            d, syms = {}, {}
            for s in self.syms:
                if s.section == sec and s.new_addr is not None and s.status != "unplaced":
                    if s.addr not in d or (s.kind == "function" and syms[s.addr].kind != "function"):
                        d[s.addr] = s.new_addr
                        syms[s.addr] = s
            # words an exact pair placed (extabindex entries, .ctors pointers)
            # anchor boundaries too
            rng = self.src.sections.get(sec)
            for k, ts in self.strong.items():
                ts = set(ts)
                if rng and rng[0] <= k < rng[1] and k not in d and len(ts) == 1:
                    d[k] = ts.pop()
                    syms[k] = _Anchor()
            cache[sec] = d
            self.__dict__.setdefault("_syms_cache", {})[sec] = syms
            self.__dict__.setdefault("_keys_cache", {})[sec] = sorted(d)
        return cache[sec]

    def _start_keys(self, sec):
        self._starts(sec)
        return self._keys_cache[sec]

    def _start_syms(self, sec):
        self._starts(sec)
        return self._syms_cache[sec]


# --------------------------------------------------------------------------
# Compiled objects as the source (no source DOL)

R_PPC_ADDR32, R_PPC_ADDR16_LO, R_PPC_ADDR16_HA, R_PPC_REL24, R_PPC_EMB_SDA21 = 1, 4, 6, 10, 109


class Elf:
    """Just enough of a big-endian ELF32 relocatable object."""

    def __init__(self, data):
        self.data = data
        shoff, = struct.unpack_from(">I", data, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from(">HHH", data, 0x2E)
        self.sh = [struct.unpack_from(">IIIIIIIIII", data, shoff + i * shentsize) for i in range(shnum)]
        names = self.sh[shstrndx]
        self.names = [self._str(names[4], h[0]) for h in self.sh]
        self.syms = []  # (name, value, size, type, bind, shndx)
        self.relocs = collections.defaultdict(list)  # section index -> [(offset, type, sym index, addend)]
        for h in self.sh:
            if h[1] == 2:  # SHT_SYMTAB
                strtab = self.sh[h[6]][4]
                for off in range(h[4], h[4] + h[5], 16):
                    nm, val, size, info, _, shndx = struct.unpack_from(">IIIBBH", data, off)
                    self.syms.append((self._str(strtab, nm), val, size, info & 0xF, info >> 4, shndx))
        for h in self.sh:
            if h[1] == 4:  # SHT_RELA
                for off in range(h[4], h[4] + h[5], 12):
                    r_off, info, add = struct.unpack_from(">IIi", data, off)
                    self.relocs[h[7]].append((r_off, info & 0xFF, info >> 8, add))

    def _str(self, base, off):
        end = self.data.index(b"\0", base + off)
        return self.data[base + off:end].decode("latin-1")

    def section_bytes(self, idx):
        h = self.sh[idx]
        return None if h[1] == 8 else self.data[h[4]:h[4] + h[5]]  # SHT_NOBITS has none

    def section_size(self, idx):
        return self.sh[idx][5]


def formed_addresses(dol, addr, size, sda, sda2):
    """Instruction index -> the address that instruction forms (a D-form off
    a `lis` register or r2/r13, or a branch target), for one function."""
    out = {}
    words = words_at(dol, addr, size) or []
    hi = {}
    for i, w in enumerate(words):
        op, rd, ra = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        if op == 18 and not (w & 2):
            out[i] = (addr + 4 * i + sext26(w & 0x3FFFFFC)) & 0xFFFFFFFF
            continue
        if op == 15 and ra == 0:
            hi[rd] = (w & 0xFFFF) << 16
            continue
        if op == 14 or op in LOADSTORE:
            base = hi.get(ra)
            if base is None and ra == 13:
                base = sda
            elif base is None and ra == 2:
                base = sda2
            if base is not None:
                out[i] = (base + sext16(w & 0xFFFF)) & 0xFFFFFFFF
            if op not in STORES:
                hi.pop(rd, None)
            if op in UPDATE_FORMS:
                hi.pop(ra, None)
            continue
        if op in (10, 11, 16, 19):
            continue
        hi.pop(rd, None)
        hi.pop(ra, None)
    return out


class ObjSource:
    """The source version's bytes, taken from its compiled objects instead of
    its DOL: every function the decomp matches compiles to exactly the source
    version's instructions (relocated fields aside, which the masking ignores
    anyway), and its relocations name what each instruction refers to.
    Section ranges come from the source config."""

    def __init__(self, obj_root, units, syms):
        self.root = Path(obj_root)
        self.units = units
        self.sections = {}
        for s in syms:
            lo, hi = self.sections.get(s.section, (s.addr, s.addr))
            self.sections[s.section] = (min(lo, s.addr), max(hi, s.addr + s.size))
        self.ranges = collections.defaultdict(list)  # section -> [(start, end, unit)]
        for uname, secs in units:
            for sec, a, b, _ in secs:
                if sec == "#raw":
                    continue
                self.ranges[sec].append((a, b, uname[:-1]))
                lo, hi = self.sections.get(sec, (a, b))
                self.sections[sec] = (min(lo, a), max(hi, b))
        for lst in self.ranges.values():
            lst.sort()
        self.starts = {sec: [r[0] for r in lst] for sec, lst in self.ranges.items()}
        self.split = {(u, sec): (a, b) for sec, lst in self.ranges.items() for a, b, u in lst}
        self._elf = {}
        self._index = {}
        self.by_name = collections.defaultdict(list)
        for s in syms:
            self.by_name[s.name].append(s)
        self.missing = set()

    # the parts of Dol's interface the porter uses
    def read(self, addr, size):
        return None

    def word(self, addr):
        return None

    def sda_bases(self):
        return None, None

    def unit_of(self, sec, addr):
        lst = self.ranges.get(sec)
        if not lst:
            return None
        i = bisect.bisect_right(self.starts[sec], addr) - 1
        if i >= 0 and lst[i][0] <= addr < lst[i][1]:
            return lst[i][2]
        return None

    def elf(self, unit):
        if unit not in self._elf:
            path = self.root / Path(unit).with_suffix(".o")
            try:
                e = Elf(path.read_bytes())
            except (OSError, ValueError, struct.error):
                e = None
                self.missing.add(unit)
            self._elf[unit] = e
            idx = collections.defaultdict(list)
            for i, sym in enumerate(e.syms if e else ()):
                if 0 < sym[5] < len(e.sh):
                    idx[(sym[0], sym[3])].append(i)
            self._index[unit] = idx
        return self._elf[unit]

    def _symbol(self, unit, name, kind):
        e = self.elf(unit)
        if e is None:
            return None, None
        cands = self._index[unit].get((name, kind), [])
        best = None
        for i in cands:
            if best is None or e.syms[i][4] != 0:  # prefer a global one
                best = i
        return e, best

    def func_words(self, f):
        unit = self.unit_of(f.section, f.addr)
        if unit is None:
            return None
        e, i = self._symbol(unit, f.name, 2)  # STT_FUNC
        if i is None:
            return None
        _, val, size, _, _, shndx = e.syms[i]
        b = e.section_bytes(shndx)
        if size != f.size or b is None or val + size > len(b):
            return None
        return list(struct.unpack_from(f">{size // 4}I", b, val))

    @staticmethod
    def fits(rng, size):
        """The object's section lays out like the split: same size, or short of
        it only by the alignment padding the split includes at its end."""
        return 0 <= (rng[1] - rng[0]) - size < 32

    def _src_addr(self, unit, e, sym_idx, addend):
        """Source-version address of an object symbol + addend: by name from
        the source config, else (a local without a config name, a section
        symbol) relative to the unit's split of that section, when the
        object's section is exactly as big as the split."""
        nm, val, size, typ, bind, shndx = e.syms[sym_idx]
        if nm and typ != 3:  # not STT_SECTION
            cands = self.by_name.get(nm, [])
            in_unit = [s for s in cands if self.unit_of(s.section, s.addr) == unit]
            pick = in_unit if in_unit else (cands if len(cands) == 1 and bind != 0 else [])
            if len(pick) == 1:
                return pick[0].addr + addend
        if 0 < shndx < len(e.sh):
            rng = self.split.get((unit, e.names[shndx]))
            if rng and self.fits(rng, e.section_size(shndx)):
                return rng[0] + val + addend
        return None

    def reloc_pairs(self, f, hit, dst, dst_sda):
        unit = self.unit_of(f.section, f.addr)
        e, i = self._symbol(unit, f.name, 2) if unit else (None, None)
        if i is None:
            return []
        _, val, size, _, _, shndx = e.syms[i]
        formed = formed_addresses(dst, hit, size, *dst_sda)
        out = []
        for off, typ, si, add in e.relocs.get(shndx, ()):
            # branch targets (R_PPC_REL24) only say something about code
            if not (val <= off < val + size) or typ not in (R_PPC_ADDR16_LO, R_PPC_EMB_SDA21):
                continue
            a_d = formed.get((off - val) // 4)
            if a_d is None or e.syms[si][4] == 2:
                # a weak target (an inline class's vtable, a JASMemPool copy)
                # resolves to whichever unit's copy the link kept
                continue
            a_s = self._src_addr(unit, e, si, add)
            if a_s is not None:
                out.append((a_s, a_d))
        return out

    def strong_pairs(self, porter):
        """extabindex/extab entries, .ctors pointers and data words holding a
        function address, from each object's relocations."""
        dst = porter.dst
        eu_fn = {}  # (unit, name) -> target address
        eu_by_name = collections.defaultdict(list)
        for s in porter.syms:
            if s.kind == "function" and s.new_addr is not None and s.status in ("same", "moved"):
                eu_fn[(self.unit_of(s.section, s.addr), s.name)] = s.new_addr
                eu_by_name[s.name].append(s.new_addr)

        def target(unit, nm):
            t = eu_fn.get((unit, nm))
            if t is None and len(eu_by_name.get(nm, ())) == 1:
                t = eu_by_name[nm][0]
            return t

        by_value = collections.defaultdict(list)
        for name in (".ctors", ".dtors", ".rodata", ".data", ".sdata", ".sdata2"):
            if name in dst.sections:
                s0, e0 = dst.sections[name]
                b = dst.read(s0, e0 - s0)
                for k in range(0, len(b) - 3, 4):
                    by_value[struct.unpack_from(">I", b, k)[0]].append(s0 + k)
        d_eti = {}
        if "extabindex" in dst.sections:
            s0, e0 = dst.sections["extabindex"]
            for a in range(s0, e0 - 11, 12):
                fn, _, ex = struct.unpack(">III", dst.read(a, 12))
                d_eti.setdefault(fn, (a, ex))
        src_by_sec = collections.defaultdict(list)
        for s in porter.syms:
            src_by_sec[s.section].append(s)
        for lst in src_by_sec.values():
            lst.sort(key=lambda s: s.addr)
        src_keys = {sec: [s.addr for s in lst] for sec, lst in src_by_sec.items()}

        def config_syms(sec, rng):
            lst = src_by_sec.get(sec, [])
            keys = src_keys.get(sec, [])
            seen, out = set(), []
            for s in lst[bisect.bisect_left(keys, rng[0]):bisect.bisect_left(keys, rng[1])]:
                if s.addr not in seen:
                    seen.add(s.addr)
                    out.append(s)
            return out

        for uname, _ in self.units:
            unit = uname[:-1]
            e = self.elf(unit)
            if e is None:
                continue
            for idx, secname in enumerate(e.names):
                rels = e.relocs.get(idx, ())
                if not rels:
                    continue
                if secname == "extabindex":
                    self._extab_pairs(porter, unit, e, idx, rels, target, d_eti, config_syms)
                    continue
                rng = self.split.get((unit, secname))
                if not rng:
                    continue
                exact = self.fits(rng, e.section_size(idx))
                for off, typ, si, add in rels:
                    if typ != R_PPC_ADDR32 or add:
                        continue
                    t = target(unit, e.syms[si][0])
                    if t is None:
                        continue
                    us_loc = self._loc_in_data(unit, e, idx, off, rng if exact else None)
                    locs = by_value.get(t, [])
                    if us_loc is not None and len(locs) == 1:
                        porter.strong[us_loc].append(locs[0])

    def _loc_in_data(self, unit, e, idx, off, exact_rng):
        """Source address of byte `off` of an object's data section: through
        the named symbol holding it, or the split when sizes agree."""
        for nm, val, size, typ, bind, shndx in e.syms:
            if shndx == idx and typ == 1 and val <= off < val + max(size, 1) and nm:
                if bind == 2:  # weak: the link may have kept another unit's copy
                    return None
                cands = [s for s in self.by_name.get(nm, ()) if self.unit_of(s.section, s.addr) == unit]
                if len(cands) == 1:
                    return cands[0].addr + (off - val)
        return exact_rng[0] + off if exact_rng else None

    def _extab_pairs(self, porter, unit, e, idx, rels, target, d_eti, config_syms):
        """The object lists, in order, the functions with an extabindex entry;
        the original link dropped the entries of weak functions kept from
        another unit. Pair them with the unit's entries in the source config
        by position when the counts agree (all of them, or all but the weak
        ones), then each with the target's entry for the same function."""
        fns = [(off, e.syms[si]) for off, typ, si, add in sorted(rels) if off % 12 == 0 and typ == R_PPC_ADDR32]
        eti_rng = self.split.get((unit, "extabindex"))
        etb_rng = self.split.get((unit, "extab"))
        if not eti_rng or not fns:
            return
        etis = config_syms("extabindex", eti_rng)
        etbs = config_syms("extab", etb_rng) if etb_rng else []
        for cand in (fns, [f for f in fns if f[1][4] != 2]):  # 2 = STB_WEAK
            if len(cand) == len(etis):
                break
        else:
            return
        for k, (off, sym) in enumerate(cand):
            t = target(unit, sym[0])
            if t is None or t not in d_eti:
                continue
            a, ex = d_eti[t]
            porter.strong[etis[k].addr].append(a)
            if len(etbs) == len(etis):
                porter.strong[etbs[k].addr].append(ex)

    def data_matches(self, sym, dst, addr):
        """The object's bytes of this data symbol equal the target's at addr
        (bytes a relocation covers left out)."""
        unit = self.unit_of(sym.section, sym.addr)
        if unit is None:
            return False
        e, i = self._symbol(unit, sym.name, 1)  # STT_OBJECT
        if i is None:
            return False
        _, val, size, _, _, shndx = e.syms[i]
        b = e.section_bytes(shndx)
        if b is None or size != sym.size or size < 4:
            return False
        t = dst.read(addr, size)
        if t is None:
            return False
        skip = set()
        for off, _, _, _ in e.relocs.get(shndx, ()):
            if val <= off < val + size:
                k = (off - val) & ~3
                skip.update(range(k, min(k + 4, size)))
        if len(skip) * 2 >= size:
            return False
        src = b[val:val + size]
        return all(src[k] == t[k] for k in range(size) if k not in skip)


def longest_increasing(pairs):
    """Indexes of the longest run of pairs whose second item increases."""
    tails, tails_i, prev = [], [], [None] * len(pairs)
    for i, (_, a) in enumerate(pairs):
        j = bisect.bisect_left(tails, a)
        if j == len(tails):
            tails.append(a)
            tails_i.append(i)
        else:
            tails[j] = a
            tails_i[j] = i
        prev[i] = tails_i[j - 1] if j else None
    keep = set()
    i = tails_i[-1] if tails_i else None
    while i is not None:
        keep.add(i)
        i = prev[i]
    return keep


def unit_index(units):
    """unit_of(section, address) from splits.txt units."""
    ranges = collections.defaultdict(list)
    for uname, secs in units:
        for sec, a, b, _ in secs:
            if sec != "#raw":
                ranges[sec].append((a, b, uname[:-1]))
    starts = {}
    for sec, lst in ranges.items():
        lst.sort()
        starts[sec] = [r[0] for r in lst]

    def unit_of(sec, addr):
        lst = ranges.get(sec)
        if not lst:
            return None
        i = bisect.bisect_right(starts[sec], addr) - 1
        return lst[i][2] if i >= 0 and lst[i][0] <= addr < lst[i][1] else None
    return unit_of


PLACEHOLDER = re.compile(r"^(fn|lbl|jumptable|dtor|gap|pad|zz|@etb|@eti|@stringBase\d*)_")


class _Anchor:
    """A placed word with no symbol (a split boundary anchor)."""
    kind, size, new_size = "anchor", 4, None


def fmt(v):
    return "?" if v is None else f"0x{v:08X}"


DEFAULT_SEGMENT_NAMES = {
    ("text", 0): ".init", ("text", 1): ".text", ("data", 0): "extab", ("data", 1): "extabindex",
    ("data", 2): ".ctors", ("data", 3): ".dtors", ("data", 4): ".rodata", ("data", 5): ".data",
    ("data", 6): ".sdata", ("data", 7): ".sdata2"}


def segment_names(dol, syms):
    """Which DOL segment each named section is, from the source symbols."""
    votes = collections.defaultdict(collections.Counter)
    for s in syms:
        if s.section in BSS_NAMES:
            continue
        for kind, idx, a, size, _ in dol.segments:
            if a <= s.addr < a + size:
                votes[(kind, idx)][s.section] += 1
    names = {seg: c.most_common(1)[0][0] for seg, c in votes.items()}
    # segments holding no symbols but a dtk default name
    for seg, name in DEFAULT_SEGMENT_NAMES.items():
        if seg not in names and name not in names.values():
            names[seg] = name
    return names


# --------------------------------------------------------------------------
# Writing the target config

def port(src_ver, dst_ver, src_dol_path, dst_dol_path, out_dir=None, quiet=False, source_objects=None,
         target_symbols=None):
    log = (lambda *a: None) if quiet else (lambda *a: print(*a, file=sys.stderr))
    cfg_src = ROOT / "config" / src_ver
    cfg_dst = Path(out_dir) if out_dir else ROOT / "config" / dst_ver
    dst = Dol(Path(dst_dol_path).read_bytes())
    syms = read_symbols(cfg_src / "symbols.txt")
    if source_objects:
        src = ObjSource(source_objects, read_splits(cfg_src / "splits.txt")[1], syms)
        names = DEFAULT_SEGMENT_NAMES
    else:
        src = Dol(Path(src_dol_path).read_bytes())
        want = (cfg_src / "build.sha1").read_text().split()[0]
        if src.sha1 != want:
            sys.exit(f"{src_dol_path}: SHA-1 {src.sha1}, expected {want} for {src_ver}")
        if src.sha1 == dst.sha1:
            log("note: source and target DOL are identical")
        names = segment_names(src, syms)
        src.name_sections(names)
    dst.name_sections(names)
    for name in src.sections:
        if name not in dst.sections:
            log(f"warning: target DOL has no {name}")
    p = Porter(src, dst, syms, log)
    p.unit_of = unit_index(read_splits(cfg_src / "splits.txt")[1])
    if target_symbols:
        for t in read_symbols(Path(target_symbols)):
            if t.kind == "function" and t.size:
                p.target_functions.setdefault(t.section, []).append((t.addr, t.size))
            elif t.size:
                p.target_objects.setdefault(t.section, []).append((t.addr, t.size))
            if not PLACEHOLDER.match(t.name):
                p.target_named[t.name] = t
            p.target_all.append(t)
    p.run()
    cfg_dst.mkdir(parents=True, exist_ok=True)

    # splits.txt
    header, units = read_splits(cfg_src / "splits.txt")
    split_issues = []
    entries = []  # (unit, [(sec, start, end, rest) or ("#raw", 0, 0, line)])
    for uname, secs in units:
        rows = []
        for sec, s, e, rest in secs:
            if sec == "#raw":
                rows.append((sec, 0, 0, rest))
                continue
            ns, ks = p.map_addr(sec, s)
            ne, ke = p.map_addr(sec, e)
            # The symbol at a unit's end belongs to the next unit, which the
            # target may link elsewhere; then the unit ends after its own last
            # symbol (plus the source's padding).
            own = p.unit_end(sec, s, e)
            if own is not None and ns is not None:
                own_end, pad = own
                # padding may differ (alignment), so the next unit may start up to
                # `pad` earlier than the source's padding would put it
                if ne is None or ne < max(ns, own_end) or ne - own_end > 0x100 + pad:
                    ne, ke = own_end + pad, "own_end"
            if ns is None or ne is None:
                split_issues.append(f"{uname[:-1]} {sec}: no such section in the target")
                continue
            # A unit doesn't shrink below nothing or grow to several times its
            # size between releases; such an end came from a misplaced symbol.
            if sec in (".ctors", ".dtors") and ne - ns != e - s:
                ne, ke = ns + (e - s), "source_size"  # one pointer per __sinit/__fini: the count doesn't change
            if ne < ns or (ne - ns) > 2 * (e - s) + 0x400:
                split_issues.append(f"{uname[:-1]} {sec}: end 0x{ne:08X} implausible for 0x{e - s:X} bytes at "
                                    f"0x{ns:08X}; kept the source size")
                ne, ke = ns + (e - s), "source_size"
            if ks in ("after_symbol", "section_offset") or ke in ("after_symbol", "section_offset"):
                split_issues.append(f"{uname[:-1]} {sec} 0x{s:08X}-0x{e:08X}: boundary not at a mapped symbol "
                                    f"({ks}/{ke}), placed at 0x{ns:08X}-0x{ne:08X}")
            rows.append((sec, ns, ne, rest, s, e))
        entries.append((uname, rows))
    if p.target_functions:
        snap_code_splits(p, entries)
    dropped = sanitize_splits(p, entries, split_issues)
    extab_from_table(p, entries, split_issues, dropped)
    dropped |= sanitize_splits(p, entries, split_issues, dropped)
    dropped |= order_splits(entries, split_issues, dropped)
    out = io.StringIO()
    out.write("\n".join(header) + "\n")
    for uname, rows in entries:
        out.write(uname + "\n")
        for row in rows:
            if row[0] == "#raw":
                out.write(row[3] + "\n")
            elif (uname[:-1], row[0]) not in dropped:
                out.write(f"\t{row[0]:<11} start:0x{row[1]:08X} end:0x{row[2]:08X}{row[3]}\n")
        out.write("\n")
    (cfg_dst / "splits.txt").write_text(out.getvalue().rstrip("\n") + "\n", encoding="utf-8")
    p.dropped = dropped

    # dtk's own analysis names some target functions (SDK signatures): those
    # names go where dtk puts them, and a guess that lands on another real
    # name dtk gave is dropped
    if p.target_named:
        at_named = {(t.section, t.addr): t.name for t in p.target_named.values()}
        for x in syms:
            t = p.target_named.get(x.name)
            if t is not None and t.section == x.section and t.kind != x.kind:
                x.new_addr, x.status = None, "unplaced"  # dtk adds its own (as a label, say)
            elif t is not None and t.section == x.section and x.new_addr != t.addr:
                x.new_addr, x.new_size, x.status = t.addr, (t.size if t.size != x.size and t.size else None), "dtk_named"
            elif x.new_addr is not None and x.status not in ("same", "moved") \
                    and at_named.get((x.section, x.new_addr), x.name) != x.name:
                x.new_addr, x.status = None, "unplaced"
        # one global name at two places: keep the first (a twin at the same
        # place, like a function and its label, stays)
        seen = {}
        for x in syms:
            key = (x.name, x.section)
            if x.new_addr is not None and x.status != "unplaced" and "scope:local" not in x.rest:
                if key in seen and seen[key] != x.new_addr:
                    x.new_addr, x.status = None, "unplaced"
                else:
                    seen[key] = x.new_addr

    # a label twin of a function (same name, same place) makes dtk's split
    # object define the name twice; the function is enough
    funcs_at = {(x.name, x.section, x.new_addr) for x in syms if x.kind == "function" and x.new_addr is not None}
    for x in syms:
        if x.kind == "label" and (x.name, x.section, x.new_addr) in funcs_at:
            x.new_addr, x.status = None, "unplaced"

    # a symbol may not straddle a split boundary (dtk refuses it)
    bounds = collections.defaultdict(set)
    for uname, rows in entries:
        for r in rows:
            if r[0] != "#raw" and (uname[:-1], r[0]) not in dropped:
                bounds[r[0]].update((r[1], r[2]))
    bounds = {k: sorted(v) for k, v in bounds.items()}
    for x in syms:
        if x.new_addr is None or x.status == "unplaced" or x.section in CODE_NAMES:
            continue
        size = x.new_size if x.new_size is not None else x.size
        b = bounds.get(x.section, [])
        i = bisect.bisect_right(b, x.new_addr)
        if i < len(b) and b[i] < x.new_addr + size:
            x.new_addr, x.status = None, "unplaced"
    # a `stripped` (weak common) twin of another symbol only came along with
    # the source's split of its unit
    at = collections.Counter((x.section, x.new_addr) for x in syms if x.new_addr is not None and x.status != "unplaced")
    for x in syms:
        if x.new_addr is not None and "stripped" in x.rest and at[(x.section, x.new_addr)] > 1:
            x.new_addr, x.status = None, "unplaced"
    # nor cut into data dtk's own analysis finds in the target (jump tables...)
    for sec, objs in p.target_objects.items():
        objs = sorted(objs)
        starts = [o[0] for o in objs]
        for x in syms:
            if x.section != sec or x.new_addr is None or x.status == "unplaced" or not x.size:
                continue
            size = x.new_size if x.new_size is not None else x.size
            i = bisect.bisect_left(starts, x.new_addr + size) - 1
            while i >= 0 and objs[i][0] + objs[i][1] > x.new_addr:
                if objs[i] != (x.new_addr, size):
                    x.new_addr, x.status = None, "unplaced"
                    break
                i -= 1
    # nor overlap another one: the less certain placement goes
    rank = lambda x: (0 if x.status.startswith(("referenced", "same")) else
                      1 if x.status.startswith(("unit", "in_function")) else 2 if x.status == "between" else 3)
    by_sec = collections.defaultdict(list)
    for x in syms:
        if x.new_addr is not None and x.status != "unplaced" and x.section not in CODE_NAMES and x.size:
            by_sec[x.section].append(x)
    for lst in by_sec.values():
        lst.sort(key=lambda x: (x.new_addr, -x.size))
        k = None  # the kept symbol reaching furthest
        for x in lst:
            if k is not None:
                k_end = k.new_addr + (k.new_size if k.new_size is not None else k.size)
                if x.new_addr < k_end and not (x.new_addr == k.new_addr and x.size == k.size):
                    loser = x if rank(x) >= rank(k) else k
                    loser.new_addr, loser.status = None, "unplaced"
                    if loser is x:
                        continue
            x_end = x.new_addr + (x.new_size if x.new_size is not None else x.size)
            if k is None or k.new_addr is None or x_end > k.new_addr + (k.new_size or k.size):
                k = x

    # hand corrections (port_overrides.txt in the target config, symbols.txt
    # syntax) win over everything above and survive the next run
    ov_path = cfg_dst / "port_overrides.txt"
    if ov_path.is_file():
        by_name = collections.defaultdict(list)
        for x in syms:
            by_name[x.name].append(x)
        for o in read_symbols(ov_path):
            hits = by_name.get(o.name)
            if hits:
                for x in hits:
                    x.section, x.new_addr, x.status = o.section, o.addr, "override"
                    x.new_size = o.size if o.size and o.size != x.size else None
            else:
                o.new_addr, o.status = o.addr, "override"
                syms.append(o)

    # symbols.txt (sorted by section order, then address, like dtk writes it)
    order = {n: i for i, n in enumerate([".init", "extab", "extabindex", ".text", ".ctors", ".dtors", ".rodata",
                                          ".data", ".bss", ".sdata", ".sbss", ".sdata2", ".sbss2"])}
    # @etb_/@eti_ (exception table entries) are dtk's own names: it recreates
    # them exactly from the target's extabindex table
    kept = [s for s in syms if s.new_addr is not None and s.status != "unplaced"
            and not (s.section in ("extab", "extabindex") and s.name.startswith(("@etb_", "@eti_")))]
    kept.sort(key=lambda s: (order.get(s.section, 99), s.new_addr, s.line_no))
    extra = []
    if p.target_all:
        ours = {x.name for x in kept}
        occupied = {(x.section, x.new_addr) for x in kept}
        for t in p.target_all:
            if PLACEHOLDER.match(t.name) and t.name in ours and (t.section, t.addr) not in occupied:
                # dtk would name this target address like one of our source-address
                # placeholders; give it a name of its own
                extra.append(f"{t.name}_{dst_ver} = {t.section}:0x{t.addr:08X};{t.rest}")
    (cfg_dst / "symbols.txt").write_text("".join(s.line() + "\n" for s in kept) + "".join(e + "\n" for e in extra),
                                         encoding="utf-8")


    # config.yml
    write_config_yml(cfg_src, cfg_dst, src_ver, dst_ver, dst, dst_dol_path, p)
    (cfg_dst / "build.sha1").write_text(f"{dst.sha1}  build/{dst_ver}/fsa_game_code.dol\n")

    # per-version TSVs with address columns
    for name, cols in (("game_units.tsv", ("text_start", "text_end")), ("lib_map.tsv", ("text_start", "text_end")),
                       ("tu_map.tsv", ("start", "end"))):
        if (cfg_src / name).is_file():
            port_tsv(cfg_src / name, cfg_dst / name, cols, p)
    for name in ("gen_game.tsv", "approved_symbol_changes.txt", "provenance_reviewed.txt"):
        if (cfg_src / name).is_file():
            (cfg_dst / name).write_text((cfg_src / name).read_text(encoding="utf-8"), encoding="utf-8")
    if (cfg_src / "blobs.txt").is_file():
        port_blobs(cfg_src / "blobs.txt", cfg_dst / "blobs.txt", syms)

    # per-unit report
    unit_rows = unit_table(units, syms, p)
    with open(cfg_dst / "port_units.tsv", "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\n")
        w.writerow(["unit", "functions", "same", "moved", "changed", "resized", "unplaced", "data_guesses", "verdict"])
        for row in unit_rows:
            w.writerow(row)
    write_report(cfg_dst / "port_report.md", src_ver, dst_ver, src, dst, syms, p, split_issues, unit_rows)
    counts = collections.Counter(s.status for s in syms)
    log(f"{dst_ver}: wrote {cfg_dst} ({len(kept)} of {len(syms)} symbols placed; " +
        ", ".join(f"{k} {v}" for k, v in sorted(counts.items(), key=lambda kv: -kv[1])) + ")")
    log(f"{len(split_issues)} split issues; see {cfg_dst / 'port_report.md'}")
    return p, split_issues


def snap_code_splits(p, entries):
    """Code splits begin and end at function boundaries of the target (dtk's
    own analysis): each moves to the nearest one. A start and an end that
    were the same address stay the same."""
    for sec in CODE_NAMES:
        bounds = set()
        for a, size in p.target_functions.get(sec, ()):
            bounds.update((a, a + size))
        rng = p.dst.sections.get(sec)
        if rng:
            bounds.update(rng)
        bounds = sorted(bounds)
        if not bounds:
            continue

        def snap(x):
            i = bisect.bisect_left(bounds, x)
            near = [bounds[k] for k in (i - 1, i) if 0 <= k < len(bounds)]
            return min(near, key=lambda b: (abs(b - x), b))
        for uname, rows in entries:
            for k, r in enumerate(rows):
                if r[0] == sec:
                    rows[k] = (sec, snap(r[1]), snap(r[2])) + tuple(r[3:])
    # data splits may not cut through an object dtk's analysis finds
    for sec, objs in p.target_objects.items():
        objs = sorted(objs)
        starts = [o[0] for o in objs]

        def out_of(x):
            i = bisect.bisect_right(starts, x) - 1
            if i >= 0 and objs[i][0] < x < objs[i][0] + objs[i][1]:
                a0, a1 = objs[i][0], objs[i][0] + objs[i][1]
                return a0 if x - a0 <= a1 - x else a1
            return x
        for uname, rows in entries:
            for k, r in enumerate(rows):
                if r[0] == sec:
                    rows[k] = (sec, out_of(r[1]), out_of(r[2])) + tuple(r[3:])


def extab_from_table(p, entries, issues, dropped=()):
    """A unit's extabindex entries are those of the functions in its .text;
    its extab runs from its first entry's extab pointer to the next entry's.
    Read both from the target's own table instead of mapping them."""
    dst = p.dst
    if "extabindex" not in dst.sections or "extab" not in dst.sections:
        return
    s0, e0 = dst.sections["extabindex"]
    table = []
    for a in range(s0, e0 - 11, 12):
        fn, _, ex = struct.unpack(">III", dst.read(a, 12))
        if not any(r[0] <= fn < r[1] for n, r in dst.sections.items() if n in CODE_NAMES):
            break  # _eti_init_info follows the entries
        table.append((fn, a, ex))
    fns = [t[0] for t in table]
    ex_end = dst.sections["extab"][1]
    for uname, rows in entries:
        text = next((r for r in rows if r[0] == ".text"), None)
        if text is None or (uname[:-1], ".text") in dropped:
            continue
        i, j = bisect.bisect_left(fns, text[1]), bisect.bisect_left(fns, text[2])
        new = {}
        if j > i:
            new["extabindex"] = (table[i][1], table[j - 1][1] + 12)
            new["extab"] = (table[i][2], table[j][2] if j < len(table) else ex_end)
        for k, r in enumerate(rows):
            if r[0] in ("extab", "extabindex"):
                if r[0] in new:
                    rows[k] = (r[0],) + new.pop(r[0]) + tuple(r[3:])
                else:
                    rows[k] = (r[0], 0, 0) + tuple(r[3:])  # none left: sanitize drops it
                    issues.append(f"{uname[:-1]} {r[0]}: no entries for its functions in the target")
        # a unit the target gave entries it didn't have keeps them unsplit (dtk's own units)


def order_splits(entries, issues, dropped):
    """dtk derives one link order from all sections, so every section must
    list the units in the same order. .text decides (its placement is the
    surest); in each other section the ranges out of that order (outside its
    longest run that agrees) are dropped."""
    order = {}
    for uname, rows in entries:
        t = next((r for r in rows if r[0] in (".text", ".init") and (uname[:-1], r[0]) not in dropped), None)
        if t is not None:
            order[uname[:-1]] = (t[0] != ".init", t[1])
    out = set()
    secs = {r[0] for _, rows in entries for r in rows if r[0] not in ("#raw", ".text", ".init")}
    # (the linker script puts __init_cpp_exceptions' .ctors/.dtors entries
    # first, whatever the link order)
    for sec in secs:
        lst = []
        for uname, rows in entries:
            u = uname[:-1]
            for r in rows:
                if r[0] == sec and (u, sec) not in dropped and u in order \
                        and not (sec in (".ctors", ".dtors") and u.endswith("__init_cpp_exceptions.cpp")):
                    lst.append((order[u], r[1], u))
        lst.sort()
        keep = longest_increasing([(x[2], x[1]) for x in lst])
        for i, (_, a, u) in enumerate(lst):
            if i not in keep:
                out.add((u, sec))
                issues.append(f"{sec}: {u} at 0x{a:08X} is out of the units' .text order; dropped")
    return out


def sanitize_splits(p, entries, issues, already=()):
    """dtk needs each section's unit ranges in the section, non-empty and
    disjoint. Where the mapping left two overlapping, the range with fewer
    exactly placed symbols in it is dropped (its bytes go to dtk's own
    units; the unit can't link until someone splits it by hand)."""
    good = ("same", "moved", "referenced", "referenced+resized")
    placed = collections.defaultdict(list)
    for sym in p.syms:
        if sym.new_addr is not None and sym.status in good:
            placed[sym.section].append(sym.new_addr)
    for lst in placed.values():
        lst.sort()

    def score(sec, a, b):
        lst = placed.get(sec, [])
        return bisect.bisect_left(lst, b) - bisect.bisect_left(lst, a)

    dropped = set()
    by_sec = collections.defaultdict(list)
    for uname, rows in entries:
        for i, row in enumerate(rows):
            if row[0] == "#raw" or (uname[:-1], row[0]) in already:
                continue
            sec, a, b = row[0], row[1], row[2]
            rng = p.dst.sections.get(sec)
            if rng and a < rng[1] < b:  # padding past the section's last byte
                b = rng[1]
                rows[i] = (sec, a, b) + tuple(row[3:])
            if b <= a or not rng or a < rng[0] or b > rng[1]:
                dropped.add((uname[:-1], sec))
                issues.append(f"{sec}: {uname[:-1]} 0x{a:08X}-0x{b:08X} is empty or outside the section; dropped")
                continue
            by_sec[sec].append((a, b, uname[:-1]))
    for sec, lst in by_sec.items():
        lst.sort()
        kept = []
        for a, b, u in lst:
            if kept and a < kept[-1][1]:
                ka, kb, ku = kept[-1]
                if score(sec, a, b) > score(sec, ka, kb):
                    kept[-1] = (a, b, u)
                    dropped.add((ku, sec))
                    issues.append(f"{sec}: {ku} (0x{ka:08X}-0x{kb:08X}) overlapped {u} (0x{a:08X}-0x{b:08X}); "
                                  f"{ku}'s range dropped")
                else:
                    dropped.add((u, sec))
                    issues.append(f"{sec}: {u} (0x{a:08X}-0x{b:08X}) overlapped {ku} (0x{ka:08X}-0x{kb:08X}); "
                                  f"{u}'s range dropped")
                continue
            kept.append((a, b, u))
    return dropped


def write_config_yml(cfg_src, cfg_dst, src_ver, dst_ver, dst, dst_dol_path, p):
    text = (cfg_src / "config.yml").read_text(encoding="utf-8")
    dol_rel = Path(DEFAULT_DOL.get(dst_ver, f"orig/{dst_ver}/sys/main.dol"))
    try:
        dol_rel = Path(dst_dol_path).resolve().relative_to(ROOT)
    except ValueError:
        pass
    base, obj = str(dol_rel.parent.parent), str(Path(*dol_rel.parts[-2:]))
    text = re.sub(r"^object_base:.*$", f"object_base: {base}", text, flags=re.M)
    text = re.sub(r"^object:.*$", f"object: {obj}", text, flags=re.M)
    text = re.sub(r"^hash:.*$", f"hash: {dst.sha1}", text, flags=re.M)
    text = text.replace(f"config/{src_ver}/", f"config/{dst_ver}/").replace(f"build/{src_ver}/", f"build/{dst_ver}/")

    def block(m):
        sec, addr = m.group(1), int(m.group(2), 16)
        na, how = p.map_addr(sec, addr)
        rng = dst.sections.get(sec)
        if na is None or not rng or not rng[0] <= na < rng[1]:
            return f"# - source: {sec}:0x{addr:08X}  # port_version.py: {src_ver} address, not placed in {dst_ver}"
        note = "" if how == "symbol" else f"  # port_version.py: {how}, check by hand"
        return f"- source: {sec}:0x{na:08X}{note}"
    text = re.sub(r"^- source: (\S+):0x([0-9A-Fa-f]+)", block, text, flags=re.M)
    # extracted blobs whose symbol didn't get a place: leave them out
    placed = {x.name for x in p.syms if x.new_addr is not None and x.status != "unplaced"}
    lines, skip = [], False
    for line in text.splitlines():
        m = re.match(r"^- symbol: (\S+)", line)
        if m:
            skip = m.group(1) not in placed
            if skip:
                lines.append(f"# - symbol: {m.group(1)}  # port_version.py: not placed in {dst_ver}; extract by hand")
                continue
        elif skip and line.startswith("  "):
            lines.append("#" + line)
            continue
        else:
            skip = False
        lines.append(line)
    # a list whose items were all commented out must still be a list
    for i, line in enumerate(lines):
        if re.match(r"^(block_relocations|extract):\s*$", line):
            items = [x for x in lines[i + 1:] if re.match(r"^\S", x) and not x.startswith("#")]
            nxt = items[0] if items else ""
            if not nxt.startswith("- "):
                lines[i] = line.rstrip() + " []"
    text = "\n".join(lines) + "\n"
    header = (f"# Written by tools/port_version.py from config/{src_ver}/config.yml for {dst_ver}.\n"
              f"# Comments below still name {src_ver} addresses.\n")
    (cfg_dst / "config.yml").write_text(header + text, encoding="utf-8")


def port_tsv(src_path, dst_path, cols, p):
    with open(src_path, encoding="utf-8", newline="") as f:
        rows = list(csv.reader(f, delimiter="\t"))
    if not rows:
        return
    head = rows[0]
    idx = [head.index(c) for c in cols if c in head]
    for row in rows[1:]:
        old_span = None
        if len(idx) == 2 and all(k < len(row) and row[k].startswith("0x") for k in idx):
            old_span = int(row[idx[1]], 16) - int(row[idx[0]], 16)
        for k in idx:
            if k < len(row) and row[k].startswith("0x"):
                a = int(row[k], 16)
                for sec in (".text", ".init"):
                    r = p.src.sections.get(sec)
                    if r and r[0] <= a <= r[1]:
                        na, _ = p.map_addr(sec, a)
                        if na is not None:
                            row[k] = f"0x{na:08X}"
                        break
        if "size" in head and old_span is not None:
            # the size column changes by what the span changed (it isn't always end - start)
            k = head.index("size")
            if k < len(row) and row[k].startswith("0x"):
                new_span = int(row[idx[1]], 16) - int(row[idx[0]], 16)
                row[k] = f"0x{int(row[k], 16) + new_span - old_span:X}"
    with open(dst_path, "w", encoding="utf-8", newline="") as f:
        csv.writer(f, delimiter="\t", lineterminator="\n").writerows(rows)


def port_blobs(src_path, dst_path, syms):
    by_name = {s.name: s for s in syms}
    out = []
    for line in src_path.read_text(encoding="utf-8").splitlines():
        parts = line.split(" ")
        if line.startswith("blob ") and len(parts) > 4 and parts[1] in by_name:
            s = by_name[parts[1]]
            if s.new_addr is not None:
                parts[3] = f"0x{s.new_addr:08X}"
                parts[4] = f"0x{(s.new_size if s.new_size is not None else s.size):X}"
            line = " ".join(parts)
        out.append(line)
    dst_path.write_text("\n".join(out) + "\n", encoding="utf-8")


def unit_table(units, syms, p):
    rows = []
    by_sec = collections.defaultdict(list)
    for sym in syms:
        by_sec[sym.section].append(sym)
    keys = {}
    for sec, lst in by_sec.items():
        lst.sort(key=lambda s: s.addr)
        keys[sec] = [s.addr for s in lst]
    for uname, secs in units:
        name = uname[:-1]
        c = collections.Counter()
        guesses = 0
        for sec, s, e, _ in secs:
            if sec not in keys:
                continue
            lst = by_sec[sec]
            for sym in lst[bisect.bisect_left(keys[sec], s):bisect.bisect_left(keys[sec], e)]:
                if sym.kind == "function" and sec in CODE_NAMES:
                    c[sym.status] += 1
                elif sym.status in ("guess", "unplaced"):
                    guesses += 1
        total = sum(c.values())
        if c["unplaced"] or any((name, sec) in getattr(p, "dropped", ()) for sec, _, _, _ in secs):
            verdict = "needs_splits_by_hand"
        elif c["changed"] or c["resized"]:
            verdict = "code_differs"
        elif guesses:
            verdict = "check_data"
        else:
            verdict = "try_unchanged"
        rows.append([name, total, c["same"], c["moved"], c["changed"], c["resized"], c["unplaced"], guesses, verdict])
    return rows


def write_report(path, src_ver, dst_ver, src, dst, syms, p, split_issues, unit_rows):
    L = []
    L.append(f"# Port {src_ver} -> {dst_ver}\n")
    L.append("Written by `tools/port_version.py`. Nothing here is a match: units count for "
             f"{dst_ver} only once they link byte-identically (docs/EU_PORT.md).\n")
    if isinstance(src, ObjSource):
        L.append(f"- source: compiled objects under `{src.root}` ({len(src._elf) - len(src.missing)} read, "
                 f"{len(src.missing)} missing: {', '.join(sorted(src.missing)[:10])}); target DOL SHA-1 `{dst.sha1}`")
    else:
        L.append(f"- source DOL SHA-1 `{src.sha1}`, target DOL SHA-1 `{dst.sha1}`")
    for n in p.notes:
        L.append(f"- {n}")
    L.append("\n## Sections\n\n| section | " + src_ver + " | " + dst_ver + " | size change |\n|---|---|---|--:|")
    for name, (s, e) in src.sections.items():
        d = dst.sections.get(name)
        if d:
            L.append(f"| {name} | 0x{s:08X}-0x{e:08X} | 0x{d[0]:08X}-0x{d[1]:08X} | {(d[1] - d[0]) - (e - s):+#x} |")
    c = collections.Counter((s.section in CODE_NAMES and s.kind == "function", s.status) for s in syms)
    L.append("\n## Symbols\n\n| kind | status | count |\n|---|---|--:|")
    for (fn, st), n in sorted(c.items(), key=lambda kv: (not kv[0][0], -kv[1])):
        L.append(f"| {'function' if fn else 'other'} | {st} | {n} |")
    L.append("\nStatus: `same`/`moved` = identical after masking relocations; `changed` = differs, same size "
             "and place; `resized` = alone in a gap of another size; `unplaced` = left out of symbols.txt; "
             "`referenced` = offset from address pairs; `same_bytes` = bytes equal at a neighbour's offset; "
             "`between` = both neighbours agree; `guess` = neighbours disagree, previous one's offset used; "
             "`unit` = the offset most of its unit's referenced symbols in that section agree on.\n")
    verdicts = collections.Counter(r[-1] for r in unit_rows)
    L.append("## Units\n")
    for v, n in verdicts.most_common():
        L.append(f"- {v}: {n}")
    L.append("\nPer unit: `port_units.tsv`.\n")
    for title, st in (("Changed functions", "changed"), ("Resized functions", "resized"),
                      ("Unplaced functions", "unplaced")):
        lst = [s for s in syms if s.section in CODE_NAMES and s.kind == "function" and s.status == st]
        if lst:
            L.append(f"## {title} ({len(lst)})\n")
            for s in lst[:2000]:
                na = fmt(s.new_addr) if s.new_addr is not None else "-"
                L.append(f"- `{s.name}` {src_ver} 0x{s.addr:08X} size 0x{s.size:X} -> {na}"
                         + (f" size 0x{s.new_size:X}" if s.new_size is not None else ""))
            L.append("")
    nc = getattr(p, "new_code", [])
    if nc:
        L.append(f"## Code only in {dst_ver} ({len(nc)})\n")
        L.append("Between two placed functions the target has more bytes than the source: a new function "
                 "or a grown one. splits.txt gives it to the unit of the function before it; check which "
                 "unit it belongs to.\n")
        for sec, at, n, a, b in nc[:2000]:
            L.append(f"- {sec} 0x{at:08X}, 0x{n:X} bytes, after `{a}`, before `{b}`")
        L.append("")
    g = [s for s in syms if s.status == "guess"]
    if g:
        L.append(f"## Data placed by guess ({len(g)})\n")
        for s in g[:2000]:
            L.append(f"- `{s.name}` {s.section} 0x{s.addr:08X} -> {fmt(s.new_addr)}")
        L.append("")
    if split_issues:
        L.append(f"## Split issues ({len(split_issues)})\n")
        L.extend(f"- {x}" for x in split_issues[:2000])
        L.append("")
    path.write_text("\n".join(L) + "\n", encoding="utf-8")


# --------------------------------------------------------------------------
# Self-test on a synthetic pair of DOLs

def _asm_lis(rd, imm):
    return (15 << 26) | (rd << 21) | (imm & 0xFFFF)


def _asm_addi(rd, ra, imm):
    return (14 << 26) | (rd << 21) | (ra << 16) | (imm & 0xFFFF)


def _asm_ori(rd, ra, imm):
    return (24 << 26) | (ra << 21) | (rd << 16) | (imm & 0xFFFF)


def _asm_lwz(rd, ra, imm):
    return (32 << 26) | (rd << 21) | (ra << 16) | (imm & 0xFFFF)


def _asm_bl(pc, target):
    return (18 << 26) | ((target - pc) & 0x3FFFFFC) | 1


BLR = 0x4E800020


def _build_dol(funcs, text_base, data_base, data_words, sdata_base, sdata_words, sda, extra_init=()):
    """funcs: list of (name, body(addr, syms) -> words). Returns (dol bytes, {name: addr})."""
    addrs, a = {}, text_base
    sizes = {}
    for name, body in funcs:
        addrs[name] = a
        n = len(body(a, collections.defaultdict(int)))
        sizes[name] = n * 4
        a += n * 4
    text = []
    for name, body in funcs:
        text += body(addrs[name], addrs)
    init_base = 0x80003100
    init = [_asm_lis(13, sda >> 16), _asm_ori(13, 13, sda & 0xFFFF),
            _asm_lis(2, (sda + 0x8000) >> 16), _asm_ori(2, 2, (sda + 0x8000) & 0xFFFF), BLR, *extra_init]
    segs = [(init_base, init), (text_base, text)]
    dsegs = [(0x80005600, [0] * 4), (0x80005700, [0] * 3), (0x80005800, [addrs[funcs[0][0]], 0]),
             (0x80005900, [0, 0]), (0x80005A00, [0x11223344] * 4), (data_base, data_words),
             (sdata_base, sdata_words), (sdata_base + 0x100, [0x3F800000, 0])]
    header = bytearray(0x100)
    blob = bytearray()
    off = 0x100

    def put(i, base, words):
        nonlocal off
        b = struct.pack(f">{len(words)}I", *words)
        struct.pack_into(">I", header, 4 * i, off)
        struct.pack_into(">I", header, 0x48 + 4 * i, base)
        struct.pack_into(">I", header, 0x90 + 4 * i, len(b))
        blob.extend(b)
        off += len(b)
    for i, (base, words) in enumerate(segs):
        put(i, base, words)
    for i, (base, words) in enumerate(dsegs):
        put(7 + i, base, words)
    struct.pack_into(">III", header, 0xD8, data_base + 0x800, 0x1000, init_base)
    return bytes(header + blob), addrs, sizes


def self_test():
    import tempfile

    def f_main(target_data, callee):
        def body(a, syms):
            return [_asm_lis(3, (target_data + 0x8000) >> 16), _asm_addi(3, 3, target_data & 0xFFFF),
                    _asm_lis(4, 0), _asm_lwz(4, 4, 0x10),          # constant offset off r4, not an address
                    _asm_lwz(5, 13, -0x7FF0),                       # small-data load
                    _asm_bl(a + 20, syms[callee]), BLR]
        return body

    def f_plain(n, k):
        return lambda a, syms: [_asm_addi(3, 1, k + i) for i in range(n)] + [BLR]

    def make(variant):
        eu = variant == "eu"
        data_base = 0x80010000 + (0x40 if eu else 0)
        funcs = [("main", f_main(data_base + 8, "helper")),
                 ("helper", f_plain(6, 1))]
        if eu:
            funcs.append(("eu_only", f_plain(9, 50)))
        funcs += [("changed", f_plain(4, 100 if not eu else 200)),
                  ("tail", f_plain(5, 7)),
                  ("grown", f_plain(3 if not eu else 6, 300)),
                  ("last", f_plain(8, 9))]
        sdata_base = 0x80020000 + (0x20 if eu else 0)
        sda = sdata_base + 0x8000
        data_words = [1, 2, 3, 4, 5, 6, 7, 8]
        return _build_dol(funcs, 0x80006000, data_base, data_words, sdata_base,
                          [0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x11, 0x22], sda)

    us, us_a, us_s = make("us")
    eu, eu_a, _ = make("eu")
    us_sda = 0x80028000
    syms_txt = []
    for n in ("main", "helper", "changed", "tail", "grown", "last"):
        syms_txt.append(f"{n} = .text:0x{us_a[n]:08X}; // type:function size:0x{us_s[n]:X} scope:global")
    syms_txt.append("label_in_tail = .text:0x%08X; // type:label scope:local" % (us_a["tail"] + 8))
    syms_txt.append("table = .data:0x80010008; // type:object size:0x8 scope:global")
    syms_txt.append("table2 = .data:0x80010010; // type:object size:0x10 scope:global")
    syms_txt.append("sdvar = .sdata:0x%08X; // type:object size:0x4 scope:global" % ((us_sda - 0x7FF0)))
    with tempfile.TemporaryDirectory() as td:
        td = Path(td)
        cfg = td / "config" / "SRC"
        cfg.mkdir(parents=True)
        (cfg / "symbols.txt").write_text("\n".join(syms_txt) + "\n")
        (cfg / "splits.txt").write_text(
            "Sections:\n\t.text       type:code align:32\n\n"
            f"a.c:\n\t.text       start:0x{us_a['main']:08X} end:0x{us_a['changed']:08X}\n"
            f"\t.data       start:0x80010000 end:0x80010010\n\n"
            f"b.c:\n\t.text       start:0x{us_a['changed']:08X} end:0x{us_a['grown']:08X}\n\n")
        (cfg / "config.yml").write_text("object_base: orig\nobject: sys/main.dol\nhash: x\n"
                                        "splits: config/SRC/splits.txt\nsymbols: config/SRC/symbols.txt\n")
        (cfg / "build.sha1").write_text(hashlib.sha1(us).hexdigest() + "  build/SRC/fsa_game_code.dol\n")
        (td / "us.dol").write_bytes(us)
        (td / "eu.dol").write_bytes(eu)
        global ROOT
        old = ROOT
        ROOT = td
        try:
            p, issues = port("SRC", "DST", td / "us.dol", td / "eu.dol", quiet=True)
        finally:
            ROOT = old
        out = {}
        for line in (td / "config" / "DST" / "symbols.txt").read_text().splitlines():
            m = SYM_RE.match(line)
            out[m.group(1)] = int(m.group(3), 16)
        splits = (td / "config" / "DST" / "splits.txt").read_text()
    st = {s.name: s.status for s in p.syms}
    checks = [
        ("main moved", out.get("main") == eu_a["main"] and st["main"] in ("same", "moved")),
        ("helper matched", out.get("helper") == eu_a["helper"]),
        ("changed placed in place", out.get("changed") == eu_a["changed"] and st["changed"] == "changed"),
        ("tail matched after insert", out.get("tail") == eu_a["tail"] and st["tail"] == "moved"),
        ("grown resized", out.get("grown") == eu_a["grown"] and st["grown"] == "resized"),
        ("last matched", out.get("last") == eu_a["last"]),
        ("label follows function", out.get("label_in_tail") == eu_a["tail"] + 8),
        ("data by reference", out.get("table") == 0x80010048 and st["table"] == "referenced"),
        ("data by bytes", out.get("table2") == 0x80010050),
        ("sdata by r13", out.get("sdvar") == (us_sda - 0x7FF0) + 0x20 and st["sdvar"] == "referenced"),
        ("split end at mapped symbol", f"end:0x{eu_a['changed']:08X}" in splits),
        ("no split issues", not issues),
    ]
    ok = True
    for name, good in checks:
        print(("ok   " if good else "FAIL ") + name)
        ok &= good
    if not ok:
        print("statuses:", st, "\nout:", {k: hex(v) for k, v in out.items()}, "\nissues:", issues)
    return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--from", dest="src", default="G4SE01")
    ap.add_argument("--to", dest="dst", default="G4SP01")
    ap.add_argument("--source-dol")
    ap.add_argument("--target-dol")
    ap.add_argument("--target-symbols", metavar="FILE",
                    help="the target's functions from dtk's own analysis (a symbols.txt dtk wrote for the "
                         "target with no names given, e.g. build/G4SP01/dtk_symbols.txt): functions are then "
                         "matched only at those starts, unique ones first (docs/EU_PORT.md)")
    ap.add_argument("--source-objects", metavar="DIR",
                    help="no source DOL: take the source version's bytes from its compiled objects "
                         "(DIR/<unit>.o, e.g. build/G4SE01/src); see docs/EU_PORT.md")
    ap.add_argument("--out", help="write here instead of config/<to>/")
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args()
    if args.self_test:
        sys.exit(0 if self_test() else 1)
    src_dol = Path(args.source_dol or ROOT / DEFAULT_DOL.get(args.src, f"orig/{args.src}/sys/main.dol"))
    dst_dol = Path(args.target_dol or ROOT / DEFAULT_DOL.get(args.dst, f"orig/{args.dst}/sys/main.dol"))
    need = [(dst_dol, args.dst)] + ([] if args.source_objects else [(src_dol, args.src)])
    for p, what in need:
        if not p.is_file():
            sys.exit(f"{p}: missing. Extract {what}'s main.dol there (docs/EU_PORT.md).")
    port(args.src, args.dst, src_dol, dst_dol, args.out, source_objects=args.source_objects,
         target_symbols=args.target_symbols)


if __name__ == "__main__":
    main()
