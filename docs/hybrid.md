# Hybrid builds

`tools/hybrid.py` patches the functions we have decompiled over a copy of the
original module, so the game runs our compiled code mixed with the original.
It is a testing aid: a function can match byte for byte and still be wired up
wrong, and a function that does not match yet can still be checked for the
right behavior.

```sh
ninja                                   # compile build/<module>/base/*.obj first
python tools/hybrid.py xgcore           # -> build/hybrid/xgcore.dll (+ .map)
python tools/hybrid.py render_pass_x64  # -> build/hybrid/render_pass_x64.dll
```

The output is game code. It stays in `build/` (git-ignored) and is never
committed or shared.

## What it does

1. **Selects hooks.** Every function listed in `units.toml` whose
   `symbols.txt` name is defined by its unit's compiled object is a candidate.
   Options narrow it down:
   - `--matching-only`: only exact matches (a check of the linker itself);
   - `--unit NAME` / `--exclude-unit NAME`: whole units;
   - `--exclude NAME_OR_0xVA`: single functions, for bisecting a crash.
2. **Links our code into new sections** (`.hydata` + `.hytext`, or one
   `.hybrid` section when the PE header has room for only one). It takes the
   hooked functions and everything of ours they need: inline COMDAT copies,
   string literals and constants, unwind data and EH funclets. `.CRT$`
   initializers and debug sections are left out.
3. **Resolves everything else to the original image:**
   - names in `config/<module>/symbols.txt`;
   - names learned from exactly matching functions: where our object has a
     relocation, the original instruction encodes the original target.
     Our private copies of functions with a known address (inline COMDATs,
     catch/unwind funclets paired through both FuncInfos) teach more names
     when they are byte-identical to the original;
   - names learned from differing functions, only for an identical
     instruction with an identical neighbor on each side, and only when all
     such evidence agrees;
   - RTTI type descriptors, by their decorated name string;
   - `__imp_X` slots, with a `jmp [__imp_X]` thunk for direct calls to `X`;
   - aliases in `config/<module>/hybrid.txt` (see below).
   Data the original has (globals, static members, vtables, the security
   cookie, TLS) always resolves to the original storage, so state is shared.
4. **Patches** a `jmp rel32` over the entry of each hooked function. Every
   caller, including vtables, exports and other modules, reaches our code.
5. **Rebuilds the exception directory** (original entries plus ours, sorted)
   and the **base relocations** (ours added; entries under a patch dropped),
   and updates the PE checksum.

A hooked function stays original when anything it needs cannot be resolved,
when it needs writable state that the original keeps at an unknown address
(static locals, singletons, file statics; LTCG may have inlined their users
into original code, so a private copy would split the state), or when it is
shorter than the 5-byte jump. `--allow-private-state` overrides the state
rule for experiments. The map lists every such function and why.

## The map

`build/hybrid/<file>.map` lists the new sections, every hook (original VA,
our VA, exact or differing, unit), the functions left original with the
missing names, our writable data, and warnings such as conflicting evidence.

For hooked functions that match exactly, the tool checks every relocation of
our linked copy against the original instruction. Each must reach the
original target, our hooked replacement of it, an identical literal, the same
import slot, our own compiled copy of the same function, or another copy of a
symbol the original holds twice. The exit status is nonzero if any differs.

## `hybrid.txt`

Some names in our source have no counterpart in the original under the same
calling contract, or are not yet in `symbols.txt`. `config/<module>/hybrid.txt`
maps them for hybrid builds only (matching ignores it):

```
?Free@HeapManager@XG@@QEAAXPEAX@Z 0x1800d1890   # the original function
?g_heap@XG@@3VHeapManager@1@A fresh               # stateless stand-in
```

Add an alias only with evidence that the original has the same calling
contract (cite it in a comment). When a name is identified for real, put it
in `symbols.txt` and remove the alias.

## Testing in the game

1. Back up the game's original `xgcore.dll` (or `render_pass_x64.dll`) from
   the install folder.
2. Copy `build/hybrid/<file>` over it.
3. Run the game. If it crashes, bisect with `--unit` / `--exclude-unit` /
   `--exclude`, rebuild and retry.
4. Restore the backup (or use Steam's *Verify integrity of game files*).

`DBXV2.exe` can also be built (from the unpacked copy in `build/`), but
AGENTS.md says the unpacked executable is for offline analysis only and is
never meant to be run, so the hybrid exe is for structural checks only.
Running our exe code in the game would need a different approach (for
example a loader that applies the same hooks in memory after SteamStub has
decrypted the original code) and a project decision first.

## Limits

- Only functions the units list are hooked. Inline copies of other functions
  are private to our code; the original's own callers keep the originals.
- xgcore is LTCG-built: some original functions use custom calling
  conventions. Names learned from exact matches are safe, because the
  original call site passes the same arguments. A `hybrid.txt` alias needs
  its own evidence.
- Our objects' dynamic initializers do not run, and the original's run on
  the original storage. Functions whose state would be a private copy are
  left original (see above).
