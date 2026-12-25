# Xenoverse 2 decompilation (scaffold)

Matching decompilation of Dragon Ball Xenoverse 2, game version **1.27.00** (Steam):
`DBXV2.exe`, `xgcore.dll` and `render_pass_x64.dll`. Third-party code (Havok,
CRI, Crypto++, EOS, Steam, Iggy, Oodle) and the mod loaders (`xinput1_3.dll`,
`winmm.dll`) are out of scope.

The exe's file version resource reads 1.26.1.0 (build 360157, PE timestamp
`0x6AAA4CB1`), but that is a stale resource: the build is the 1.27.00 release.
Use the PE timestamp to check that your copy matches.

No game files are in this repository. Bring your own copy.

## Progress

Functions that match exactly, out of each module's game code (middleware and
CRT are not counted). Regenerate with `python tools/progress.py --write` after
`ninja`; every PR that adds or changes matched functions updates this table.

<!-- progress:begin -->
| Module | Functions matched | % functions | % code bytes |
|---|---:|---:|---:|
| `DBXV2` | 13094 / 33784 | 38.76% | 22.91% |
| `render_pass_x64` | 1622 / 2200 | 73.73% | 62.37% |
| `xgcore` | 3060 / 5406 | 56.60% | 27.26% |
<!-- progress:end -->

The functions still to match in `DBXV2`, by size (in bytes, including chained
fragments). A parked draft is a function that a unit with source lists but
that does not match yet; a never-drafted function is in no such unit.

<!-- size-progress:begin -->
`DBXV2` functions left, by size:

| Size (bytes) | Left | Never drafted / parked draft | Bytes left | Matched |
|---|---:|---:|---:|---:|
| 0-31 | 2325 | 2314 / 11 | 38,129 | 2970 / 5295 |
| 32-63 | 2391 | 2345 / 46 | 114,752 | 2055 / 4446 |
| 64-127 | 4036 | 3856 / 180 | 377,415 | 2970 / 7006 |
| 128-255 | 4467 | 4154 / 313 | 815,275 | 2702 / 7169 |
| 256-511 | 3563 | 3125 / 438 | 1,319,030 | 1553 / 5116 |
| 512-1023 | 2481 | 2000 / 481 | 1,750,085 | 681 / 3162 |
| 1024-2047 | 1046 | 770 / 276 | 1,452,105 | 138 / 1184 |
| 2048-4095 | 287 | 187 / 100 | 771,164 | 20 / 307 |
| 4096+ | 94 | 74 / 20 | 766,108 | 5 / 99 |
| **Total** | **20690** | | **7,404,063** | |
<!-- size-progress:end -->

## Setup

```sh
pip install -r requirements.txt          # Python 3.11+
mkdir orig && cp <game>/bin/{DBXV2.exe,xgcore.dll,render_pass_x64.dll} orig/
python configure.py --cl "<v140 cl>" --cl141 "<v141 cl>"   # see docs/compilers.md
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
| Read target | `tools/disasm.py MODULE NAME_OR_VA` | Disassembly with symbol names; `--grep REGEX` lists symbols. |
| Compare | objdiff / `tools/fncmp.py` | Relocation target names are ignored (`functionRelocDiffs: none`), since unknown callees are `sub_XXXX`. |

## What we know about the toolchain (and what is guessed)

- `render_pass_x64.dll`: 795 C++ objects from cl **19.00.24247** (VS2015 U3, v140),
  linked by 14.16.27054 (VS2017 15.9). Best first target. The Rich header also
  lists **57 C++ objects from cl 19.16.27054** (VS2017 15.9). Newer cl writes
  `mov eax,-1` where v140 writes `or eax,-1`. Scanning every function for that
  pattern splits the DLL cleanly: all game code (`XG::Game`, `XG::DynToon`,
  `XG::MassPtcl`, `XG::PostFx`, `XG::RenderPass`, roughly 0x180017000 to
  0x18007e000) uses `mov`, and the middleware after it uses `or`. So the game
  TUs are the 19.16 objects and need the **v141 (14.16) toolset** to match
  exactly; the v140 builds here match the simple functions only because both
  compilers emit the same code for them.
- v140 cl cannot parse the UCRT headers in recent Windows SDKs
  (`_mm_loadu_si64` in `wchar.h`). Build with the 10.0.10240.0 UCRT headers,
  for example after `vcvars64.bat -vcvars_ver=14.0`:
  `set "INCLUDE=%INCLUDE:10.0.26100.0\ucrt=10.0.10240.0\ucrt%"`.
- `xgcore.dll`: 206 objects with Rich product id 0x108 build 24247, which
  in the usual comp_id table is a **LTCG** (/GL) object. If that holds,
  functions were code-generated at link time with cross-TU inlining, and
  matching needs a `/GL` + link step, not just `cl /c`. Most small functions
  still match with plain `cl /c`; the ones that don't show LTCG effects
  (setters inlined into callers, volatile registers kept live across calls).
  xgcore is built with **`/fp:fast`**: float `==` has no parity (`jp`) check,
  and `tanf` of a constant folds. xgcore also uses **`/Ob2`** here, which stands in
  for LTCG inlining of out-of-line setters (EmLight::AssignMotion needs it);
  render_pass keeps `/Ob1`.
- `DBXV2.exe`: Rich header wiped. Linker 14.16. Game code matches with
  **v141 (cl 19.16.27054) and `/Ob1`** (`Game/Corn/Match/Manager`).
- Flags confirmed on render_pass `DisposableBufferManager` (23 functions,
  EH included): `/O2 /Ob1 /Gy /GS /EHsc /MD /Zc:sizedDealloc-`.
  - `/Ob1`: only functions marked inline (or defined in the class body) are
    inlined. If the target calls a small function that cl inlines, the original
    was out of line in the .cpp; if the target inlines it, put it in the header.
  - `/Zc:sizedDealloc-`: `delete[]` calls unsized `operator delete[]`.
  - Classes in the DLLs are `__declspec(dllexport)` (implicit `operator=` is
    exported), and xgcore functions are called through `__imp_` (dllimport).
    Use `RENDERPASS_API` / `XGCORE_API` from `include/xgcore/XG/Api.h`.

## Known gaps

- Jump tables are cut with the function, so objdiff shows them as code bytes.
- Data references get placeholder names `dat_XXXX`; no data splitting yet.
- `frag_` symbols are chained-unwind pieces of a parent function (MSVC
  shrink-wrapping). The splitter now appends directly following frags to the
  function, so sizes in symbols.txt are only the head.
- Symbol names come from the project symbol map (`symbols/xv2split/`); exported
  leaf functions and data that `.pdata` misses were added by `tools/add_exports.py`.
- Not verified against a real cl.exe 19.00.24247 build yet: the end-to-end test
  used clang-cl as a stand-in compiler.
