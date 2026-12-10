"""Image-relative x64 extraction using authored synthetic instructions only."""
from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from coff import IMAGE_REL_AMD64_ADDR32NB, IMAGE_REL_AMD64_REL32
from xv2split import cut_function, new_cs


class ImageRelativeTests(unittest.TestCase):
    base = 0x140000000
    rva = 0x2000

    def image_base_load(self):
        # lea r13, [rip + __ImageBase]
        return bytes.fromhex("4c8d2d") + struct.pack("<i", -self.rva - 7)

    def extract(self, code):
        image = SimpleNamespace(base=self.base, size=0x5000,
                                text=(0x1000, 0x3000), mem=bytearray(0x5000))
        image.mem[self.rva:self.rva + len(code)] = code
        return cut_function(image, new_cs(),
                            lambda address: ("symbol_%x" % address, 0),
                            self.base + self.rva, len(code), "synthetic")

    def test_nonindexed_static_address(self):
        # lea rsi, [r13 + RVA]
        code = self.image_base_load() + bytes.fromhex("498db5") + struct.pack("<I", 0x3500) + b"\xc3"
        section = self.extract(code)
        self.assertIn((10, "symbol_%x" % (self.base + 0x3500), IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertEqual(section.data[10:14], bytes(4))

    def test_scale_one_swapped_image_base(self):
        # movzx eax, byte ptr [rax + r13 + RVA]
        code = self.image_base_load() + bytes.fromhex("420fb68428") + struct.pack("<I", 0x3500) + b"\xc3"
        section = self.extract(code)
        self.assertIn((12, "symbol_%x" % (self.base + 0x3500), IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertEqual(section.data[12:16], bytes(4))

    def test_usual_scaled_dynamic_index(self):
        # mov eax, dword ptr [r13 + rax*4 + RVA]
        code = self.image_base_load() + bytes.fromhex("418b8485") + struct.pack("<I", 0x3500) + b"\xc3"
        section = self.extract(code)
        self.assertIn((11, "symbol_%x" % (self.base + 0x3500), IMAGE_REL_AMD64_ADDR32NB), section.relocs)

    def test_object_offsets_and_scaled_image_base_are_not_rvas(self):
        # mov eax, [rbx + rax*4 + disp]; mov eax, [rax + r13*2 + disp]
        # Neither expression is an address relative to one image base.
        tail = (bytes.fromhex("8b8483") + struct.pack("<I", 0x3500)
                + bytes.fromhex("428b8468") + struct.pack("<I", 0x3500) + b"\xc3")
        section = self.extract(self.image_base_load() + tail)
        self.assertEqual(section.data[7:], tail)
        self.assertEqual(len(section.relocs), 1)

    def test_two_image_bases_are_not_one_image_relative_address(self):
        # mov eax, [r13 + r13 + disp]
        tail = bytes.fromhex("438b842d") + struct.pack("<I", 0x3500) + b"\xc3"
        section = self.extract(self.image_base_load() + tail)
        self.assertEqual(section.data[7:], tail)
        self.assertEqual(len(section.relocs), 1)

    def test_byte_index_and_dword_case_tables(self):
        # Both code references and the two RVA case entries must be relocated;
        # byte-valued selector entries remain data, without relocations.
        byte_offset, case_offset = 33, 25
        code = (self.image_base_load()
                + bytes.fromhex("420fb68428") + struct.pack("<I", self.rva + byte_offset)
                + bytes.fromhex("418b8c85") + struct.pack("<I", self.rva + case_offset)
                + b"\xc3"
                + struct.pack("<2I", self.rva + 24, self.rva + 7)
                + bytes([0, 1, 0]))
        section = self.extract(code)
        self.assertIn((12, "$L21@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertIn((20, "$L19@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertIn((25, "$L18@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertIn((29, "$L7@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertEqual(section.data[25:33], bytes(8))
        self.assertEqual(section.data[33:], bytes([0, 1, 0]))

    def test_swapped_byte_table_stops_disassembly(self):
        # The payload intentionally resembles a RIP-relative instruction. It
        # must remain untouched table data when no dword table is present.
        payload = bytes.fromhex("488b0500000000")
        code = (self.image_base_load() + bytes.fromhex("420fb68428")
                + struct.pack("<I", self.rva + 17) + b"\xc3" + payload)
        section = self.extract(code)
        self.assertEqual(section.data[17:], payload)
        self.assertEqual([offset for offset, _, _ in section.relocs], [3, 12])

    def test_local_nonindexed_code_address_does_not_end_code(self):
        # lea rsi, [r13 + local label]; call external; ret
        code = (self.image_base_load() + bytes.fromhex("498db5")
                + struct.pack("<I", self.rva + 14) + b"\xe8"
                + struct.pack("<i", 0x4000 - (self.rva + 19)) + b"\xc3")
        section = self.extract(code)
        self.assertIn((10, "$Le@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertIn((15, "symbol_%x" % (self.base + 0x4000), IMAGE_REL_AMD64_REL32), section.relocs)

    def test_overwritten_base_register_is_an_object_address(self):
        # mov r13, rbx; lea rsi, [r13 + object offset]
        tail = bytes.fromhex("4989dd498db5") + struct.pack("<I", 0x3500) + b"\xc3"
        section = self.extract(self.image_base_load() + tail)
        self.assertEqual(section.data[7:], tail)
        self.assertEqual(len(section.relocs), 1)

    def test_subregister_write_destroys_the_image_base(self):
        # mov r13d, 1; movzx eax, byte ptr [rax + r13 + object offset]
        tail = (bytes.fromhex("41bd01000000420fb68428")
                + struct.pack("<I", 0x3500) + b"\xc3")
        section = self.extract(self.image_base_load() + tail)
        self.assertEqual(section.data[7:], tail)
        self.assertEqual(len(section.relocs), 1)

    def test_call_clobbers_a_volatile_image_base_register(self):
        # lea rax, [rip + __ImageBase]; call external; lea rsi, [rax + offset]
        code = (bytes.fromhex("488d05") + struct.pack("<i", -self.rva - 7)
                + b"\xe8" + struct.pack("<i", 0x4000 - (self.rva + 12))
                + bytes.fromhex("488db0") + struct.pack("<I", 0x3500) + b"\xc3")
        section = self.extract(code)
        self.assertEqual(section.data[12:], code[12:])
        self.assertEqual(len(section.relocs), 2)

    def test_call_preserves_a_nonvolatile_image_base_register(self):
        code = (self.image_base_load() + b"\xe8"
                + struct.pack("<i", 0x4000 - (self.rva + 12))
                + bytes.fromhex("498db5") + struct.pack("<I", 0x3500) + b"\xc3")
        section = self.extract(code)
        self.assertIn((15, "symbol_%x" % (self.base + 0x3500), IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertEqual(len(section.relocs), 3)


if __name__ == "__main__":
    unittest.main()
