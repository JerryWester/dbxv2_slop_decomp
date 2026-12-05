# Xenoverse 2 decompilation (scaffold)

Matching decompilation of Dragon Ball Xenoverse 2 (Steam, 1.26.01.0, build 360157):
`DBXV2.exe`, `xgcore.dll` and `render_pass_x64.dll`. Third-party code (Havok,
CRI, Crypto++, EOS, Steam, Iggy, Oodle) and the mod loaders (`xinput1_3.dll`,
`winmm.dll`) are out of scope.

No game files are in this repository. Bring your own copy.

## Setup

```sh
pip install -r requirements.txt          # Python 3.11+
mkdir orig && cp <game>/bin/{DBXV2.exe,xgcore.dll,render_pass_x64.dll} orig/
python configure.py --cl "<cl.exe command>"   # see docs/compilers.md
ninja                                    # unpacks the exe, cuts target objs, compiles src/
```

Open the folder in [objdiff](https://github.com/encounter/objdiff); `configure.py`
writes `objdiff.json`. Without objdiff, `tools/fncmp.py TARGET.obj BASE.obj -v`
gives a text diff and a match percentage.

## How it works

| Step | Tool | Notes |
|---|---|---|
| Remove DRM | `tools/unpack_steamstub.py` | SteamStub 3.1 x64, same algorithm as Steamless. Output keeps every file offset of the original. |
| Find functions | `tools/xv2split.py symbols` | From `.pdata`, exports (real mangled names), imports (`__imp_` names) and direct call targets (leaf functions). Writes `config/<module>/symbols.txt`. |
| Name things | edit `symbols.txt` | Use MSVC mangled names so target and base symbols pair up. `--merge` keeps your names on regenerate. |
| Pick a TU | `config/<module>/units.toml` | One `[[unit]]` per .cpp with its functions. |
| Cut targets | `tools/xv2split.py extract` | One COMDAT section per function. Calls, jumps, RIP-relative operands, jump tables and image-base RVAs become relocations. |
| Compile | `cl.exe` via ninja | Flags in `configure.py` (guesses, see below). |
| Compare | objdiff / `tools/fncmp.py` | Relocation target names are ignored (`functionRelocDiffs: none`), since unknown callees are `sub_XXXX`. |

## What we know about the toolchain (and what is guessed)

- `render_pass_x64.dll`: 795 C++ objects from cl **19.00.24247** (VS2015 U3, v140),
  linked by 14.16.27054 (VS2017 15.9). Best first target.
- `xgcore.dll`: 206 objects with Rich product id 0x108 build 24247, which
  in the usual comp_id table is a **LTCG** (/GL) object. If that holds,
  functions were code-generated at link time with cross-TU inlining, and
  matching needs a `/GL` + link step, not just `cl /c`. Unverified.
- `DBXV2.exe`: Rich header wiped. Linker 14.16. Compiler unknown; assumed the
  same as render_pass until codegen says otherwise.
- Flags (`/O2 /Gy /GS /EHsc /MD`, no `/guard:cf`) are guesses from imports and
  load config. Tune them in `configure.py`.

## Known gaps

- Jump tables are cut with the function, so objdiff shows them as code bytes.
- Data references get placeholder names `dat_XXXX`; no data splitting yet.
- `frag_` symbols are chained-unwind pieces of a parent function, not functions.
- Not verified against a real cl.exe 19.00.24247 build yet: the end-to-end test
  used clang-cl as a stand-in compiler.
