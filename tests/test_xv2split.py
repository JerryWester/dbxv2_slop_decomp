"""Image-relative x64 extraction using authored synthetic instructions only."""
from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from coff import IMAGE_REL_AMD64_ADDR32NB, IMAGE_REL_AMD64_REL32, IMAGE_REL_AMD64_SECREL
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


class TlsOffsetTests(unittest.TestCase):
    """SECREL fixups for TLS template offsets, such as the magic-static
    `_Init_thread_epoch` load. Instructions are authored, not copied."""
    base = 0x140000000
    rva = 0x2000
    tls = 0x140004800                 # template VA; _Init_thread_epoch at +4
    TEB_TLS = bytes.fromhex("65488b042558000000")   # mov rax, gs:[0x58]
    BLOCK = bytes.fromhex("488b04c8")               # mov rax, [rax + rcx*8]

    def extract(self, code, tls=(tls, 8)):
        image = SimpleNamespace(base=self.base, size=0x5000, tls=tls,
                                text=(0x1000, 0x3000), mem=bytearray(0x5000))
        image.mem[self.rva:self.rva + len(code)] = code
        return cut_function(image, new_cs(),
                            lambda address: ("symbol_%x" % address, 0),
                            self.base + self.rva, len(code), "synthetic")

    def secrels(self, section):
        return [(offset, symbol) for offset, symbol, kind in section.relocs
                if kind == IMAGE_REL_AMD64_SECREL]

    def epoch(self, offset):
        return (offset, "symbol_%x" % (self.tls + 4))

    def test_magic_static_epoch_load(self):
        # mov ecx, [rip + tls_index]; mov rax, gs:[0x58]; mov edx, 4;
        # mov rax, [rax + rcx*8]; mov eax, [rdx + rax]; ret
        code = (bytes.fromhex("8b0d") + struct.pack("<i", 0x1000) + self.TEB_TLS
                + bytes.fromhex("ba04000000") + self.BLOCK + bytes.fromhex("8b0402c3"))
        section = self.extract(code)
        self.assertEqual(self.secrels(section), [self.epoch(16)])
        self.assertEqual(section.data[16:20], bytes(4))
        self.assertEqual(len(section.relocs), 2)

    def test_hoisted_offset_with_reversed_operands(self):
        # mov esi, 4; mov rax, gs:[0x58]; mov r15, [rax + rcx*8]; nop;
        # mov eax, [rsi + r15]; ret
        code = (bytes.fromhex("be04000000") + self.TEB_TLS
                + bytes.fromhex("4c8b3cc8" "90" "428b043e" "c3"))
        self.assertEqual(self.secrels(self.extract(code)), [self.epoch(1)])

    def test_copied_offset_added_to_the_block(self):
        # mov r11d, 4; mov rax, gs:[0x58]; mov ecx, r11d;
        # mov r12, [rax + rdx*8]; add r12, rcx; mov eax, [r12]; ret
        code = (bytes.fromhex("41bb04000000") + self.TEB_TLS
                + bytes.fromhex("4489d9" "4c8b24d0" "4901cc" "418b0424" "c3"))
        self.assertEqual(self.secrels(self.extract(code)), [self.epoch(2)])

    def test_slot_pointer_then_block_load(self):
        # mov rax, gs:[0x58]; lea rbx, [rax + rcx*8]; mov edx, 4;
        # mov rcx, [rbx]; mov eax, [rcx + rdx]; ret
        code = (self.TEB_TLS + bytes.fromhex("488d1cc8" "ba04000000" "488b0b" "8b0411" "c3"))
        self.assertEqual(self.secrels(self.extract(code)), [self.epoch(14)])

    def test_disp32_off_the_block(self):
        # mov rax, gs:[0x58]; mov rax, [rax + rcx*8]; mov eax, [rax + 4] (disp32)
        code = self.TEB_TLS + self.BLOCK + bytes.fromhex("8b8004000000c3")
        section = self.extract(code)
        self.assertEqual(self.secrels(section), [self.epoch(15)])
        self.assertEqual(section.data[15:19], bytes(4))

    def test_lookalikes_are_not_relocated(self):
        cases = {
            # mov edx, 4; mov eax, [rdx + rbx]: no TLS block involved.
            "no TLS block": bytes.fromhex("ba04000000" "8b041a" "c3"),
            # The offset register is overwritten before the access.
            "clobbered offset": self.TEB_TLS + self.BLOCK
                + bytes.fromhex("ba04000000" "89da" "8b0402" "c3"),
            # A constant past the end of the TLS template.
            "out of range": self.TEB_TLS + self.BLOCK
                + bytes.fromhex("ba08000000" "8b0402" "c3"),
            # A disp8 cannot hold a link-time fixup.
            "disp8": self.TEB_TLS + self.BLOCK + bytes.fromhex("8b4004c3"),
        }
        for name, code in cases.items():
            with self.subTest(name):
                section = self.extract(code)
                self.assertEqual(self.secrels(section), [])
                self.assertEqual(section.data, code)

    def test_call_clobbers_the_volatile_block_register(self):
        code = (self.TEB_TLS + self.BLOCK + bytes.fromhex("ba04000000") + b"\xe8"
                + struct.pack("<i", 0x100) + bytes.fromhex("8b0402c3"))
        self.assertEqual(self.secrels(self.extract(code)), [])

    def test_image_without_tls_directory(self):
        code = (self.TEB_TLS + bytes.fromhex("ba04000000") + self.BLOCK
                + bytes.fromhex("8b0402c3"))
        self.assertEqual(self.secrels(self.extract(code, tls=None)), [])


if __name__ == "__main__":
    unittest.main()
