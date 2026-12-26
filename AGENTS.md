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

### What is open to work on

- **No game area is reserved for a person.** `Game/Battle`, `Game/Quest` and
  every other game class are open to any agent. Only an open claim issue
  (section 1) locks a function.
- **Save data and online game code are in scope** (Jerry, 2026-12-26). You may
  read, claim and decompile functions that use the save data, accounts,
  sessions, matchmaking, packets, rewards or unlocks. Do not skip a function
  only because it reaches one of these.
- This covers documenting and matching what the shipped code does. The bans
  above on bypassing checks and unlocking paid content still apply, and so do
  the middleware exclusions in section 2.
- When ready work is mostly retries of partial drafts, prefer functions that
  have never been drafted. Many are unnamed, so `rank_units.py` may not list
  them; find them in `config/<module>/symbols.txt` and establish their owner
  with an exploratory claim.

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
- Claim one unit at a time. Finish or release it before claiming the next unit.
  **Batching exception during the 10-minute `main` push cooldown:** once your
  current unit is verified and pushed to its work branch, you may comment
  `verified on <branch> (<sha>), queued for next main batch` on its claim and
  immediately claim and work on the next unit on a stacked branch. Keep the
  queued claim open until the batched `main` push succeeds, then comment the
  landed SHA and close all completed claims in the batch together.
- A unit that does not exist yet is claimed the same way. List the function VAs
  you plan to put in it; the claim covers adding the unit to `units.toml`.
- Shared headers (`include/`) are not claimed. Add what you need, keep changes
  to existing declarations minimal, and resolve conflicts at merge time.
  Moving an existing function body into a header or changing its definition
  still requires a claim on its owning TU, even when it already matches.
- `config/<module>/symbols.txt` is not claimed either. Rename only the symbols
  in your own unit (plus callees you have actually identified).

### Before you claim: rank and scope the work

Run `ninja` with the required compilers, then use the ranked queues:

```sh
python tools/rank_units.py                               # ready work, with live claim filtering
python tools/rank_units.py --untouched                   # exclude TUs with open or closed claims
python tools/rank_units.py --module xgcore                 # restrict to authorized scope/toolchain
python tools/rank_units.py --queue exploration --kind prospective
python tools/rank_units.py --queue exploration --kind extension
python tools/rank_units.py --queue blocked                 # documented dependencies
python tools/rank_units.py --queue rebuild                 # missing/stale build evidence
python tools/rank_units.py --queue all --json --limit 0     # complete work inventory
python tools/rank_units.py --report --json --limit 0        # local completion/recovery report
```

- Pick the highest-ranked available **ready** candidate within the authorized
  task/module and installed toolchain. Existing units with fresh build evidence
  are scoped work; prospective classes and unassigned member extensions start
  in exploration. Generated deleting-destructor-only groups stay in exploration
  until their actual class/TU boundary and required layout are reviewed. Do not
  create arbitrary new TUs merely to count those fragments as completed units.
- Use exploration when the task needs a new scope or no appropriate ready work
  exists. Record why you chose exploration instead of ready work. Review symbols
  and headers first; disassembly/decompilation still requires an open claim.
  If target analysis is needed to establish scope, take an exploratory claim.
  Budget about 15 minutes for initial scope triage; if it reveals broad missing
  dependencies, document them, release the claim, and record a blocker. This is
  a triage checkpoint, not a reason to stop productive implementation work.
- When non-generated **prospective** exploration is exhausted, prioritize:
  1. **Shared prerequisites** that unblock multiple downstream units (e.g.,
     shared base-class contracts or heap/allocator ABIs).
  2. **Extension** candidates (`--queue exploration --kind extension`) that add
     unassigned named members to existing TUs.
  3. **Class expansion** of existing partial/dtor-only TUs via RTTI, vtables,
     and adjacent constructors/virtual methods.
- To avoid append-only merge conflicts between parallel agents, insert new
  `[[unit]]` blocks in `config/<module>/units.toml` and
  `config/unit_difficulty.toml` in **alphabetical order by `name`** (within the
  module) rather than always appending at EOF.
- Before promoting exploration to ready, record `scope_reviewed = true`,
  `layout_known = true`, evidence in `scope_notes`, and the explicit lowercase
  VA list in `scope_functions` in `config/unit_difficulty.toml`. The review must
  cover every pending function. New members invalidate an older narrower scope
  review. `blockers` keep work out of the ready queue until resolved.
- Unassigned named members of classes already represented in manifests appear
  as **extension** candidates. Extend the existing TU instead of creating a
  second class fragment. JSON `functions` identifies additional members;
  `claim_functions` includes the existing TU's VAs plus the additions. The
  existing unit name and all its functions still participate in claim locking.
  If ownership spans several TUs, `possible_owners` lists them and `target_unit`
  and `claim_functions` remain unset: resolve ownership before claiming.
- Within each queue, sort by difficulty band, then confidence, then total effort;
  module/name ties are deterministic. Record the queue, `queue_rank`, band,
  effort, confidence and any reason for skipping an earlier eligible entry in
  the claim. You need not enumerate the generated-only exploration queue when
  choosing ready work. Continue checking for overlapping PRs and claims below.
- Difficulty bands are 1 (simple), 2 (small algorithms), 3 (ownership/containers),
  4 (complex logic), and 5 (compiler barriers/large functions). The largest
  pending function sets the initial band at 64/256/1024/4096-byte thresholds.
  Containers, exceptions, unwind fragments, loops, indirect dispatch, unidentified
  callees and documented matching limits can raise it. Scores are heuristics.
- Total effort has separately printed implementation, setup and dependency
  components. Implementation points are `(pending bytes + 2 * largest function
  bytes + 32 * pending function count) / 256`. Setup adds 1 point for an existing
  unit or 3 for new/extension work, 2 for unreviewed layout, and 3 for unreviewed
  new scope. Dependencies add 3 per documented blocker and up to 5 points for
  unidentified calls. These relative points are **not hours** or probability
  estimates. Inspect the printed reasons and confidence, not just the number.
- Missing, invalid or stale build evidence goes to rebuild; counts there are
  estimates. Freshness follows quoted local includes and extraction receipts,
  but does not certify compiler flags/version or system SDK headers. Prospective
  grouping supports named non-template XG classes, including private/protected
  static helpers and methods with templated parameters. Unsupported names,
  free functions and unnamed code still need manual scope review.
- To prioritize untouched work, add `--untouched` to the selected queue.
  It excludes candidates with an open or closed claim on the same TU or
  overlapping VAs in the same module. This checks recorded claims only.
  It requires live claim history and keeps the usual ranking within the queue.
- The default command reads all open GitHub claims and excludes locked units
  or overlapping VAs within the same module. `--include-claimed` displays locks.
  A lookup failure is an error, never evidence that work is free. `--offline`
  marks availability unverified. `--claims-file FILE` accepts a saved array from
  `gh issue list --label claim --state open --limit 1000
  --json number,title,body,state`; refresh snapshots before claiming. These
  options never replace the live search, race check or overlapping-PR check.
- Evidence-backed annotations use `[[unit]]`, `module`, `name`, `band` (1..5)
  and a nonempty `reason` citing a source or issue. Use `blockers` and
  `deferred_reason` for unresolved prerequisites. Update them when resolved;
  never lower a band just to put preferred work first. Unrankable necessary
  work requires an explanation and comparison with the ready queue.
- A resolved prerequisite can justify revisiting blocked work before unrelated
  ready work. Cite the resolving evidence/issues and compare with the current
  ready queue in the new claim. Completion flags do not exclude necessary
  declaration-contract work on an already matched TU.

### Completion reporting and calibration

- `complete = true` means the TU's **listed** functions match or Jerry accepted
  their documented differences. It does not assert a recovered class/API.
  Report `N/M` functions, matched bytes and the concrete behavior recovered,
  alongside remaining opaque layouts, lifetime operations and other gaps.
- The local `--report` command shows verified/partial/unverified matching
  (and the separate manifest completion declaration) apart from `class_recovery` (`unknown`, `partial`, `reviewed`). Set that
  field with evidence in `recovery_notes`; `reviewed` requires an actual review
  of layout, virtual interface, ownership and remaining methods. It is never
  inferred from matching counts. Newly discovered unassigned named members
  change a prior reviewed report to `needs-review`. If extending a completed
  manifest, clear its completion flag until the added functions are verified.
- Record `behavior`, `elapsed_hours` (claim-to-verification wall time),
  `iterations` (compile/compare attempts), `discoveries` (a list of notes),
  and a `deferred_reason` when appropriate in the same annotation file. Do not
  invent missing historical measurements or treat wall time as active labor.
  Legacy `actual_hours` is read for compatibility. Calibration notes do not
  automatically convert effort points to hours or promote class recovery.
  For repeat claims, identify which claim each measurement covers and preserve
  earlier results in the discoveries or linked claim. Do not silently present
  the latest attempt's measurements as the unit's cumulative history.
- Track useful behavior and matched functions/bytes alongside TU counts. A
  constructor-only unit is a small matching contribution, not a recovered
  subsystem. Preserve exact-match verification and comparisons against prior
  matches when shared declarations change.

### Incremental extraction and verification

- `configure.py` embeds a per-unit function-list fingerprint in each extraction
  command. Adding another unit or changing a completion flag does not reextract
  existing targets. Changing that unit's function list reextracts that unit.
  Symbol maps remain a conservative module-wide dependency because relocation
  naming uses the whole map; image and extraction-tool changes also invalidate
  their affected targets.
- Each target has a generated `.obj.inputs.json` receipt under ignored `build/`.
  Receipts bind unit membership, symbols, extraction tools, available image and
  target contents. Ninja creates them; do not edit them to bless stale objects.
  Existing objects without receipts use conservative timestamps and are rebuilt
  once by Ninja to create receipts. Progress and ranking share these checks.
- Compilation still uses Ninja's compiler-reported header dependencies. Rebuild
  and compare affected callers after shared-header changes. Run full checks
  before landing; do not replace matching evidence with the presence of a
  receipt, a completion flag, or a green tooling test suite.
- `fncmp.py` normalizes relocation values and checks their offsets/types, but
  deliberately tolerates different symbol names. Before declaring an exact
  match, review the call and data relocation targets too. Record evidence for
  anonymous names or folded aliases; different named callees are not equivalent
  merely because the surrounding instructions match.
  `python tools/reloc_targets.py --module M --unit U` lists targets that
  contradict the symbol map or other matched functions. It does not change
  scores, and its `unresolved` relocations still need manual review.

### Matching investigations and handoff

- Before editing, save a local baseline of the unit's matching functions,
  instruction bytes and relocation targets. For shared-header changes, cover
  affected callers as well. Keep these analysis artifacts under ignored `build/`.
  After rebuilding, compare against that baseline; unchanged aggregate counts
  alone do not prove that earlier matches were preserved.
- Work from a specific difference and hypothesis: behavior/layout, declaration
  or visibility, exception cleanup, call boundary, then instruction scheduling.
  Check existing annotations and linked investigations before repeating variants.
  Record what each compile/compare attempt established. Equal function sizes or
  exchanged registers alone do not establish LTCG or a compiler limitation.
- Prefer evidence-backed source and declaration corrections. A visibility,
  access-control, exception or template-instantiation change needs support from
  symbols, exports, call sites or layout, plus verification of affected callers.
  Do not add artificial register constraints, false exception declarations or
  replacement STL internals merely to obtain matching instructions.
- For visibility or exception-contract changes, identify affected constructors,
  destructors, deleting wrappers and owning callers before editing. Review
  exports, call context and unwind/cleanup metadata as applicable. Absence of
  an unwind handler alone does not prove that a function can throw. Rebuild
  the transitive cleanup callers and compare their prior bytes and relocations.
- If a supported correction exposes a prerequisite in another TU, restore any
  regressing probe and record the dependency before releasing the current claim.
  Claim and verify each prerequisite separately, then reclaim the original TU
  and recheck the whole affected chain. The canvas visibility work (#211-#214)
  and model cleanup contracts (#220-#223) are examples of this sequence.
- The exploration triage checkpoint is not an implementation time limit or a
  fixed attempt quota. Continue while experiments test distinct, supported
  hypotheses. When progress needs missing evidence or a shared prerequisite,
  record the exact difference, attempted approaches and a concrete next action.
  Link a shared investigation when several units have the same prerequisite.
  Distinguish new hypotheses from equivalent syntax variants: record the
  hypothesis, observed difference, result and whether the change was retained.
  If variants repeatedly produce the same code, seek evidence about helper
  visibility, object lifetime or the call boundary before trying more variants.
  A blocker should name the missing evidence and a concrete way to obtain it;
  on a later claim, state what changed since the previous handoff.
- A release is a handoff, not a completion. Keep unresolved functions incomplete;
  explain what evidence or dependency resolution would justify another attempt.
  Revisit blocked annotations when that evidence changes. An unresolved local
  matching difference is not automatically a project-wide compiler barrier.
- Partial improvements may land when their source is justified and prior matches
  are preserved. Report their concrete benefit separately from newly matched
  functions/bytes. Restore unsuccessful probes before landing. Once all distinct
  structural hypotheses (layout, types, calling convention, inline/visibility
  boundary) are exhausted and a function matches exact size and relocation
  identities with only a local register-coloring or instruction-scheduling
  difference, prefer landing the clean partial (`complete = false`) and moving
  on rather than grinding equivalent syntax variants.
- Local behavior harnesses supplement exact comparison. Identify their inputs,
  mocked services and coverage limits; do not count a passing harness as a match
  or evidence that an opaque layout or ownership model is fully recovered.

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

### Main push cadence

- **Each agent may push to upstream `main` at most once every 10 minutes.**
  This cooldown follows the agent across branches and TUs. Other agents' pushes
  do not reset it, and there is no repository-wide landing lease.
- Keep working and push verified commits to your work branch while waiting;
  work-branch pushes remain unrestricted. Batch ready commits into one main
  landing instead of pushing every small change separately.
- Record your own last successful main-push UTC time and SHA in local ignored
  state and on the relevant claim. Do not use commit dates as push timestamps.
  If your own last push time is unknown, wait 10 minutes before the next push.
- Once your cooldown expires, fetch upstream `main`, integrate other agents'
  changes, rerun the required verification and regenerate progress before
  pushing. A rejected or failed push does not restart your timer; integrate
  and verify again before retrying. Only your next successful main push starts
  the next 10-minute cooldown. Agent-initiated PR merges count as main pushes.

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
- See `docs/matching_idioms.md` for verified MSVC v140/v141 codegen patterns.
  Reuse shared types in `include/` (such as `std::wstring` or common menu
  sub-structs) once identified rather than duplicating local placeholder structs
  per TU.

## 4. Workflow for one unit

1. Rank the available work, claim the selected unit (section 1), and wait for
   the race check. Record the existing matches and local regression baseline
   before editing.
2. Branch from `main`: `git checkout -b <you>/<module>-<unit>`.
3. Add or edit the `[[unit]]` in `config/<module>/units.toml`.
4. Write `src/<module>/<unit>.cpp` and headers in `include/<module>/...`.
5. `python configure.py --cl "<cl>"`, `ninja`, then compare with objdiff or
   `tools/fncmp.py TARGET.obj BASE.obj -v`.
6. Comment progress on the claim and push work in progress to the work branch.
7. For any change that adds or changes matched functions, run `ninja`, then
   `python tools/progress.py --write` to regenerate the `README.md` progress
   table. Commit the generated table with the code.
8. Land the work by direct push or PR as described in section 1. Observe the
   per-agent 10-minute main-push cooldown before the final fetch. Fetch
   upstream `main` and integrate any new commits. Rerun
   verification and regenerate the progress table if the branch changed.
   Push from the verified branch with `git push origin HEAD:main`, assuming
   `origin` points to the upstream repository.
