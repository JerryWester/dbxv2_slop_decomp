#!/usr/bin/env python3
"""Remove SteamStub variant 3.1 (x64) from a PE, Steamless-compatible.

Usage: unpack_steamstub.py IN.exe OUT.exe [--strip-bind]

Steps (same as Steamless' SteamStubVariant31 x64 handler):
  1. The 0xF0-byte stub header sits just before the entry point. It is
     XOR-chained in 4-byte words (first word is the seed key).
  2. The payload is XOR-chained with the key left over from step 1 (not needed
     for unpacking, but decoded so --dump-payload can save it).
  3. Unless Flags has NoEncryption (0x2), the code section is AES-256-CBC:
       iv   = AES-256-ECB-decrypt(key, header.AES_IV)
       data = AES-256-CBC-decrypt(key, iv, stolen16 + raw_code_section)
     The result is written back at the code section's raw offset.
  4. AddressOfEntryPoint is set to the original entry point.
The .bind section is left in place by default so file offsets stay identical to
the shipped exe; --strip-bind drops it if it is the last section.
"""
import argparse, struct, sys
import pefile
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

HDR_SIZE = 0xF0
SIGNATURE = 0xC0DEC0DF
FLAG_NO_ENCRYPTION = 0x2

HDR_FMT = "<IIQQIIQIIIIIIIIQQ32s16s16s16s32s40s"
HDR_FIELDS = ("XorKey Signature ImageBase AddressOfEntryPoint BindSectionOffset "
              "Unknown0000 OriginalEntryPoint Unknown0001 PayloadSize DRMPDllOffset "
              "DRMPDllSize SteamAppId Flags BindSectionVirtualSize Unknown0002 "
              "CodeSectionVirtualAddress CodeSectionRawSize AES_Key AES_IV "
              "CodeSectionStolenData EncryptionKeys Unknown0003 IdataPtrs").split()
assert struct.calcsize(HDR_FMT) == HDR_SIZE


def steam_xor(buf: bytearray, size: int, key: int = 0) -> int:
    off = 0
    if key == 0:
        key = struct.unpack_from("<I", buf, 0)[0]
        off = 4
    for x in range(off, size, 4):
        val = struct.unpack_from("<I", buf, x)[0]
        struct.pack_into("<I", buf, x, val ^ key)
        key = val
    return key


def aes(key, mode, data):
    d = Cipher(algorithms.AES(key), mode).decryptor()
    return d.update(data) + d.finalize()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("inp"); ap.add_argument("out")
    ap.add_argument("--strip-bind", action="store_true")
    ap.add_argument("--dump-payload")
    a = ap.parse_args()

    raw = bytearray(open(a.inp, "rb").read())
    pe = pefile.PE(data=bytes(raw), fast_load=True)
    ep = pe.OPTIONAL_HEADER.AddressOfEntryPoint
    ep_off = pe.get_offset_from_rva(ep)

    hdr_buf = bytearray(raw[ep_off - HDR_SIZE: ep_off])
    xkey = steam_xor(hdr_buf, HDR_SIZE)
    h = dict(zip(HDR_FIELDS, struct.unpack(HDR_FMT, hdr_buf)))
    if h["Signature"] != SIGNATURE:
        sys.exit(f"not SteamStub 3.1 x64 (signature {h['Signature']:#x})")
    print(f"SteamStub 3.1 x64: appid={h['SteamAppId']} flags={h['Flags']:#x} "
          f"OEP={h['OriginalEntryPoint']:#x} code VA={h['CodeSectionVirtualAddress']:#x} "
          f"code raw size={h['CodeSectionRawSize']:#x}")

    if a.dump_payload:
        p_off = pe.get_offset_from_rva(ep - h["BindSectionOffset"])
        p_size = (h["PayloadSize"] + 0xF) & ~0xF
        payload = bytearray(raw[p_off:p_off + p_size])
        steam_xor(payload, p_size, xkey)
        open(a.dump_payload, "wb").write(payload)

    if not h["Flags"] & FLAG_NO_ENCRYPTION:
        sec = next(s for s in pe.sections
                   if s.VirtualAddress <= h["CodeSectionVirtualAddress"] < s.VirtualAddress + s.Misc_VirtualSize)
        off = sec.PointerToRawData
        n = h["CodeSectionRawSize"]
        key = h["AES_Key"]
        iv = aes(key, modes.ECB(), h["AES_IV"])
        enc = h["CodeSectionStolenData"] + bytes(raw[off:off + n])
        enc = enc[:len(enc) & ~0xF]
        dec = aes(key, modes.CBC(iv), enc)
        # dec[0:16] is the plaintext of the stolen block; the stub writes the
        # whole plaintext starting at the section's start.
        m = min(len(dec), sec.SizeOfRawData)   # never resize the file
        raw[off:off + m] = dec[:m]
        name = sec.Name.rstrip(b"\0").decode()
        print(f"decrypted {m:#x} bytes of {name}")

    pe2 = pefile.PE(data=bytes(raw), fast_load=True)
    pe2.OPTIONAL_HEADER.AddressOfEntryPoint = h["OriginalEntryPoint"]
    if a.strip_bind:
        last = pe2.sections[-1]
        if last.Name.rstrip(b"\0") != b".bind":
            sys.exit(".bind is not the last section; refusing to strip")
        pe2.FILE_HEADER.NumberOfSections -= 1
        pe2.OPTIONAL_HEADER.SizeOfImage = last.VirtualAddress
        cut = last.PointerToRawData
        last.Name = b"\0" * 8; last.VirtualAddress = last.Misc_VirtualSize = 0
        last.PointerToRawData = last.SizeOfRawData = 0; last.Characteristics = 0
        out = bytearray(pe2.write())[:cut]
    else:
        out = bytearray(pe2.write())
    open(a.out, "wb").write(out)
    print(f"wrote {a.out}")


if __name__ == "__main__":
    main()
