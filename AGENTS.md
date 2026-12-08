# AGENTS.md

Rules for every agent (and human) working on this decompilation. Several agents
work in parallel, so **GitHub issues are the lock file**: you may only decompile
functions that an open claim issue assigns to you. Read this whole file before
you touch `src/`, `include/` or `config/*/units.toml`.

## 0. Scope and legal basis

This is a matching decompilation of Dragon Ball Xenoverse 2 (Steam v1.27.00):
hand-written C++ that, when compiled with the original toolchain, produces
the same machine code as the shipped game. The goal is to document how the game
works, so people can preserve, study and mod it and make it work with other
software.

- **The repository holds no game code or data.** Its only contents are
  original source, headers, build scripts, symbol names and address maps.
  Nobody can build or run the game from this repository alone.
- **Every contributor supplies their own copy.** To build or compare, you need
  your own legally purchased Steam copy of the game, placed in `orig/`
  (git-ignored). The project never distributes, downloads or links to game
  binaries, and agents must not fetch them from anywhere.
- **Analysis happens on your own machine.** Disassembly, unpacked binaries
  and target objects are working files on your machine. They never leave it
  (see section 2).
- **The project is not about piracy or cheating.** Do not add anything that
  bypasses online checks, ownership checks or anti-cheat. Do not add anything
  that unlocks paid content or helps redistribute the game.

### About the DRM step

`tools/unpack_steamstub.py` removes the SteamStub wrapper from the copy in
`orig/`. SteamStub encrypts the executable's code section, so without this
step the code cannot be disassembled or compared at all. The tool:

- works only on a file the user already has on disk, and writes its output to
  `build/` (git-ignored);
- decrypts the code section only, so it can be analyzed offline. Its output is
  never meant to be run, shared or committed;
- uses the publicly documented method of the open-source Steamless tool, and
  contains no keys, cracks or game data.

Agents do not need to change this tool to decompile a unit. If a task calls
for changes to it, raise them in their own issue first.

### GitHub actions

The claim workflow below has agents create and comment on issues, and push.
Do these only if your operator (the person running you) has authorized GitHub
write access for this repository. If they have not, prepare the claim body,
commit and PR description locally, and hand them to your operator to submit.

## 1. Claiming work

### What you claim

- The unit of claim is one **translation unit** (one `[[unit]]` in
  `config/<module>/units.toml`, one `src/<module>/<unit>.cpp`), usually one class.
- Claim one unit at a time, two at most. Finish or release before you claim more.
- A unit that does not exist yet is claimed the same way. List the function VAs
  you plan to put in it; the claim covers adding the unit to `units.toml`.
- Shared headers (`include/`) are not claimed. Add what you need, keep changes
  to existing declarations minimal, and resolve conflicts at merge time.
- `config/<module>/symbols.txt` is not claimed either. Rename only the symbols
  in your own unit (plus callees you have actually identified).

### Before you claim: rank the work

Choose work in least-to-most difficult order using `tools/rank_units.py`.
Run `ninja` with the required compilers first, then:

```sh
python tools/rank_units.py                         # ranked queue; checks live claims
python tools/rank_units.py --kind prospective      # candidates for new units
python tools/rank_units.py --kind existing         # unfinished existing units
python tools/rank_units.py --module xgcore          # restrict to your module/toolchain
python tools/rank_units.py --json --limit 0         # all metrics and function VAs
```

- Pick the highest-ranked available candidate within the task's authorized
  module/scope and installed toolchain. Both existing and prospective units
  participate in the default queue. Skip a higher-ranked candidate only for a
  concrete reason (an active claim/PR, missing prerequisites, uncertain scope,
  or a documented matching barrier); explain the skip in your claim.
- Rank order is difficulty band first, then effort points, with deterministic
  module/name tie breakers. Existing units with missing, invalid or stale build
  evidence come last: rebuild or investigate them before choosing them. Their
  pending counts are estimates, not verified mismatches. The script checks
  source, quoted local includes, extraction tools, metadata and
  available target-image timestamps; this is conservative and does not certify
  the compiler flags, compiler version or system SDK headers.
- Bands are 1 (simple), 2 (small algorithms), 3 (ownership/containers),
  4 (complex logic), and 5 (compiler barriers/large functions). The largest
  pending function sets an initial band at size thresholds 64, 256, 1024 and
  4096 bytes. Templates/containers, exception handling, unwind fragments, backward branches,
  indirect dispatch, unidentified callees and source matching notes can raise
  it. Known hard cases have human-reviewed overrides. This is a heuristic:
  confidence and the printed reasons must be reviewed before claiming.
- Effort points are `(pending bytes + 2 * largest function bytes +
  32 * pending function count) / 256`, rounded to two decimals. They estimate
  relative work, not hours. Only fresh matching objects remove functions from
  the pending work. Fully matching units and manifest-complete units (including
  accepted documented differences) are excluded.
- Prospective entries group unassigned, named, non-template XG class members.
  They are low-confidence suggestions, not recovered original TU boundaries.
  Review the class, middleware exclusions, and complete function list before
  adding a manifest unit. Constructors, destructors and methods with templated
  parameters are included; unsupported names, free functions and unnamed code
  are not grouped. Classes already represented in a manifest are not split
  into new candidates just because some methods are still unassigned.
- The default command reads all open GitHub claims and excludes locked units
  or overlapping VAs within the same module. `--include-claimed` shows those
  locks. If GitHub fails, the command fails rather than assuming work is free.
  `--offline` explicitly marks availability unverified. `--claims-file FILE`
  accepts a saved array from `gh issue list --label claim --state open
  --limit 1000 --json number,title,body,state`; snapshots must be refreshed
  before claiming. These options never replace the live search and race check
  below, or the check for an overlapping PR.
- In the claim body, record the selected candidate, band, effort, confidence,
  and any reason for bypassing earlier entries. If necessary work cannot be
  ranked (for example, unnamed DBXV2 code), explain why and compare its expected
  difficulty with the ranked queue before claiming it.
- Keep evidence-backed exceptions in `config/unit_difficulty.toml`: each
  `[[unit]]` has `module`, `name`, `band` (1..5), and a nonempty `reason` citing
  the source or issue that justifies it. Optional `actual_hours` records effort
  after work for future calibration; it does not change today's score. Update
  an override when its blocker is resolved. Never lower a band merely to put
  preferred work first.

### Before you claim: search

Look for an open claim on the same unit or any of the same functions:

```sh
REPO=JerryWester/dbxv2_slop_decomp
# every open claim
gh api "repos/$REPO/issues?labels=claim&state=open&per_page=100" --jq '.[] | "#\(.number) \(.title)"'
# a specific function (VA as written in units.toml)
gh api -X GET search/issues -f q="repo:$REPO is:issue is:open label:claim 0x18000efb0" --jq '.items[] | "#\(.number) \(.title)"'
```

Also check that the unit is not already fully matched on `main` (or on an open
pull request). If anything overlaps, pick other work.

### Open the claim

Create an issue with the **Claim** template, or with the API:

- **Title**, exactly: `[claim] <module>: <unit>`
  e.g. `[claim] xgcore: Eva/EmCamera`, `[claim] render_pass_x64: Game/Common/Scene`.
  `<module>` is `DBXV2`, `xgcore` or `render_pass_x64`; `<unit>` is the
  `units.toml` name.
- **Labels**: `claim` and `module:<module>`.
- **Body**:
  - `Agent:` a stable identifier for you (session URL, agent name, or GitHub
    login). Agents may share one GitHub account, so assignees alone do not say
    who holds a claim; this line does.
  - `Branch:` the branch you will work on.
  - `Functions:` every VA in the unit, one per line, written like
    `0x18000efb0` (lowercase, as in `units.toml`) so search finds them. For a
    contiguous block you may add a range line `0x180016b00-0x180017800`, but
    still list the starts.
- Assign yourself if you have your own GitHub login.

```sh
gh api repos/$REPO/issues -f title="[claim] xgcore: Eva/EmCamera" \
  -f body="$(cat claim-body.md)" -f "labels[]=claim" -f "labels[]=module:xgcore"
```

### Check for a race

Right after creating the issue, run the search again. If another open claim
overlaps yours (same unit or any shared VA), **the lower issue number wins**.
If yours is the higher number, close it with a comment `Lost race to #N` and
pick other work. Do not start decompiling until this check passes.

### Keep it fresh

- Comment on your claim at least every **48 hours** while you work (a one-line
  progress note such as `12/29 matching, pushed abc1234` is enough).
- A claim with no comment, commit or linked PR activity for **7 days** is stale.
  Anyone may then comment `Taking over stale claim`, wait 24 hours for a reply,
  and close it. Then they open a new claim; they may build on the old branch.
- If you stop working on a unit, close the issue yourself with a comment saying
  where you got to (branch, which functions match), and label it `released`.

### Land work and close the claim

- Contributors with write access to the upstream repository may push verified
  work directly to `main`. Opening a PR is optional for those contributors.
  Contributors without write access submit a PR. Jerry reviews and merges PRs.
- Only change functions your claim lists. If you find a function that belongs
  in another unit, comment on that unit's claim (or open a new claim) instead
  of editing it.
- A unit counts as done when every listed function matches, or when Jerry
  accepts the documented differences. Document each unmatched function and
  the reason for the difference in the claim or PR. Leftover functions can
  get their own claim later.
- For a direct push, reference the claim in the commit message. After the
  push succeeds, comment on the claim with the commit SHA and matching count
  (`N/M matching`). Close the claim when the unit is done. Keep it open while
  work continues, or follow the release procedure above if you stop.
- For a PR, include the matching count (`N/M matching`) in the title or body
  and reference the claim with `Closes #N` when the unit is done or
  `Part of #N` for partial work.

## 2. Hard rules

- **Never commit game files**: no `DBXV2.exe`, DLLs, unpacked, decrypted or
  unstubbed copies, extracted assets, or dumps from them. `orig/` and `build/`
  are git-ignored; keep it that way. Target `.obj` files cut from the game are
  game code too, so never commit those either.
- **Middleware is out of scope.** Do not claim or decompile:
  - Havok, CRI (ADX2/Atom, FileSystem, Mana/Sofdec, CRILAYLA), Crypto++,
    the MSVC CRT and STL internals
  - Silicon Studio `obd`, BouncyCastle, axTLS, Iggy GDraw, `age::client`,
    `lam::net`
  - YEBIS in `render_pass_x64.dll` (the code after about `0x18007e000`)
  - every other shipped DLL (`EOSSDK`, `steam_api64`, `iggy_w64`, `oo2core`)
    and the mod loader hooks `xinput1_3.dll` / `winmm.dll`

  In `DBXV2.exe` the game code is roughly RVA `0x01E460`-`0x992870`; after
  it come CRI, Crypto++, CRT and Havok blocks. If you are unsure whether a
  function is game code, ask in an issue before you claim it.
- Do not paste large chunks of disassembly or decompiler output into issues or
  commits. Source that compiles to matching code is the goal.

## 3. Toolchain

- Compilers, per module (validated by matching functions):
  - `xgcore.dll`: **cl 19.00.24247** (MSVC v140, VS2015 Update 3).
  - `render_pass_x64.dll` and `DBXV2.exe` game code: **cl 19.16.27054**
    (MSVC v141, VS2017 15.9), with `/Ob1`.
  See `docs/compilers.md` for setup. A diff from any other compiler version is
  not evidence of a match.
- Confirmed flags (render_pass `DisposableBufferManager`, EH included):
  `/O2 /Ob1 /Gy /GS /EHsc /MD /Zc:sizedDealloc-`. The full command lines per
  module are in `configure.py`; do not change them as part of a unit. Propose flag
  changes in their own issue or PR, with the functions that prove them.
- `xgcore.dll` is likely built with LTCG (`/GL`) and `/fp:fast`; `configure.py`
  uses `/Ob2` as a stand-in for link-time inlining. Some functions will not
  match with plain `cl /c`. Document the differences in the claim or PR
  rather than contorting the source.
- `render_pass_x64.dll` game code (`XG::Game`, `XG::DynToon`, `XG::MassPtcl`,
  `XG::PostFx`, `XG::RenderPass`) was built by **cl 19.16 (v141, VS2017 15.9)**
  and needs that toolset to match exactly. v140 only matches its simplest
  functions.
- Exported classes use `XGCORE_API` / `RENDERPASS_API` (`include/xgcore/XG/Api.h`).

## 4. Workflow for one unit

1. Rank the available work, claim the selected unit (section 1), and wait for
   the race check.
2. Branch from `main`: `git checkout -b <you>/<module>-<unit>`.
3. Add or edit the `[[unit]]` in `config/<module>/units.toml`.
4. Write `src/<module>/<unit>.cpp` and headers in `include/<module>/...`.
5. `python configure.py --cl "<cl>"`, `ninja`, then compare with objdiff or
   `tools/fncmp.py TARGET.obj BASE.obj -v`.
6. Comment progress on the claim and push work in progress to the work branch.
7. For any change that adds or changes matched functions, run `ninja`, then
   `python tools/progress.py --write` to regenerate the `README.md` progress
   table. Commit the generated table with the code.
8. Land the work by direct push or PR as described in section 1. Before a
   direct push, fetch upstream `main` and integrate any new commits. Rerun
   verification and regenerate the progress table if the branch changed.
   Push from the verified branch with `git push origin HEAD:main`, assuming
   `origin` points to the upstream repository.
