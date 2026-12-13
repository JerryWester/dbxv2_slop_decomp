#!/usr/bin/env python3
"""Build a hybrid module: our compiled functions patched over the original.

  python tools/hybrid.py xgcore [-o OUT] [--matching-only] [--unit NAME ...]
                         [--exclude-unit NAME ...] [--exclude FUNC ...]

Reads the original image (orig/<file>, or the SteamStub-unpacked copy in
build/ for DBXV2) and the compiled base objects in build/<module>/base/, and
writes build/hybrid/<file> plus a .map report beside it. Run `ninja` first.

How it works:
  * Hooks: every function listed in units.toml whose symbols.txt name is
    defined by its unit's compiled object is "ours". Its original entry point
    is overwritten with `jmp rel32` to our copy, so every caller (direct
    calls, vtables, exports, other DLLs) reaches our code.
  * Linking: the hooked functions, and everything of ours they reference
    (inline COMDATs, string literals, unwind data, catch funclets), are laid
    out in new PE sections. References to anything we do not hook resolve to
    the original image:
      - names in config/<module>/symbols.txt;
      - names inferred from exactly matching functions: where our object has
        a relocation, the original instruction encodes the original address;
      - exception handlers inferred the same way from matching unwind info;
      - __imp_X import slots (and `jmp [__imp_X]` thunks for direct calls).
    Data that exists in the original (globals, statics, vtables, security
    cookie) always resolves to the original storage, so state is shared.
  * Unwind data: our .pdata entries are appended to a copy of the original
    exception directory, so exceptions and stack walks work through our code.
  * Base relocations: our absolute pointers are added to a rebuilt .reloc
    table, and original entries under the hook patches are dropped.
A hooked function whose references cannot all be resolved is left original
(listed in the map). --matching-only hooks only functions that match exactly,
which tests the linker itself: the map then verifies that every relocation of
our copy reaches the same target as the original instruction.

The output is game code: it stays under build/ and is never committed.
See docs/hybrid.md.
"""
import argparse, bisect, difflib, os, struct, sys, tomllib
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone
import pefile
from fncmp import read_coff, matches
from xv2split import load_symbols, full_size

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MODULES = {  # module: (original file, image used for patching)
    "xgcore": ("xgcore.dll", "orig/xgcore.dll"),
    "render_pass_x64": ("render_pass_x64.dll", "orig/render_pass_x64.dll"),
    "DBXV2": ("DBXV2.exe", "build/DBXV2/DBXV2.exe"),
}

# COFF
REL_ADDR64, REL_ADDR32, REL_ADDR32NB, REL_REL32 = 1, 2, 3, 4
REL_SECTION, REL_SECREL = 0xA, 0xB
SCN_CNT_CODE, SCN_CNT_INIT, SCN_CNT_UNINIT = 0x20, 0x40, 0x80
SCN_LNK_INFO, SCN_LNK_REMOVE, SCN_LNK_COMDAT = 0x200, 0x800, 0x1000
SCN_NRELOC_OVFL = 0x01000000
SCN_MEM_EXECUTE, SCN_MEM_READ, SCN_MEM_WRITE = 0x20000000, 0x40000000, 0x80000000
SYM_EXTERNAL, SYM_STATIC, SYM_WEAK = 2, 3, 105
COMDAT_ASSOCIATIVE = 5
SKIP_PREFIXES = (".debug", ".CRT$", ".chks64", ".voltbl", ".gfids", ".giats", ".gljmp",
                 ".gehcont", ".sxdata", ".rtc$", ".drectve", ".cormeta")
UNW_FLAG_EHANDLER, UNW_FLAG_UHANDLER, UNW_FLAG_CHAININFO = 1, 2, 4


def align(x, a):
    return (x + a - 1) // a * a


class Sym:
    __slots__ = ("index", "name", "value", "sec", "typ", "cls", "aux")

    def __init__(self, index, name, value, sec, typ, cls, aux):
        self.index, self.name, self.value, self.sec = index, name, value, sec
        self.typ, self.cls, self.aux = typ, cls, aux


class Sec:
    __slots__ = ("obj", "num", "name", "data", "size", "relocs", "ch", "selection", "assoc")

    def __init__(self, obj, num, name, data, size, relocs, ch):
        self.obj, self.num, self.name, self.data, self.size = obj, num, name, data, size
        self.relocs, self.ch = relocs, ch
        self.selection, self.assoc = 0, 0

    @property
    def key(self):
        return (self.obj.path, self.num)

    @property
    def align(self):
        n = (self.ch >> 20) & 0xF
        return 1 << (n - 1) if n else 16

    def __repr__(self):
        return f"{os.path.basename(self.obj.path)}:{self.name}#{self.num}"


class Obj:
    """A whole AMD64 COFF object: sections, relocations and symbols."""

    def __init__(self, path, unit=None):
        self.path, self.unit = path, unit
        d = open(path, "rb").read()
        machine, nsec, _, symoff, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d)
        if machine != 0x8664:
            raise ValueError(f"{path}: not an AMD64 COFF object (bigobj is not supported)")
        strtab = d[symoff + 18 * nsym:] if symoff else b""

        def cstr(off):
            return strtab[off:strtab.index(b"\0", off)].decode("latin-1")

        self.secs = {}
        for i in range(nsec):
            h = 20 + opt + 40 * i
            raw_name = d[h:h + 8]
            vsize, _, size, raw, rel, _, nrel, _, ch = struct.unpack_from("<IIIIIIHHI", d, h + 8)
            name = raw_name.rstrip(b"\0").decode("latin-1")
            if name.startswith("/"):
                name = cstr(int(name[1:]))
            first = 0
            if ch & SCN_NRELOC_OVFL and nrel == 0xFFFF:
                nrel = struct.unpack_from("<I", d, rel)[0]
                first = 1
            relocs = [struct.unpack_from("<IIH", d, rel + 10 * j) for j in range(first, nrel)]
            data = d[raw:raw + size] if raw and not ch & SCN_CNT_UNINIT else b""
            self.secs[i + 1] = Sec(self, i + 1, name, data, size, relocs, ch)
        self.syms = {}
        i = 0
        while i < nsym:
            r = d[symoff + 18 * i: symoff + 18 * i + 18]
            name = cstr(struct.unpack_from("<I", r, 4)[0]) if r[:4] == b"\0\0\0\0" \
                else r[:8].rstrip(b"\0").decode("latin-1")
            value, sec, typ, cls, naux = struct.unpack_from("<IhHBB", r, 8)
            aux = d[symoff + 18 * (i + 1): symoff + 18 * (i + 1 + naux)]
            s = Sym(i, name, value, sec, typ, cls, aux)
            self.syms[i] = s
            if cls == SYM_STATIC and value == 0 and naux and sec > 0 and name == self.secs[sec].name \
                    and self.secs[sec].ch & SCN_LNK_COMDAT and not self.secs[sec].selection:
                _, _, _, _, number, selection = struct.unpack_from("<IHHIHB", aux)
                self.secs[sec].selection, self.secs[sec].assoc = selection, number
            i += 1 + naux

    def skipped(self, sec):
        return sec.ch & (SCN_LNK_REMOVE | SCN_LNK_INFO) or sec.name.startswith(SKIP_PREFIXES)


class Image:
    def __init__(self, path):
        self.path = path
        self.pe = pefile.PE(path, fast_load=True)
        self.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_TLS"]])
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.mem = self.pe.get_memory_mapped_image()
        d = self.pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
        raw = self.pe.get_data(d.VirtualAddress, d.Size)
        self.pdata = [struct.unpack_from("<III", raw, i) for i in range(0, len(raw) - 11, 12)]
        self.pdata_starts = [p[0] for p in self.pdata]
        tls = getattr(self.pe, "DIRECTORY_ENTRY_TLS", None)
        self.tls_start = tls.struct.StartAddressOfRawData - self.base if tls else None

    def u32(self, va):
        return struct.unpack_from("<I", self.mem, va - self.base)[0]

    def i32(self, va):
        return struct.unpack_from("<i", self.mem, va - self.base)[0]

    def u64(self, va):
        return struct.unpack_from("<Q", self.mem, va - self.base)[0]

    def unwind(self, va):
        """(flags, handler VA) of the primary unwind info covering VA."""
        i = bisect.bisect_right(self.pdata_starts, va - self.base) - 1
        if i < 0 or self.pdata[i][0] != va - self.base:
            return None
        u = self.pdata[i][2]
        flags = self.mem[u] >> 3
        if flags & UNW_FLAG_CHAININFO or not flags & (UNW_FLAG_EHANDLER | UNW_FLAG_UHANDLER):
            return flags, None
        codes = self.mem[u + 2]
        return flags, self.base + struct.unpack_from("<I", self.mem, u + 4 + 2 * align(codes, 2))[0]

    def target(self, va, off, typ, addend):
        """Address the original instruction field at va+off refers to, minus our addend."""
        p = va + off
        if REL_REL32 <= typ <= REL_REL32 + 5:
            return p + 4 + (typ - REL_REL32) + self.i32(p) - addend
        if typ == REL_ADDR32NB:
            return self.base + self.u32(p) - addend
        if typ == REL_ADDR64:
            return self.u64(p) - addend
        if typ == REL_SECREL and self.tls_start is not None:
            return self.base + self.tls_start + self.u32(p) - addend
        return None


def addend_of(data, off, typ):
    if typ == REL_ADDR64:
        return struct.unpack_from("<q", data, off)[0]
    if typ in (REL_ADDR32, REL_ADDR32NB, REL_SECREL) or REL_REL32 <= typ <= REL_REL32 + 5:
        return struct.unpack_from("<i", data, off)[0]
    return 0


class Linker:
    def __init__(self, module, args):
        self.module, self.args = module, args
        fname, image_path = MODULES[module]
        self.fname = fname
        self.img = Image(os.path.join(ROOT, image_path))
        self.B = self.img.base
        syms = load_symbols(os.path.join(ROOT, f"config/{module}/symbols.txt"))
        self.syms = syms
        self.known = {}                      # name -> original VA
        self.known_source = {}
        for va, (_, name, kind) in syms.items():
            self.known.setdefault(name, va)
            self.known_source.setdefault(name, "symbols.txt")
        # Hybrid-only aliases: names our source uses for original code that
        # symbols.txt does not (yet) carry, or stateless stand-ins ("fresh").
        self.fresh = set()
        alias_path = os.path.join(ROOT, f"config/{module}/hybrid.txt")
        if os.path.exists(alias_path):
            with open(alias_path, encoding="utf-8") as f:
                for line in f:
                    line = line.split("#", 1)[0].split()
                    if not line:
                        continue
                    name, where = line[0], line[1]
                    if where == "fresh":
                        self.fresh.add(name)
                    else:
                        self.known[name] = int(where, 16)
                        self.known_source[name] = "hybrid.txt"
        with open(os.path.join(ROOT, f"config/{module}/units.toml"), "rb") as f:
            self.units = tomllib.load(f).get("unit", [])
        self.log = []
        self.warnings = []
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.cs.detail = True

    # ------------------------------------------------------------ inputs
    def load(self):
        a = self.args
        by_name = {s[1]: va for va, s in self.syms.items()}
        self.objs = []
        self.defs = {}           # external name -> (obj, Sym)
        self.unit_funcs = {}     # name -> VA, every function a unit lists
        self.candidates = []     # (name, va, obj, unit, matched)
        self.fdefs = {}          # unit function name -> (obj, Sym) of our definition
        for u in self.units:
            name = u["name"]
            vas = [int(f, 16) if f.startswith("0x") else by_name[f] for f in u["functions"]]
            for va in vas:
                self.unit_funcs[self.syms[va][1]] = va
            base = os.path.join(ROOT, f"build/{self.module}/base/{name}.obj")
            if not os.path.exists(base):
                continue
            obj = Obj(base, name)
            self.objs.append(obj)
            target = os.path.join(ROOT, f"build/{self.module}/target/{name}.obj")
            T = read_coff(target) if os.path.exists(target) else {}
            Bf = read_coff(base)
            local = {}
            for sym in obj.syms.values():
                if sym.sec > 0 and sym.cls in (SYM_EXTERNAL, SYM_STATIC) and obj.secs[sym.sec].ch & SCN_CNT_CODE:
                    if sym.cls == SYM_EXTERNAL or sym.name not in local:
                        local[sym.name] = (obj, sym)
            for va in vas:
                fn = self.syms[va][1]
                if fn not in Bf or fn not in local:
                    continue
                self.fdefs[fn] = local[fn]
                matched = fn in T and matches(T[fn], Bf[fn])
                self.candidates.append((fn, va, obj, name, matched))
            for s in obj.syms.values():
                if s.cls == SYM_EXTERNAL and s.sec > 0 and s.name not in self.defs:
                    self.defs[s.name] = (obj, s)
        self.candidate_by_name = {c[0]: c for c in self.candidates}

        roots = []
        for fn, va, obj, unit, matched in self.candidates:
            if a.unit and unit not in a.unit:
                continue
            if unit in (a.exclude_unit or ()) or fn in (a.exclude or ()) or f"{va:#x}" in (a.exclude or ()):
                continue
            if a.matching_only and not matched:
                continue
            roots.append(fn)
        self.hooked = set(roots)

    def func_range(self, obj, sym):
        """(section, start, end) of a function symbol within its section."""
        sec = obj.secs[sym.sec]
        starts = sorted(s.value for s in obj.syms.values()
                        if s.sec == sym.sec and s.cls in (SYM_EXTERNAL, SYM_STATIC)
                        and (s.typ & 0x30) == 0x20 and s.value > sym.value)
        return sec, sym.value, starts[0] if starts else sec.size

    def infer(self):
        """Learn original addresses of the symbols our code references.

        Exact matches first: each relocation field of ours sits over the
        original instruction field that encodes the original target. Then
        functions that differ: instructions are aligned by their bytes (with
        rel32 and RIP displacements masked), and a relocation inside an
        identical instruction gives the same evidence. A name inferred to two
        different addresses from differing functions is not trusted.
        """
        img, conflicts = self.img, []
        self.duplicates = {}
        learned = {"exact": 0, "aligned": 0, "copies": 0}
        votes = defaultdict(set)

        def learn(name, va, how):
            if name in self.known:
                if self.known[name] != va and self.known_source[name] not in ("symbols.txt", "hybrid.txt"):
                    if self.known_source[name].startswith("reloc in") and how.startswith("reloc in"):
                        # Two identical functions reach two copies: the original
                        # has duplicates (e.g. per LTCG partition). Keep the first.
                        self.duplicates.setdefault(name, {self.known[name]}).add(va)
                    else:
                        conflicts.append(f"{name}: {self.known[name]:#x} ({self.known_source[name]}) vs {va:#x} ({how})")
                return
            self.known[name] = va
            self.known_source[name] = how
            learned["exact"] += 1

        def usable(obj, s):
            return s.cls in (SYM_EXTERNAL, SYM_WEAK) and not s.name.startswith("$") \
                or s.cls == SYM_STATIC and s.name.startswith("?") and s.sec > 0 \
                and not obj.secs[s.sec].ch & SCN_CNT_CODE

        def learn_from(obj, sym, va, fn):
            """Our function `sym` is byte-identical to the original at va."""
            sec, start, end = self.func_range(obj, sym)
            for off, si, typ in sec.relocs:
                s = obj.syms[si]
                if start <= off < end and usable(obj, s):
                    t = img.target(va, off - start, typ, addend_of(sec.data, off, typ))
                    if t is not None:
                        learn(s.name, t, f"reloc in {fn}")
            h = self.our_handler(obj, sec)
            if h:
                orig = img.unwind(va)
                if orig and orig[1]:
                    learn(h, orig[1], f"unwind of {fn}")
            pending.extend(self.eh_pairs(obj, sec, va))

        pending = []   # (obj, sym, original VA) pairs still to compare
        done = set()
        for fn, va, obj, unit, matched in self.candidates:
            if matched:
                done.add((obj.path, self.fdefs[fn][1].index))
                learn_from(obj, self.fdefs[fn][1], va, fn)
            else:
                # Differing bodies can still have identical funclets; each
                # pair is compared byte for byte before it teaches anything.
                sec = self.func_range(obj, self.fdefs[fn][1])[0]
                pending.extend(self.eh_pairs(obj, sec, va, trusted=False))
        # Fixpoint: our private copies of functions whose original address is
        # now known (inline COMDATs, catch/unwind funclets) are compared byte
        # for byte with the original; identical ones teach their references.
        while True:
            for obj in self.objs:
                for sym in obj.syms.values():
                    if sym.sec > 0 and sym.cls in (SYM_EXTERNAL, SYM_STATIC) and (sym.typ & 0x30) == 0x20 \
                            and sym.name in self.known and obj.secs[sym.sec].ch & SCN_CNT_CODE:
                        pending.append((obj, sym, self.known[sym.name]))
            progress = False
            while pending:
                obj, sym, va = pending.pop()
                if (obj.path, sym.index) in done:
                    continue
                done.add((obj.path, sym.index))
                if self.identical(obj, sym, va):
                    before = len(self.known)
                    learn_from(obj, sym, va, sym.name)
                    learned["copies"] += 1
                    progress |= len(self.known) != before
            if not progress:
                break

        for fn, va, obj, unit, matched in self.candidates:
            _, sym = self.fdefs[fn]
            sec, start, end = self.func_range(obj, sym)
            if matched:
                continue
            ours = [(off - start, obj.syms[si], typ) for off, si, typ in sec.relocs
                    if start <= off < end and usable(obj, obj.syms[si])]
            if not ours:
                continue
            size = full_size(self.syms, va)
            o_ins = self.keyed(bytes(img.mem[va - self.B: va - self.B + size]))
            b_ins = self.keyed(sec.data[start:end])
            sm = difflib.SequenceMatcher(None, [k for _, _, k in o_ins], [k for _, _, k in b_ins], autojunk=False)
            for i, j, n in sm.get_matching_blocks():
                # Only instructions with an identical neighbour on both sides:
                # a lone masked `call` pairs with any other call.
                for q in range(1, n - 1):
                    o_addr, length, _ = o_ins[i + q]
                    b_addr = b_ins[j + q][0]
                    for off, s, typ in ours:
                        if b_addr <= off < b_addr + length:
                            t = img.target(va, o_addr + off - b_addr, typ, addend_of(sec.data, start + off, typ))
                            code_ref = REL_REL32 <= typ <= REL_REL32 + 5 and \
                                self.cs_branch(sec.data, start + b_addr)
                            if t is not None and (not code_ref or t in self.syms):
                                votes[s.name].add((t, fn))
        for name, vs in votes.items():
            addrs = {t for t, _ in vs}
            if name in self.known:
                if self.known[name] not in addrs or len(addrs) > 1:
                    if self.known_source[name] not in ("symbols.txt", "hybrid.txt"):
                        conflicts.append(f"{name}: {self.known[name]:#x} ({self.known_source[name]}) vs aligned "
                                         + ", ".join(f"{t:#x}" for t in sorted(addrs)))
                continue
            if len(addrs) == 1:
                t = addrs.pop()
                self.known[name] = t
                self.known_source[name] = "aligned in " + ", ".join(sorted(f for _, f in vs)[:3])
                learned["aligned"] += 1
            else:
                conflicts.append(f"{name}: aligned evidence disagrees: "
                                 + ", ".join(f"{t:#x} ({f})" for t, f in sorted(vs)[:6]))
        learned["rtti"] = self.infer_rtti()
        self.log.append(f"inferred {learned['rtti']} RTTI type descriptors by name")
        self.log.append(f"inferred {learned['exact']} addresses from exactly matching functions "
                        f"(and {learned['copies']} identical inline copies/funclets), "
                        f"{learned['aligned']} from aligned instructions of differing ones")
        for c in conflicts:
            self.warnings.append(f"conflicting inference {c}")

    def identical(self, obj, sym, va):
        """Our function's bytes equal the original's at va, relocation fields masked."""
        sec, start, end = self.func_range(obj, sym)
        o = va - self.B
        if not 0 <= o < len(self.img.mem) or end <= start:
            return False
        ours = bytearray(sec.data[start:end])
        orig = bytearray(self.img.mem[o:o + len(ours)])
        if len(orig) != len(ours):
            return False
        for off, si, typ in sec.relocs:
            if start <= off < end:
                w = 8 if typ == REL_ADDR64 else 4
                ours[off - start:off - start + w] = bytes(w)
                orig[off - start:off - start + w] = bytes(w)
        return ours == orig

    def eh_pairs(self, obj, text_sec, va, trusted=True):
        """Pair our C++ EH funclets with the original's through both FuncInfos.

        Only for functions already known to be identical, so their unwind and
        try-block maps have the same shape. Returns (obj, sym, VA) pairs.
        """
        loc = self.our_unwind(obj, text_sec)
        orig = self.img.unwind(va)
        if not loc or not orig or not orig[1]:
            return []
        x, hoff = loc
        hname = self.reloc_at(obj, x, hoff)
        if not hname or not ("CxxFrameHandler3" in hname[0].name or hname[0].name == "__GSHandlerCheck_EH"):
            return []
        mem, B = self.img.mem, self.B
        i = bisect.bisect_right(self.img.pdata_starts, va - B) - 1
        u = self.img.pdata[i][2]
        ohoff = u + 4 + 2 * align(mem[u + 2], 2)
        fi_o = struct.unpack_from("<I", mem, ohoff + 4)[0]
        fi = self.reloc_at(obj, x, hoff + 4)
        if not fi or fi[0].sec <= 0:
            return []
        fsec = obj.secs[fi[0].sec]
        fo = fi[0].value + fi[1]
        rd = lambda sec, off: struct.unpack_from("<i", sec.data, off)[0]
        ro = lambda rva: struct.unpack_from("<i", mem, rva)[0]
        if rd(fsec, fo) != ro(fi_o) or rd(fsec, fo + 4) != ro(fi_o + 4) or rd(fsec, fo + 12) != ro(fi_o + 12):
            return []
        out = []

        def code(ref, rva):
            if ref and ref[0].sec > 0 and rva:
                s = ref[0]
                sec = obj.secs[s.sec]
                where = s.value + ref[1]
                f = next((y for y in obj.syms.values() if y.sec == s.sec and y.value == where
                          and y.cls in (SYM_EXTERNAL, SYM_STATIC) and (y.typ & 0x30) == 0x20), None)
                if f is not None and sec.ch & SCN_CNT_CODE:
                    out.append((obj, f, B + rva))

        def walk(ref):
            return (obj.secs[ref[0].sec], ref[0].value + ref[1]) if ref and ref[0].sec > 0 else None

        um = walk(self.reloc_at(obj, fsec, fo + 8))
        if um:
            for k in range(rd(fsec, fo + 4)):
                code(self.reloc_at(obj, um[0], um[1] + 8 * k + 4), ro(ro(fi_o + 8) + 8 * k + 4) if ro(fi_o + 8) else 0)
        tb = walk(self.reloc_at(obj, fsec, fo + 16))
        if tb:
            tb_o = ro(fi_o + 16)
            for k in range(rd(fsec, fo + 12)):
                n = rd(tb[0], tb[1] + 20 * k + 12)
                ha = walk(self.reloc_at(obj, tb[0], tb[1] + 20 * k + 16))
                ha_o = ro(tb_o + 20 * k + 16)
                if not ha or n != ro(tb_o + 20 * k + 12):
                    continue
                for c in range(n):
                    code(self.reloc_at(obj, ha[0], ha[1] + 20 * c + 12), ro(ha_o + 20 * c + 12))
                    t = self.reloc_at(obj, ha[0], ha[1] + 20 * c + 4)
                    t_o = ro(ha_o + 20 * c + 4)
                    if trusted and t and t_o and t[0].name.startswith("??_R0") and t[0].name not in self.known:
                        self.known[t[0].name] = B + t_o - t[1]
                        self.known_source[t[0].name] = "catch type"
        return out

    def our_unwind(self, obj, text_sec):
        """(xdata section, offset of the handler RVA) of our function's unwind info."""
        for sec in obj.secs.values():
            if sec.name != ".pdata" or sec.assoc != text_sec.num:
                continue
            for off, si, typ in sec.relocs:
                if off == 8:
                    us = obj.syms[si]
                    if us.sec <= 0:
                        return None
                    x = obj.secs[us.sec]
                    u = us.value + addend_of(sec.data, off, typ)
                    flags, codes = x.data[u] >> 3, x.data[u + 2]
                    if flags & UNW_FLAG_CHAININFO or not flags & (UNW_FLAG_EHANDLER | UNW_FLAG_UHANDLER):
                        return None
                    return x, u + 4 + 2 * align(codes, 2)
        return None

    def reloc_at(self, obj, sec, off):
        """(Sym, addend) of the relocation at sec+off, or None."""
        for roff, si, typ in sec.relocs:
            if roff == off:
                return obj.syms[si], addend_of(sec.data, off, typ)
        return None

    def infer_rtti(self):
        """Original TypeDescriptors (??_R0) found by their decorated name string.

        A TypeDescriptor is {type_info vftable, spare, ".?AV...\\0"}; sharing
        the original ones keeps typeid/dynamic_cast/catch identity intact, and
        gives the address of type_info's vftable they all point to.
        """
        n = 0
        mem = self.img.mem
        for obj in self.objs:
            for sym in obj.syms.values():
                if not sym.name.startswith("??_R0") or sym.sec <= 0 or sym.name in self.known:
                    continue
                data = obj.secs[sym.sec].data
                end = data.find(b"\0", sym.value + 16)
                name = data[sym.value + 16:end + 1]
                if not name.startswith(b".?A"):
                    continue
                hits, i = [], mem.find(name)
                while i >= 0 and len(hits) < 2:
                    if i >= 16 and mem[i - 8:i] == bytes(8):
                        hits.append(i - 16)
                    i = mem.find(name, i + 1)
                if len(hits) != 1:
                    continue
                self.known[sym.name] = self.B + hits[0]
                self.known_source[sym.name] = "RTTI name"
                vft = struct.unpack_from("<Q", mem, hits[0])[0]
                if "??_7type_info@@6B@" not in self.known:
                    self.known["??_7type_info@@6B@"] = vft
                    self.known_source["??_7type_info@@6B@"] = "RTTI name"
                n += 1
        return n

    def cs_branch(self, data, off):
        """Whether the instruction at data[off:] is a relative call or jump."""
        ins = next(self.cs.disasm(data[off:off + 16], 0), None)
        return ins is not None and ins.group(capstone.x86.X86_GRP_BRANCH_RELATIVE)

    def keyed(self, code):
        """(offset, length, key) per instruction; rel32 and RIP displacements masked."""
        out = []
        for ins in self.cs.disasm(code, 0):
            b = bytearray(ins.bytes)
            if ins.disp_size == 4 and any(op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_RIP
                                          for op in ins.operands):
                b[ins.disp_offset:ins.disp_offset + 4] = bytes(4)
            if ins.imm_size == 4 and ins.group(capstone.x86.X86_GRP_BRANCH_RELATIVE):
                b[ins.imm_offset:ins.imm_offset + 4] = bytes(4)
            out.append((ins.address, ins.size, bytes(b)))
        return out

    def our_handler(self, obj, text_sec):
        """Name of the language handler in the unwind info of a function section."""
        for sec in obj.secs.values():
            if sec.name != ".pdata" or sec.assoc != text_sec.num:
                continue
            for off, si, typ in sec.relocs:
                if off % 12 != 8:
                    continue
                us = obj.syms[si]
                if us.sec <= 0:
                    continue
                x = obj.secs[us.sec]
                u = us.value + addend_of(sec.data, off, typ)
                flags, codes = x.data[u] >> 3, x.data[u + 2]
                if flags & UNW_FLAG_CHAININFO or not flags & (UNW_FLAG_EHANDLER | UNW_FLAG_UHANDLER):
                    return None
                hoff = u + 4 + 2 * align(codes, 2)
                for roff, rsi, _ in x.relocs:
                    if roff == hoff:
                        return obj.syms[rsi].name
            return None
        return None

    # ------------------------------------------------------------ resolution
    def resolve(self, obj, sym):
        """('sec', Sec, offset) | ('abs', VA) | ('thunk', import name) | None."""
        name = sym.name
        if sym.cls == SYM_WEAK and sym.sec == 0 and sym.aux:
            r = self.resolve_name(name)
            if r is None:
                tag = struct.unpack_from("<I", sym.aux)[0]
                return self.resolve(obj, obj.syms[tag])
            return r
        if sym.cls != SYM_EXTERNAL or (sym.sec == 0 and sym.value == 0):
            if sym.sec > 0:
                sec = obj.secs[sym.sec]
                # A file-static object the original also has: share its storage.
                if sym.cls == SYM_STATIC and sym.name.startswith("?") and not sec.ch & SCN_CNT_CODE \
                        and sym.name in self.known:
                    return ("abs", self.known[sym.name])
                return ("sec", sec, sym.value)
            if sym.sec == 0 and sym.cls == SYM_EXTERNAL:
                return self.resolve_name(name)
            return None
        if sym.sec == 0:  # common symbol
            return ("common", name, sym.value)
        return self.resolve_name(name)

    def resolve_name(self, name):
        if name in self.hooked:
            obj, s = self.fdefs[name]
            return ("sec", obj.secs[s.sec], s.value)
        if name in self.unit_funcs:
            return ("abs", self.unit_funcs[name])
        d = self.defs.get(name)
        if d:
            obj, s = d
            sec = obj.secs[s.sec]
            if sec.ch & SCN_CNT_CODE or name not in self.known:
                return ("sec", sec, s.value)
            return ("abs", self.known[name])
        if name in self.known:
            return ("abs", self.known[name])
        if name == "__ImageBase":
            return ("abs", self.B)
        if name in self.fresh:
            return ("common", name, 16)
        if "__imp_" + name in self.known:
            return ("thunk", "__imp_" + name)
        return None

    def closure(self, roots):
        """Sections reachable from the root functions; unresolved symbols per section."""
        assoc = defaultdict(list)
        for obj in self.objs:
            for sec in obj.secs.values():
                if sec.selection == COMDAT_ASSOCIATIVE and sec.assoc:
                    assoc[(obj.path, sec.assoc)].append(sec)
        self.assoc = assoc
        edges, missing = {}, {}

        def edges_of(sec):
            out, miss = [], []
            edges[sec.key] = out
            for child in assoc[sec.key]:
                if not sec.obj.skipped(child):
                    out.append(child)
            for off, si, typ in sec.relocs:
                s = sec.obj.syms[si]
                r = self.resolve(sec.obj, s)
                if r is None:
                    miss.append(s.name)
                elif r[0] == "sec":
                    if r[1].obj.skipped(r[1]):
                        miss.append(f"{s.name} (in {r[1].name})")
                    elif self.private_state(r[1], s):
                        miss.append(f"{s.name} (state the original keeps elsewhere)")
                    else:
                        out.append(r[1])
            if miss:
                missing[sec.key] = miss

        def visit(root):
            todo = [root]
            while todo:
                sec = todo.pop()
                if sec.key not in edges:
                    edges_of(sec)
                    todo.extend(edges[sec.key])

        reach = {}
        for fn in roots:
            obj, s = self.fdefs[fn]
            start = obj.secs[s.sec]
            visit(start)
            seen, stack = {start.key: start}, [start]
            while stack:
                for child in edges[stack.pop().key]:
                    if child.key not in seen:
                        seen[child.key] = child
                        stack.append(child)
            reach[fn] = seen
        return reach, missing

    def private_state(self, sec, sym):
        """Writable data of ours that the original also has, at an unknown address.

        Static locals (singletons, init guards) and file statics: LTCG may
        have inlined their accessors into original code, so a private copy
        would split the state. Their users stay original unless the address
        is known. RTTI type descriptors are writable only for their spare
        field and are not state.
        """
        if self.args.allow_private_state or not sec.ch & SCN_MEM_WRITE or sec.ch & SCN_CNT_CODE:
            return False
        names = [y.name for y in sec.obj.syms.values() if y.sec == sec.num and y.name != sec.name]
        return not all(n.startswith("??_R") for n in names)

    def select(self):
        """Drop hooks whose closure has unresolved symbols, until stable."""
        dropped = {}
        while True:
            reach, missing = self.closure(sorted(self.hooked))
            bad = {}
            for fn, secs in reach.items():
                m = sorted({x for k in secs if k in missing for x in missing[k]})
                if m:
                    bad[fn] = m
            # Too small to hold a jmp rel32.
            for fn in self.hooked:
                va = self.unit_funcs[fn]
                if fn not in bad and not self.hook_room(va):
                    bad[fn] = ["function shorter than 5 bytes"]
            if not bad:
                break
            for fn, why in bad.items():
                dropped[fn] = why
                self.hooked.discard(fn)
        self.reach = reach
        self.dropped = dropped
        self.sections = {}
        for secs in reach.values():
            self.sections.update(secs)

    def hook_room(self, va):
        size = full_size(self.syms, va)
        if size >= 5:
            return True
        nxt = min((v for v in self.syms if v > va), default=va + 5)
        pad = self.img.mem[va - self.B + size: va - self.B + 5]
        return nxt >= va + 5 and all(b in (0xCC, 0x90) for b in pad)

    # ------------------------------------------------------------ layout
    def layout(self, two_sections):
        """Place sections. Returns list of output sections (name, ch, rva, bytearray, vsize)."""
        oh = self.img.pe.OPTIONAL_HEADER
        salign = oh.SectionAlignment
        start = align(oh.SizeOfImage, salign)
        groups = {"code": [], "rdata": [], "data": [], "bss": []}
        self.pdata_secs = []
        commons = {}
        for sec in sorted(self.sections.values(), key=lambda s: (s.obj.path, s.num)):
            if sec.name == ".pdata":
                self.pdata_secs.append(sec)
            elif sec.ch & SCN_CNT_CODE:
                groups["code"].append(sec)
            elif sec.ch & SCN_CNT_UNINIT:
                groups["bss"].append(sec)
            elif sec.ch & SCN_MEM_WRITE:
                groups["data"].append(sec)
            else:
                groups["rdata"].append(sec)
            for off, si, typ in sec.relocs:
                r = self.resolve(sec.obj, sec.obj.syms[si])
                if r and r[0] == "common":
                    commons[r[1]] = max(commons.get(r[1], 0), r[2])
        self.thunks = {}
        for sec in self.sections.values():
            for off, si, typ in sec.relocs:
                r = self.resolve(sec.obj, sec.obj.syms[si])
                if r and r[0] == "thunk":
                    self.thunks[r[1]] = None

        self.addr = {}  # Sec.key -> VA

        def place(items, buf, base_rva):
            for sec in items:
                off = align(len(buf), sec.align)
                buf.extend(b"\xcc" * (off - len(buf)) if sec.ch & SCN_CNT_CODE else bytes(off - len(buf)))
                self.addr[sec.key] = self.B + base_rva + off
                buf.extend(sec.data if sec.data else bytes(sec.size))

        # Writable data first, so the code section is last and can grow
        # (the rebuilt .reloc table is appended to it after relocation).
        data = bytearray()
        place(groups["data"] + groups["bss"], data, start)
        self.common_addr = {}
        for name, size in sorted(commons.items()):
            off = align(len(data), 16)
            data.extend(bytes(off - len(data) + size))
            self.common_addr[name] = self.B + start + off
        out = []
        if two_sections:
            data.extend(bytes(max(16, len(data)) - len(data)))
            out.append([".hydata", SCN_CNT_INIT | SCN_MEM_READ | SCN_MEM_WRITE, start, data])
            rva, text = align(start + len(data), salign), bytearray()
        else:
            data.extend(bytes(align(len(data), 16) - len(data)))
            rva, text = start, data
        place(groups["code"], text, rva)
        for name in self.thunks:  # jmp qword ptr [rip+slot]
            off = align(len(text), 8)
            text.extend(b"\xcc" * (off - len(text)))
            self.thunks[name] = self.B + rva + off
            slot = self.known[name]
            text.extend(b"\xff\x25" + struct.pack("<i", slot - (self.B + rva + off + 6)))
        text.extend(bytes(align(len(text), 16) - len(text)))
        place(groups["rdata"], text, rva)
        # Exception directory: original entries, then ours (all at higher RVAs).
        off = align(len(text), 4)
        text.extend(bytes(off - len(text)))
        self.pdata_rva = rva + off
        self.pdata_placeholder = (off, len(self.img.pdata) * 12 + sum(s.size for s in self.pdata_secs))
        text.extend(bytes(self.pdata_placeholder[1]))
        ch = SCN_CNT_CODE | SCN_CNT_INIT | SCN_MEM_EXECUTE | SCN_MEM_READ
        out.append([".hytext", ch, rva, text] if two_sections else [".hybrid", ch | SCN_MEM_WRITE, rva, text])
        return out

    def address(self, r):
        kind = r[0]
        if kind == "sec":
            return self.addr[r[1].key] + r[2]
        if kind == "abs":
            return r[1]
        if kind == "thunk":
            return self.thunks[r[1]]
        if kind == "common":
            return self.common_addr[r[1]]
        raise AssertionError(r)

    def relocate(self, out):
        """Apply relocations in place; returns absolute (ADDR64) sites for .reloc."""
        bufs = [(o[2], o[3]) for o in out]

        def locate(va):
            rva = va - self.B
            for base, buf in bufs:
                if base <= rva < base + len(buf):
                    return buf, rva - base
            raise AssertionError(hex(va))

        self.dir64 = []
        self.resolved = {}  # (sec.key, off) -> target VA
        for sec in list(self.sections.values()):
            if sec.name == ".pdata" or not sec.relocs:
                continue
            p_base = self.addr[sec.key]
            buf, boff = locate(p_base)
            for off, si, typ in sec.relocs:
                r = self.resolve(sec.obj, sec.obj.syms[si])
                t = self.address(r)
                self.apply(buf, boff + off, p_base + off, typ, t, sec)
                self.resolved[(sec.key, off)] = (t, sec.obj.syms[si].name)
        # Our .pdata entries.
        ours = []
        for sec in self.pdata_secs:
            tmp = bytearray(sec.data)
            for off, si, typ in sec.relocs:
                t = self.address(self.resolve(sec.obj, sec.obj.syms[si]))
                assert typ == REL_ADDR32NB, sec
                struct.pack_into("<I", tmp, off, (t - self.B + addend_of(sec.data, off, typ)) & 0xFFFFFFFF)
            ours += [struct.unpack_from("<III", tmp, i) for i in range(0, len(tmp) - 11, 12)]
        ours.sort()
        entries = [e for e in self.img.pdata if e[0]] + ours
        text = out[-1][3]
        off = self.pdata_placeholder[0]
        for i, e in enumerate(entries):
            struct.pack_into("<III", text, off + 12 * i, *e)
        self.pdata_size = 12 * len(entries)
        self.our_pdata = len(ours)

    def apply(self, buf, off, p, typ, t, sec):
        a = addend_of(buf, off, typ)
        if typ == REL_ADDR64:
            struct.pack_into("<Q", buf, off, (t + a) & 0xFFFFFFFFFFFFFFFF)
            self.dir64.append(p - self.B)
        elif typ == REL_ADDR32NB:
            struct.pack_into("<I", buf, off, (t - self.B + a) & 0xFFFFFFFF)
        elif REL_REL32 <= typ <= REL_REL32 + 5:
            v = t + a - (p + 4 + typ - REL_REL32)
            if not -2**31 <= v < 2**31:
                raise ValueError(f"{sec}: rel32 out of range at {p:#x}")
            struct.pack_into("<i", buf, off, v)
        elif typ == REL_SECREL:
            tls = self.img.tls_start
            if tls is None or not self.B + tls <= t < self.B + self.img.pe.OPTIONAL_HEADER.SizeOfImage:
                raise ValueError(f"{sec}: SECREL to {t:#x} is not in the original TLS template")
            struct.pack_into("<I", buf, off, (t - self.B - tls + a) & 0xFFFFFFFF)
        elif typ == REL_SECTION:
            pass
        else:
            raise ValueError(f"{sec}: unsupported relocation type {typ:#x}")

    # ------------------------------------------------------------ verification
    def verify(self):
        """For hooked exact matches, compare every relocation target with the original's."""
        ok = bad = copies = dup = 0
        self.mismatch = []
        self.our_code = {}
        for sec in self.sections.values():
            if sec.ch & SCN_CNT_CODE and sec.key in self.addr:
                for sym in sec.obj.syms.values():
                    if sym.sec == sec.num and sym.cls in (SYM_EXTERNAL, SYM_STATIC) and (sym.typ & 0x30) == 0x20:
                        self.our_code[self.addr[sec.key] + sym.value] = sym.name
        ours_by_va = {}
        for fn in self.hooked:
            obj, s = self.fdefs[fn]
            ours_by_va[self.unit_funcs[fn]] = self.addr[obj.secs[s.sec].key] + s.value
        for fn in sorted(self.hooked):
            c = self.candidate_by_name[fn]
            if not c[4]:
                continue
            obj, s = self.fdefs[fn]
            sec, start, end = self.func_range(obj, s)
            for off, si, typ in sec.relocs:
                if not start <= off < end or typ == REL_SECTION:
                    continue
                ours, name = self.resolved[(sec.key, off)]
                orig = self.img.target(c[1], off - start, typ, addend_of(sec.data, off, typ))
                here = ours_by_va[c[1]]
                if ours == orig or ours_by_va.get(orig) == ours or ours - here == orig - c[1] or self.same_bytes(ours, orig) \
                        or self.same_import(ours, orig) or self.known.get(name) == orig:
                    ok += 1
                elif orig in self.duplicates.get(name, ()) and ours in self.duplicates[name] | {
                        self.address(self.resolve(obj, obj.syms[si]))}:
                    dup += 1  # another copy of a symbol the original holds twice
                elif self.our_code.get(ours) == name:
                    copies += 1  # calls our own compiled copy of the same function
                else:
                    bad += 1
                    self.mismatch.append(f"{fn}+{off - start:#x} {obj.syms[si].name}: ours {ours:#x}, original {orig:#x}")
        self.log.append(f"verified relocations of exactly matching hooked functions: {ok} reach the original "
                        f"target, {copies} call our own copy of the same function, {dup} reach another copy of a "
                        f"symbol the original duplicates, {bad} differ")
        return bad == 0

    def same_bytes(self, ours, orig):
        """Our private copy of a literal (string, float constant) equals the original's bytes."""
        for sec in self.sections.values():
            a = self.addr.get(sec.key)
            if a is not None and a <= ours < a + sec.size and sec.data and not sec.ch & SCN_CNT_CODE:
                n = a + sec.size - ours
                o = orig - self.B
                return 0 <= o and bytes(self.img.mem[o:o + n]) == sec.data[ours - a:]
        return False

    def same_import(self, ours, orig):
        """Our import thunk and the original's jump through the same IAT slot."""
        for name, va in self.thunks.items():
            if va == ours:
                o = orig - self.B
                m = self.img.mem
                return m[o:o + 2] == b"\xff\x25" and orig + 6 + struct.unpack_from("<i", m, o + 2)[0] == self.known[name]
        return False

    # ------------------------------------------------------------ output
    def write(self, path):
        pe = self.img.pe
        raw = bytearray(open(self.img.path, "rb").read())
        oh = pe.OPTIONAL_HEADER
        falign, salign = oh.FileAlignment, oh.SectionAlignment
        nsec = pe.FILE_HEADER.NumberOfSections
        table = pe.DOS_HEADER.e_lfanew + 24 + pe.FILE_HEADER.SizeOfOptionalHeader
        first_raw = min(s.PointerToRawData for s in pe.sections if s.PointerToRawData)
        room = (min(first_raw, oh.SizeOfHeaders) - table) // 40 - nsec
        if room < 1:
            raise SystemExit("no room in the PE header for a new section")
        out = self.layout(room >= 2)
        self.relocate(out)

        # Hooks.
        hooks = []
        for fn in sorted(self.hooked):
            va = self.unit_funcs[fn]
            obj, s = self.fdefs[fn]
            dest = self.addr[obj.secs[s.sec].key] + s.value
            hooks.append((va, dest, fn))
        self.hooks = hooks
        patched = []
        for va, dest, fn in hooks:
            off = pe.get_offset_from_rva(va - self.B)
            raw[off:off + 5] = b"\xe9" + struct.pack("<i", dest - (va + 5))
            patched.append((va - self.B, va - self.B + 5))
        patched.sort()

        # Base relocations: original minus patched bytes, plus ours.
        relocs_stripped = pe.FILE_HEADER.Characteristics & 1
        reloc_out = None
        if not relocs_stripped:
            d = oh.DATA_DIRECTORY[5]
            blob = pe.get_data(d.VirtualAddress, d.Size)
            entries, i = [], 0
            starts = [p[0] for p in patched]
            while i + 8 <= len(blob):
                page, size = struct.unpack_from("<II", blob, i)
                if size < 8:
                    break
                for j in range(i + 8, i + size, 2):
                    e = struct.unpack_from("<H", blob, j)[0]
                    typ, rva = e >> 12, page + (e & 0xFFF)
                    if typ == 0:
                        continue
                    k = bisect.bisect_right(starts, rva + 7) - 1
                    width = 8 if typ == 10 else 4
                    if any(patched[q][0] < rva + width and rva < patched[q][1]
                           for q in range(max(0, k - 1), k + 1) if q >= 0):
                        self.warnings.append(f"dropped base relocation at {self.B + rva:#x} under a hook")
                        continue
                    entries.append((rva, typ))
                i += size
            entries += [(r, 10) for r in self.dir64]
            entries.sort()
            reloc_out = bytearray()
            pages = defaultdict(list)
            for rva, typ in entries:
                pages[rva & ~0xFFF].append((typ << 12) | (rva & 0xFFF))
            for page in sorted(pages):
                items = pages[page]
                if len(items) % 2:
                    items.append(0)
                reloc_out += struct.pack("<II", page, 8 + 2 * len(items)) + struct.pack(f"<{len(items)}H", *items)
            # Put it at the end of the last new section's raw data (read-only use).
            last = out[-1]
            off = align(len(last[3]), 4)
            last[3].extend(bytes(off - len(last[3])))
            reloc_rva = last[2] + off
            last[3].extend(reloc_out)

        # Append sections.
        end = align(max(s.PointerToRawData + s.SizeOfRawData for s in pe.sections), falign)
        if len(raw) > end:
            self.warnings.append(f"dropped {len(raw) - end:#x} bytes of overlay data")
        del raw[end:]
        raw.extend(bytes(end - len(raw)))
        size_of_image = oh.SizeOfImage
        for i, (name, ch, rva, buf) in enumerate(out):
            ptr = len(raw)
            rawsize = align(len(buf), falign)
            raw.extend(buf + bytes(rawsize - len(buf)))
            hdr = struct.pack("<8sIIIIIIHHI", name.encode(), len(buf), rva, rawsize, ptr, 0, 0, 0, 0, ch)
            raw[table + 40 * (nsec + i): table + 40 * (nsec + i + 1)] = hdr
            size_of_image = align(rva + len(buf), salign)
        fh = pe.DOS_HEADER.e_lfanew + 4
        struct.pack_into("<H", raw, fh + 2, nsec + len(out))
        ohoff = fh + 20
        struct.pack_into("<I", raw, ohoff + 56, size_of_image)
        dd = ohoff + 112  # PE32+ data directories
        struct.pack_into("<II", raw, dd + 8 * 3, self.pdata_rva, self.pdata_size)
        struct.pack_into("<II", raw, dd + 8 * 4, 0, 0)  # no signature
        if reloc_out is not None:
            struct.pack_into("<II", raw, dd + 8 * 5, reloc_rva, len(reloc_out))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        tmp = pefile.PE(data=bytes(raw), fast_load=True)
        struct.pack_into("<I", raw, ohoff + 64, tmp.generate_checksum())
        with open(path, "wb") as f:
            f.write(raw)
        self.out_sections = out

    def report(self, path):
        lines = [f"# hybrid {self.fname}: {len(self.hooked)} functions hooked, "
                 f"{len(self.dropped)} left original, {len(self.sections)} sections linked, "
                 f"{len(self.thunks)} import thunks, {self.our_pdata} unwind entries"]
        lines += [f"# {l}" for l in self.log]
        lines += ["", "## sections"]
        lines += [f"{n:8s} rva {r:#x} size {len(b):#x}" for n, _, r, b in self.out_sections]
        lines += ["", "## hooks (original VA -> our VA, matched?)"]
        for va, dest, fn in self.hooks:
            lines.append(f"{va:#x} -> {dest:#x} {'exact ' if self.candidate_by_name[fn][4] else 'differs'} "
                         f"{self.candidate_by_name[fn][3]} {fn}")
        lines += ["", "## left original (reason)"]
        for fn, why in sorted(self.dropped.items()):
            lines.append(f"{self.unit_funcs[fn]:#x} {fn}: {', '.join(why[:6])}{' ...' if len(why) > 6 else ''}")
        fresh = []
        for sec in self.sections.values():
            if sec.ch & SCN_MEM_WRITE and not sec.ch & SCN_CNT_CODE:
                names = [s.name for s in sec.obj.syms.values() if s.sec == sec.num
                         and s.cls in (SYM_EXTERNAL, SYM_STATIC) and s.name != sec.name]
                fresh += [f"{n} ({sec})" for n in names] or [f"(unnamed) {sec}"]
        lines += ["", "## writable data of ours (not shared with the original)"] + sorted(fresh)
        lines += ["", "## relocation differences in exact matches"] + self.mismatch
        lines += ["", "## warnings"] + self.warnings
        with open(path, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
        return fresh


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("module", choices=sorted(MODULES))
    ap.add_argument("-o", "--output", help="default build/hybrid/<file>")
    ap.add_argument("--matching-only", action="store_true", help="hook only exactly matching functions")
    ap.add_argument("--unit", action="append", help="hook only these units")
    ap.add_argument("--exclude-unit", action="append", help="leave these units original")
    ap.add_argument("--exclude", action="append", help="leave this function (name or 0xVA) original")
    ap.add_argument("--allow-private-state", action="store_true",
                    help="hook functions even when their static/global state would be a private copy")
    a = ap.parse_args()

    L = Linker(a.module, a)
    L.load()
    L.infer()
    L.select()
    out = a.output or os.path.join(ROOT, "build", "hybrid", L.fname)
    L.write(out)
    ok = L.verify()
    fresh = L.report(out + ".map")
    matched = sum(1 for fn in L.hooked if L.candidate_by_name[fn][4])
    print(f"wrote {os.path.relpath(out, ROOT)}: {len(L.hooked)} functions hooked "
          f"({matched} exact, {len(L.hooked) - matched} differ), {len(L.dropped)} left original")
    for line in L.log:
        print("  " + line)
    if fresh:
        print(f"  {len(fresh)} writable data symbols are our own copies (see the map)")
    if L.warnings:
        print(f"  {len(L.warnings)} warnings (see the map)")
    print(f"  map: {os.path.relpath(out + '.map', ROOT)}")
    if a.module == "DBXV2":
        print("  note: built from the SteamStub-unpacked exe, which AGENTS.md reserves for offline "
              "analysis; this output is for structural checks, not for running (docs/hybrid.md)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
