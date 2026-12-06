#!/usr/bin/env python3
"""Disassemble functions from an original image, with symbol names.

  disasm.py MODULE NAME_OR_VA [...]       e.g. disasm.py render_pass_x64 0x180016ca0
  disasm.py MODULE --grep REGEX           list symbols whose name matches

MODULE is a folder under config/. The image comes from orig/ (or build/ for
the unpacked exe). Call, jump and RIP-relative targets are printed by name.
"""
import argparse, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xv2split import Image, Namer, load_symbols, new_cs, full_size
from capstone import x86_const as X

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMAGES = {"DBXV2": "build/DBXV2/DBXV2.exe", "xgcore": "orig/xgcore.dll",
          "render_pass_x64": "orig/render_pass_x64.dll"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("module"); ap.add_argument("funcs", nargs="*")
    ap.add_argument("--grep")
    a = ap.parse_args()
    syms = load_symbols(os.path.join(ROOT, "config", a.module, "symbols.txt"))
    if a.grep:
        for va in sorted(syms):
            if re.search(a.grep, syms[va][1]):
                print(f"{va:#x} {syms[va][0]:#6x} {syms[va][1]}")
        return
    img = Image(os.path.join(ROOT, IMAGES[a.module]))
    namer = Namer(img, syms)
    by_name = {s[1]: va for va, s in syms.items()}
    cs = new_cs()
    for f in a.funcs:
        va = int(f, 16) if f.startswith("0x") else by_name[f]
        size, name, _ = syms[va]
        size = full_size(syms, va)
        print(f"; {va:#x} {size:#x} {name}")
        code = img.mem[va - img.base: va - img.base + size]
        for ins in cs.disasm(code, va):
            note = ""
            for op in ins.operands:
                t = None
                if op.type == X.X86_OP_IMM and ins.group(X.X86_GRP_BRANCH_RELATIVE):
                    t = op.imm
                    if va <= t < va + size:
                        note = f"L{t - va:x}"; t = None
                elif op.type == X.X86_OP_MEM and op.mem.base == X.X86_REG_RIP:
                    t = ins.address + ins.size + op.mem.disp
                if t is not None:
                    n, add = namer(t)
                    note = n + (f"+{add:#x}" if add else "")
            print(f"  {ins.address - va:5x}: {ins.bytes.hex():24s} {ins.mnemonic} {ins.op_str}" + (f"   ; {note}" if note else ""))
        print()


if __name__ == "__main__":
    main()
