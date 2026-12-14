"""Hybrid linker regression tests. Run with python -m unittest discover -s tests."""

from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
import unittest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))

from coff import IMAGE_REL_AMD64_ADDR64, IMAGE_REL_AMD64_REL32, ObjectFile, Section
import hybrid

BASE = 0x180000000


def fake_linker(mem_size=0x10000, tls_start=None):
    linker = hybrid.Linker.__new__(hybrid.Linker)
    linker.B = BASE
    linker.dir64 = []
    image = hybrid.Image.__new__(hybrid.Image)
    image.base = BASE
    image.mem = bytearray(mem_size)
    image.tls_start = tls_start
    image.pe = type("PE", (), {"OPTIONAL_HEADER": type("OH", (), {"SizeOfImage": mem_size})()})()
    linker.img = image
    return linker


class ObjectReaderTests(unittest.TestCase):
    def test_reads_sections_relocations_and_symbols(self):
        obj = ObjectFile()
        code = bytearray(b"\xe8\0\0\0\0\xc3" + bytes(8))
        struct.pack_into("<q", code, 6, 0x10)
        sec = obj.add_section(Section(".text$mn", code, "?f@@YAXXZ"))
        sec.relocs = [(1, "?g@@YAXXZ", IMAGE_REL_AMD64_REL32), (6, "?data@@3HA", IMAGE_REL_AMD64_ADDR64)]
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "t.obj"
            obj.write(path)
            parsed = hybrid.Obj(str(path))
        text = parsed.secs[1]
        self.assertEqual(text.name, ".text$mn")
        self.assertTrue(text.ch & hybrid.SCN_CNT_CODE)
        self.assertEqual(text.selection, 1)  # NODUPLICATES COMDAT
        names = {parsed.syms[si].name: (off, typ) for off, si, typ in text.relocs}
        self.assertEqual(names["?g@@YAXXZ"], (1, IMAGE_REL_AMD64_REL32))
        self.assertEqual(names["?data@@3HA"], (6, IMAGE_REL_AMD64_ADDR64))
        self.assertEqual(hybrid.addend_of(text.data, 6, IMAGE_REL_AMD64_ADDR64), 0x10)
        defined = [s for s in parsed.syms.values() if s.name == "?f@@YAXXZ"]
        self.assertEqual((defined[0].sec, defined[0].cls), (1, hybrid.SYM_EXTERNAL))


class RelocationTests(unittest.TestCase):
    def roundtrip(self, typ, site, target, addend=0, tls_start=None):
        """apply() writes a field that Image.target() reads back as the same target."""
        linker = fake_linker(tls_start=tls_start)
        mem = linker.img.mem
        off = site - BASE
        width = 8 if typ == hybrid.REL_ADDR64 else 4
        struct.pack_into("<q" if width == 8 else "<i", mem, off, addend)
        linker.apply(mem, off, site, typ, target, "test")
        self.assertEqual(linker.img.target(site, 0, typ, addend), target)
        return linker

    def test_rel32_variants(self):
        for k in range(6):
            self.roundtrip(hybrid.REL_REL32 + k, BASE + 0x1000, BASE + 0x2345, addend=-k)

    def test_rel32_with_addend(self):
        self.roundtrip(hybrid.REL_REL32, BASE + 0x1000, BASE + 0x800, addend=0x10)

    def test_addr64_records_base_relocation(self):
        linker = self.roundtrip(hybrid.REL_ADDR64, BASE + 0x1008, BASE + 0x3000, addend=8)
        self.assertEqual(linker.dir64, [0x1008])

    def test_addr32nb_is_image_relative(self):
        linker = self.roundtrip(hybrid.REL_ADDR32NB, BASE + 0x1000, BASE + 0x4321)
        self.assertEqual(struct.unpack_from("<I", linker.img.mem, 0x1000)[0], 0x4321)

    def test_secrel_is_relative_to_tls_template(self):
        linker = self.roundtrip(hybrid.REL_SECREL, BASE + 0x1000, BASE + 0x8004, tls_start=0x8000)
        self.assertEqual(struct.unpack_from("<I", linker.img.mem, 0x1000)[0], 4)

    def test_secrel_outside_tls_is_rejected(self):
        linker = fake_linker(tls_start=0x8000)
        with self.assertRaises(ValueError):
            linker.apply(linker.img.mem, 0x1000, BASE + 0x1000, hybrid.REL_SECREL, BASE + 0x100, "test")

    def test_rel32_out_of_range_is_rejected(self):
        linker = fake_linker()
        with self.assertRaises(ValueError):
            linker.apply(linker.img.mem, 0x1000, BASE + 0x1000, hybrid.REL_REL32, BASE + 0x100000000, "test")


if __name__ == "__main__":
    unittest.main()
