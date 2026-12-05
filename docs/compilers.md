# Getting the compilers

You need **cl.exe 19.00.24247** (MSVC v140, VS2015 Update 3 servicing). The
Windows 10 SDK and the v140 headers/libs come with it.

## Windows

1. Install **Visual Studio 2017 Build Tools** (or VS2019 Build Tools).
2. In the installer, under Individual components, tick
   **"VC++ 2015.3 v14.00 (v140) toolset for desktop"**
   (component id `Microsoft.VisualStudio.Component.VC.140`).
3. Open a prompt with `vcvarsall.bat x64 -vcvars_ver=14.0` and check
   `cl` prints `19.00.24247`. If it prints another 19.00.242xx build, note it
   in an issue: the Rich headers say 24247.
4. `python configure.py --cl cl.exe`

Microsoft's note that Build Tools ship the VS2015 toolset:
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

The exact flag for selecting the v140 tools in msvc-wine's wrappers may differ
by version; check `cl` reports 19.00.24247 before trusting any diff.

## Also useful

- **objdiff** (GUI and `objdiff-cli`): https://github.com/encounter/objdiff/releases
- **Steamless** (reference unpacker; our script reimplements its 3.1 x64 path):
  https://github.com/atom0s/Steamless
- Ghidra or IDA for analysis. `config/*/symbols.txt` can be imported as labels.

## Licensing

The MSVC toolset is Microsoft's and needs its license accepted; do not commit
compiler binaries. Game binaries also stay out of the repo (`orig/` is ignored).
