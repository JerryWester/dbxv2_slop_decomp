"""Minimal AMD64 COFF object writer (enough for objdiff and link.exe).

Each function goes in its own COMDAT ".text$mn" section, the way MSVC emits
code with /Gy, so objdiff can pair target and base functions by symbol name.
"""
import struct

IMAGE_FILE_MACHINE_AMD64 = 0x8664
IMAGE_REL_AMD64_ADDR64 = 0x1
IMAGE_REL_AMD64_ADDR32NB = 0x3
IMAGE_REL_AMD64_REL32 = 0x4  # REL32_1..REL32_5 are 0x5..0x9
IMAGE_REL_AMD64_SECREL = 0xB
SCN_TEXT = 0x60501020  # CNT_CODE | LNK_COMDAT | ALIGN_16BYTES | MEM_EXECUTE | MEM_READ
SYM_CLASS_EXTERNAL = 2
SYM_CLASS_STATIC = 3
SYM_TYPE_FUNCTION = 0x20
COMDAT_SELECT_NODUPLICATES = 1


class Section:
    def __init__(self, name, data, symbol, characteristics=SCN_TEXT):
        self.name = name
        self.data = bytes(data)
        self.symbol = symbol        # external symbol defined at offset 0
        self.characteristics = characteristics
        self.relocs = []            # (offset, symbol_name, type)
        self.labels = []            # (offset, static_symbol_name)


class ObjectFile:
    def __init__(self):
        self.sections = []

    def add_section(self, sec):
        self.sections.append(sec)
        return sec

    def write(self, path):
        strtab = bytearray(b"\0\0\0\0")

        def name8(n):
            b = n.encode()
            if len(b) <= 8:
                return b.ljust(8, b"\0")
            off = len(strtab)
            strtab.extend(b + b"\0")
            return struct.pack("<II", 0, off)

        # Build the symbol table.
        syms = []          # raw 18-byte records
        index = {}         # name -> symbol index

        def add_sym(name, value, secnum, typ, cls, aux=None):
            idx = len(syms)
            syms.append(name8(name) + struct.pack("<IhHBB", value, secnum, typ, cls, 1 if aux else 0))
            if aux:
                syms.append(aux)
            return idx

        sec_sym = []
        for i, s in enumerate(self.sections, 1):
            aux = struct.pack("<IHHIHB3x", len(s.data), len(s.relocs), 0, 0, 0, COMDAT_SELECT_NODUPLICATES)
            sec_sym.append(add_sym(s.name, 0, i, 0, SYM_CLASS_STATIC, aux))
            index[s.symbol] = add_sym(s.symbol, 0, i, SYM_TYPE_FUNCTION, SYM_CLASS_EXTERNAL)
            for off, lab in s.labels:
                index[lab] = add_sym(lab, off, i, 0, SYM_CLASS_STATIC)
        for s in self.sections:
            for _, tgt, _ in s.relocs:
                if tgt not in index:
                    index[tgt] = add_sym(tgt, 0, 0, 0, SYM_CLASS_EXTERNAL)

        nsec = len(self.sections)
        hdr_size = 20 + 40 * nsec
        pos = hdr_size
        layout = []
        for s in self.sections:
            raw = pos; pos += len(s.data)
            rel = pos; pos += 10 * len(s.relocs)
            layout.append((raw, rel))
        symtab_off = pos

        out = bytearray(struct.pack("<HHIIIHH", IMAGE_FILE_MACHINE_AMD64, nsec, 0,
                                    symtab_off, len(syms), 0, 0))
        for s, (raw, rel) in zip(self.sections, layout):
            out += name8(s.name) + struct.pack("<IIIIIIHHI", 0, 0, len(s.data), raw,
                                               rel if s.relocs else 0, 0,
                                               len(s.relocs), 0, s.characteristics)
        for s in self.sections:
            out += s.data
            for off, tgt, typ in sorted(s.relocs):
                out += struct.pack("<IIH", off, index[tgt], typ)
        for rec in syms:
            out += rec
        struct.pack_into("<I", strtab, 0, len(strtab))
        out += strtab
        with open(path, "wb") as f:
            f.write(out)
