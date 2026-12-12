# Getting the compilers

Each module was built by a different MSVC toolset, and only that toolset's
output is evidence of a match:

| Module | Toolset | `cl` version | Extra flags (see `configure.py`) |
| --- | --- | --- | --- |
| `xgcore.dll` | v140 (VS2015 Update 3) | 19.00.24247 | `/Ob2 /fp:fast` (LTCG stand-in) |
| `render_pass_x64.dll` | v141 (VS2017 15.9) | 19.16.27054 | `/Ob1 /fp:fast` |
| `DBXV2.exe` (game code) | v141 (VS2017 15.9) | 19.16.27054 | `/Ob1 /fp:fast` |

xgcore's Rich header names 19.00.24247. render_pass's Rich header names
19.16.27054 for its game objects. DBXV2 has no Rich header; its game code was
confirmed by matching (`Game/Corn/Match/Manager` differs under v140, and its
template members are called rather than inlined, which needs `/Ob1`).

DBXV2's `/fp:fast` evidence and approval are recorded in
[#892](https://github.com/JerryWester/dbxv2_slop_decomp/issues/892): frame-rate
measurement, light debug drawing and the score-event hash-map load-factor test
agree under this mode. `RoomSearchBg` uses natural time/duration comparisons;
the negated comparisons previously used to fit `/fp:precise` must change with
the flag.

## Per-unit inlining

A unit may optionally set `inline_level = 0`, `1` or `2` in its `[[unit]]`
block to select `/Ob0`, `/Ob1` or `/Ob2`. Omitting it preserves the module's
flags. This changes only that unit's compiler command; target extraction and
function-list fingerprints are unchanged.

Record the matching evidence and issue beside an override. Claim the owning TU
and compare its functions and affected callers before applying one. Issue
[#806](https://github.com/JerryWester/dbxv2_slop_decomp/issues/806) documents
packet classes that need a separate TU and `/Ob2`; switching the whole DBXV2
module to `/Ob2` regresses existing matches.

## Windows

The VS 2017 Build Tools are no longer publicly downloadable, but the
**Visual Studio 2022 Build Tools** installer still offers both old toolsets as
components:

1. Install the **Visual Studio 2022 Build Tools**.
2. In the installer, under Individual components, tick:
   - **"MSVC v140 - VS 2015 C++ build tools (v14.00)"**
     (component id `Microsoft.VisualStudio.Component.VC.140`)
   - **"MSVC v141 - VS 2017 C++ x64/x86 build tools (v14.16)"**
     (component id `Microsoft.VisualStudio.Component.VC.v141.x86.x64`)
   - a Windows 10 or 11 SDK.
3. Check the versions:
   - v140: `C:\Program Files (x86)\Microsoft Visual Studio 14.0\VC\bin\amd64\cl.exe`
     must print `19.00.24247`.
   - v141: `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.16.27023\bin\Hostx64\x64\cl.exe`
     must print `19.16.27054`.
   You can use `vcvarsall.bat x64 -vcvars_ver=14.0` or `-vcvars_ver=14.16`
   from the 2022 Build Tools for a prompt with each toolset.
4. Pass one command per toolset. A small `.cmd` wrapper that sets `INCLUDE`
   (the toolset's `include` dir plus the SDK `ucrt`, `um` and `shared` dirs)
   and then runs that `cl.exe` works well:
   `python configure.py --cl cl140.cmd --cl141 cl141.cmd`

A module whose compiler is not given builds only its target objects.

Microsoft's note that Build Tools ship the older MSVC toolsets:
https://devblogs.microsoft.com/cppblog/visual-studio-build-tools-now-include-the-vs2017-and-vs2015-msvc-toolsets/

## Linux / macOS (wine)

[msvc-wine](https://github.com/mstorsjo/msvc-wine) downloads the same packages
from Microsoft's VS manifest and wraps them for wine. Another x64 decomp
project reports reproducing 19.00.24247 from the pinned **VS 2017 15.9**
manifest this way (unverified here):
https://github.com/Mudcrab-Team/skyrim_decomp/pull/978

```sh
git clone https://github.com/mstorsjo/msvc-wine && cd msvc-wine
./vsdownload.py --major 15 --accept-license --dest ~/msvc \
    Microsoft.VisualStudio.Component.VC.140 Microsoft.VisualStudio.Component.Windows10SDK.17763
./install.sh ~/msvc
python configure.py --cl "~/msvc/bin/x64/cl"   # check the v140 wrapper path msvc-wine creates
```

For v141 add `Microsoft.VisualStudio.Component.VC.v141.x86.x64`. The exact
flag for selecting each toolset in msvc-wine's wrappers may differ by version;
check `cl` reports 19.00.24247 (v140) or 19.16.27054 (v141) before trusting
any diff.

## Also useful

- **objdiff** (GUI and `objdiff-cli`): https://github.com/encounter/objdiff/releases
- **Steamless** (reference unpacker; our script reimplements its 3.1 x64 path):
  https://github.com/atom0s/Steamless
- Ghidra or IDA for analysis. `config/*/symbols.txt` can be imported as labels.

## Licensing

The MSVC toolset is Microsoft's and needs its license accepted; do not commit
compiler binaries. Game binaries also stay out of the repo (`orig/` is ignored).
