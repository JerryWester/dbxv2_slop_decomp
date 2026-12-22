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

    # Image base facts follow the control flow, not the address order.
    def volatile_load(self, position=0):
        # lea rcx, [rip + __ImageBase] at the given offset
        return bytes.fromhex("488d0d") + struct.pack("<i", -self.rva - position - 7)

    def external_call(self, position):
        return b"\xe8" + struct.pack("<i", 0x4000 - (self.rva + position + 5))

    def table_read(self):
        # mov eax, dword ptr [rcx + rax*4 + RVA]
        return bytes.fromhex("8b8481") + struct.pack("<I", 0x3500)

    def nonvolatile_read(self):
        # mov eax, dword ptr [r13 + rax*4 + RVA]
        return bytes.fromhex("418b8485") + struct.pack("<I", 0x3500)

    def image_relocations(self, code):
        return [offset for offset, symbol, kind in self.extract(code).relocs
                if kind == IMAGE_REL_AMD64_ADDR32NB and symbol == "symbol_%x" % (self.base + 0x3500)]

    def test_call_on_another_path_does_not_clobber_the_image_base(self):
        # lea; jne read; call external; ret; read:
        code = (self.volatile_load() + b"\x75\x06" + self.external_call(9) + b"\xc3"
                + self.table_read() + b"\xc3")
        self.assertEqual(self.image_relocations(code), [18])

    def test_image_base_loaded_on_one_path_only_is_not_known_at_the_join(self):
        # jne read; lea; read:
        code = b"\x75\x07" + self.volatile_load(2) + self.table_read() + b"\xc3"
        self.assertEqual(self.image_relocations(code), [])

    def test_call_on_one_path_clobbers_the_image_base_at_the_join(self):
        # lea; jne read; call external; read:
        code = (self.volatile_load() + b"\x75\x05" + self.external_call(9)
                + self.table_read() + b"\xc3")
        self.assertEqual(self.image_relocations(code), [])

    def test_image_base_loaded_on_both_paths_is_known_at_the_join(self):
        # jne second; lea; jmp read; second: lea; read:
        code = (b"\x75\x09" + self.volatile_load(2) + b"\xeb\x07" + self.volatile_load(11)
                + self.table_read() + b"\xc3")
        self.assertEqual(self.image_relocations(code), [21])

    def test_loop_backedge_decides_whether_the_image_base_survives(self):
        # lea; loop: read; call external; jne loop; ret
        volatile = (self.volatile_load() + self.table_read() + self.external_call(14)
                    + b"\x75\xf2\xc3")
        self.assertEqual(self.image_relocations(volatile), [])
        nonvolatile = (self.image_base_load() + self.nonvolatile_read() + self.external_call(15)
                       + b"\x75\xf1\xc3")
        self.assertEqual(self.image_relocations(nonvolatile), [11])

    def test_code_without_a_known_path_has_no_image_base(self):
        code = self.volatile_load() + b"\xc3" + self.table_read() + b"\xc3"
        self.assertEqual(self.image_relocations(code), [])

    def test_second_function_under_one_symbol_loads_its_own_image_base(self):
        # ret; padding; lea; read; ret
        code = (b"\xc3" + b"\xcc" * 15 + self.volatile_load(16)
                + self.table_read() + b"\xc3")
        self.assertEqual(self.image_relocations(code), [26])

    def test_image_base_register_copy(self):
        # lea r13; mov rcx, r13; read
        code = self.image_base_load() + bytes.fromhex("4c89e9") + self.table_read() + b"\xc3"
        self.assertEqual(self.image_relocations(code), [13])

    def switch(self, table):
        # mov ecx, [r13 + rax*4 + table]; add rcx, r13; jmp rcx
        return (bytes.fromhex("418b8c85") + struct.pack("<I", self.rva + table)
                + bytes.fromhex("4c01e9ffe1"))

    def test_image_base_reaches_the_cases_of_a_switch(self):
        # The call in the first case is on another path than the second case.
        first, second, table = 20, 26, 35
        code = (self.image_base_load() + self.switch(table)
                + self.external_call(first) + b"\xc3"
                + self.nonvolatile_read() + b"\xc3"
                + struct.pack("<2I", self.rva + first, self.rva + second))
        section = self.extract(code)
        self.assertEqual(self.image_relocations(code), [second + 4])
        self.assertIn((table, "$L14@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertIn((table + 4, "$L1a@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)

    def test_adjacent_tables_belong_to_their_own_switch(self):
        # The second switch follows a load of its own base register, which the
        # cases of the first do not have. Its case must not become a target
        # of the first switch, whose table ends where the second one starts.
        second_switch, last, tables = 20, 40, 48
        code = (self.image_base_load() + self.switch(tables)
                # case of the first switch: lea rcx; mov ebx, [rcx + rax*4 + T2];
                # add rbx, rcx; jmp rbx
                + self.volatile_load(second_switch)
                + bytes.fromhex("8b9c81") + struct.pack("<I", self.rva + tables + 4)
                + bytes.fromhex("4801cbffe3") + b"\xcc"
                # case of the second switch, which still has the base in rcx
                + self.table_read() + b"\xc3"
                + struct.pack("<2I", self.rva + second_switch, self.rva + last))
        self.assertEqual(len(code), tables + 8)
        section = self.extract(code)
        self.assertEqual(self.image_relocations(code), [last + 3])
        self.assertIn((tables, "$L14@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)
        self.assertIn((tables + 4, "$L28@synthetic", IMAGE_REL_AMD64_ADDR32NB), section.relocs)

    def indexed_lea(self, displacement=0x3500):
        # lea rsi, [rcx*4 + RVA]
        return bytes.fromhex("488d348d") + struct.pack("<I", displacement)

    def indexed_relocations(self, code):
        return [(offset, symbol) for offset, symbol, kind in self.extract(code).relocs
                if kind == IMAGE_REL_AMD64_ADDR32NB]

    def test_indexed_rva_lea_used_in_swapped_image_address(self):
        # mov eax, [rsi + r13]
        code = self.image_base_load() + self.indexed_lea() + bytes.fromhex("428b042ec3")
        section = self.extract(code)
        self.assertEqual(self.indexed_relocations(code), [(11, "symbol_140003500")])
        self.assertEqual(section.data[11:15], bytes(4))

    def test_indexed_rva_lea_used_as_image_address_index(self):
        # mov eax, [r13 + rsi]
        code = self.image_base_load() + self.indexed_lea() + bytes.fromhex("418b443500c3")
        self.assertEqual(self.indexed_relocations(code), [(11, "symbol_140003500")])

    def test_indexed_rva_and_image_base_register_copies(self):
        # mov rdi, rsi; mov r14, r13; mov eax, [rdi + r14]
        code = (self.image_base_load() + self.indexed_lea()
                + bytes.fromhex("4889f74d89ee428b0437c3"))
        self.assertEqual(self.indexed_relocations(code), [(11, "symbol_140003500")])

    def test_indexed_rva_32bit_materialization(self):
        # lea esi,[rcx*4+RVA]; mov eax,[rsi+r13]
        code = (self.image_base_load() + bytes.fromhex("8d348d")
                + struct.pack("<I", 0x3500) + bytes.fromhex("428b042ec3"))
        self.assertEqual(self.indexed_relocations(code), [(10, "symbol_140003500")])

    def test_indexed_rva_requires_image_base_on_every_incoming_path(self):
        # RVA is known on both paths, image base only on one.
        load = bytes.fromhex("4c8d2d") + struct.pack("<i", -self.rva - 12 - 7)
        code = self.indexed_lea() + bytes.fromhex("85d27407") + load + bytes.fromhex("428b042ec3")
        self.assertEqual(self.indexed_relocations(code), [])
        # A subregister overwrite of the established image base also kills it.
        overwrite = (self.image_base_load() + self.indexed_lea()
                     + bytes.fromhex("85d2740641bd00000000428b042ec3"))
        self.assertEqual(self.indexed_relocations(overwrite), [])

    def test_indexed_numeric_lea_without_image_address_use(self):
        # add esi, 1; ret. The displacement merely resembles an RVA.
        code = self.image_base_load() + self.indexed_lea() + bytes.fromhex("83c601c3")
        self.assertEqual(self.indexed_relocations(code), [])

    def test_indexed_rva_overwritten_by_subregister_write(self):
        # mov esi, 0; mov eax, [rsi + r13]
        code = self.image_base_load() + self.indexed_lea() + bytes.fromhex("be00000000428b042ec3")
        self.assertEqual(self.indexed_relocations(code), [])

    def test_indexed_rva_calls_preserve_only_nonvolatile_facts(self):
        call = b"\xe8" + struct.pack("<i", 0x4000 - (self.rva + 20))
        code = self.image_base_load() + self.indexed_lea() + call + bytes.fromhex("428b042ec3")
        self.assertEqual(self.indexed_relocations(code), [(11, "symbol_140003500")])
        # lea rax, [rcx*4 + RVA]; call; mov eax, [rax + r13]
        volatile = (self.image_base_load() + bytes.fromhex("488d048d")
                    + struct.pack("<I", 0x3500) + call + bytes.fromhex("428b0428c3"))
        self.assertEqual(self.indexed_relocations(volatile), [])
        # A volatile image-base register is also lost across the call.
        base = bytes.fromhex("488d05") + struct.pack("<i", -self.rva - 7)
        volatile_base = base + self.indexed_lea() + call + bytes.fromhex("8b0406c3")
        self.assertEqual(self.indexed_relocations(volatile_base), [])

    def test_indexed_rva_branch_join_requires_every_path(self):
        # test edx, edx; je use; mov esi, 0; use: mov eax, [rsi+r13]
        code = (self.image_base_load() + self.indexed_lea()
                + bytes.fromhex("85d27405be00000000428b042ec3"))
        self.assertEqual(self.indexed_relocations(code), [])
        # The branch can also bypass the defining LEA entirely.
        bypass = (self.image_base_load() + bytes.fromhex("85d27408")
                  + self.indexed_lea() + bytes.fromhex("428b042ec3"))
        self.assertEqual(self.indexed_relocations(bypass), [])

    def test_indexed_rva_index_may_hold_an_image_base_on_one_path(self):
        # test edx,edx; je candidate; mov rcx,r13;
        # candidate: lea rsi,[rcx*4+RVA]; mov eax,[rsi+r13]
        code = (self.image_base_load() + bytes.fromhex("85d274034c89e9")
                + self.indexed_lea() + bytes.fromhex("428b042ec3"))
        self.assertEqual(self.indexed_relocations(code), [])

    def test_indexed_rva_branch_join_preserves_agreed_facts(self):
        # test edx, edx; je use; nop; nop; use: mov eax, [rsi+r13]
        code = (self.image_base_load() + self.indexed_lea()
                + bytes.fromhex("85d274029090428b042ec3"))
        self.assertEqual(self.indexed_relocations(code), [(11, "symbol_140003500")])

    def test_indexed_rva_loop_backedge_can_invalidate_provenance(self):
        # use: mov eax,[rsi+r13]; mov esi,0; jmp use
        code = (self.image_base_load() + self.indexed_lea()
                + bytes.fromhex("428b042ebe00000000ebf5"))
        self.assertEqual(self.indexed_relocations(code), [])
        # use: mov eax,[rsi+r13]; test edx,edx; jne use; ret
        preserved = (self.image_base_load() + self.indexed_lea()
                     + bytes.fromhex("428b042e85d275f8c3"))
        self.assertEqual(self.indexed_relocations(preserved), [(11, "symbol_140003500")])

    def test_indexed_rva_rejects_scaled_base_rva_and_segment(self):
        # mov eax,[rsi+r13*2]; mov eax,[r13+rsi*2]; mov eax,gs:[rsi+r13]
        for use in ["428b046e", "418b447500", "65428b042e"]:
            code = self.image_base_load() + self.indexed_lea() + bytes.fromhex(use + "c3")
            self.assertEqual(self.indexed_relocations(code), [])
        # lea rsi,[r13*4+RVA] already has a known image base in its index.
        double_base = (self.image_base_load() + bytes.fromhex("4a8d34ad")
                       + struct.pack("<I", 0x3500) + bytes.fromhex("428b042ec3"))
        self.assertEqual(self.indexed_relocations(double_base), [])

    def test_indexed_rva_rejects_unknown_indirect_control_flow(self):
        # jmp rdx; mov eax,[rsi+r13]; ret
        code = self.image_base_load() + self.indexed_lea() + bytes.fromhex("ffe2428b042ec3")
        self.assertEqual(self.indexed_relocations(code), [])

    def test_indexed_rva_lea_added_to_the_image_base(self):
        # add rsi, r13; mov eax, [rsi]
        code = self.image_base_load() + self.indexed_lea() + bytes.fromhex("4c01ee8b06c3")
        section = self.extract(code)
        self.assertEqual(self.indexed_relocations(code), [(11, "symbol_140003500")])
        self.assertEqual(section.data[11:15], bytes(4))
        # The same sum accumulated in the image-base register:
        # add r13, rsi; mov eax, [r13]
        swapped = self.image_base_load() + self.indexed_lea() + bytes.fromhex("4901f5418b4500c3")
        self.assertEqual(self.indexed_relocations(swapped), [(11, "symbol_140003500")])

    def test_indexed_rva_lea_overwriting_its_own_index_before_add(self):
        # lea rsi, [rsi*4 + RVA]; add rsi, r13; mov eax, [rsi]
        code = (self.image_base_load() + bytes.fromhex("488d34b5")
                + struct.pack("<I", 0x3500) + bytes.fromhex("4c01ee8b06c3"))
        self.assertEqual(self.indexed_relocations(code), [(11, "symbol_140003500")])

    def test_indexed_rva_add_lookalikes_are_not_relocated(self):
        cases = {
            "unknown addend": "4801de8b06c3",              # add rsi, rbx
            "32-bit add": "4401ee8b06c3",                  # add esi, r13d
            "subtraction": "4c29ee8b06c3",                 # sub rsi, r13
            "added to itself": "4801f68b06c3",             # add rsi, rsi
            "memory addend": "490375008b06c3",             # add rsi, [r13]
            "overwritten RVA": "be000000004c01ee8b06c3",   # mov esi, 0; add rsi, r13
            "overwritten base": "41bd000000004c01eec3",    # mov r13d, 0; add rsi, r13
            # test edx, edx; je add; mov esi, 0; add: add rsi, r13
            "one path only": "85d27405be000000004c01eec3",
        }
        for name, tail in cases.items():
            with self.subTest(name):
                code = self.image_base_load() + self.indexed_lea() + bytes.fromhex(tail)
                self.assertEqual(self.indexed_relocations(code), [])
                self.assertEqual(self.extract(code).data[7:], code[7:])

    def test_indexed_rva_ignores_unreachable_use_and_out_of_image_values(self):
        code = self.image_base_load() + self.indexed_lea() + bytes.fromhex("c3428b042ec3")
        self.assertEqual(self.indexed_relocations(code), [])
        for displacement in [0x800, 0x5000, 0xfffff000]:
            code = self.image_base_load() + self.indexed_lea(displacement) + bytes.fromhex("428b042ec3")
            self.assertEqual(self.indexed_relocations(code), [])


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
