# Verified MSVC Matching Idioms

Evidence-backed codegen patterns observed with the confirmed compilers
(`cl 19.00.24247` / v140 for `xgcore.dll`; `cl 19.16.27054` / v141 with `/Ob1`
for `render_pass_x64.dll` and `DBXV2.exe`). Prefer natural C++ supported by
layout, symbols, and call sites; never add artificial register constraints,
false `noexcept`, or replacement STL internals.

## STL Containers & Allocators (`DBXV2`, MSVC v141)

- **Always `#include "XG/Heap.h"` when using `std::vector` or `new`/`delete`.**
  Without `XG/Heap.h`, global `operator delete` resolves to CRT `??3`, which
  shrinks `std::vector::_Tidy()` below MSVC's inline threshold and causes
  `~vector()` to inline everywhere. With `XG/Heap.h`, `operator delete` calls
  `__imp_?HeapFree@XG@@YAXPEAX@Z`, keeping `_Tidy()` out-of-line naturally.
- **Keeping single-use `_Tidy()` / `clear()` out-of-line:**
  When a TU instantiates only one `std::vector<T>` or `std::list<T>` and the
  original calls an out-of-line `_Tidy()` or `clear()`, declare an explicit
  extern template instantiation in the `.cpp`:
  ```cpp
  extern template void std::vector<MyElem>::_Tidy();
  extern template void std::list<MyElem>::clear() noexcept;
  ```
- **Keeping a single `std::function::operator=(Binder)` out-of-line:**
  The game calls the assignment from `std::bind`, cl expands it when the unit
  has only one (often with a security cookie the game does not have). The
  binder type can be written without naming a private method, with a cast:
  ```cpp
  extern template std::function<void(float)>& std::function<void(float)>::operator=(
      decltype(std::bind(static_cast<void (Cls::*)(float)>(nullptr),
                         static_cast<Cls*>(nullptr), std::placeholders::_1))&&);
  ```
  Name the address of the game's standalone copy and the call site in the
  comment (`CharaShareStateRideFw`, `AIBehaviorNpcMove`).
- **Swap-to-clear idiom (`std::vector`):**
  Named local empty vectors swapped with member vectors (`std::vector<T> tmp;
  m_vec.swap(tmp);`) before later destructor statements produce the exact
  inlined `>= 0x1000` over-aligned `HeapFree` + `_invalid_parameter_noinfo_noreturn`
  sequence at scope exit (seen in `Kokuzouko`, `XV1Kokuzouko`).
- **`std::list` destructor out-of-line:**
  Using the same element type across multiple `std::list` members causes MSVC to
  keep `std::list::~list()` out-of-line instead of inlining each one.
- **`std::map` / `std::set` (`_Tree::_Tidy`):**
  With a trivially-destructible value type (`std::map<int, int>`), `~_Tree()`
  calls out-of-line `_Tree::erase(begin(), end())`. With a non-trivially-destructible
  value type (`std::map<int, std::wstring>`), MSVC inlines `_Tidy()` directly into
  `_Tree::_Erase(_Root())` + header reset + `HeapFree(_Myhead)` (seen in `MenuOptionHud`).
- **`std::wstring` vs. opaque `0x20` structs:**
  In `DBXV2`, `sub_140049330` is `std::wstring::~basic_string` and `sub_1401b9fe0`
  is `std::wstring::_Tidy_deallocate`. When an element struct's implicit destructor
  needs the full EH-state frame (e.g., `Result`), use real `std::wstring` members
  rather than opaque `0x20` byte arrays with declared destructors.

### Expanded or called string assignment

In a file that includes `<string>` (see the end of this section), cl 19.16 expands
`basic_string::assign(pointer, count)` together with its reallocation when the function itself calls it **inside a loop**. The rule was
found with scratch files and holds at `/Ob1` and `/Ob2`, for `char` and
`wchar_t`, and for `append(pointer, count)` too:

- **Expanded:** `text.assign(source, wcslen(source))` in a `for` or `while`
  body. For a string built in the loop, construct it empty and assign after
  that: `const char* file = files[i]; std::string path; path.assign(file, strlen(file));`
  (constructor of `Menu/OptionForStandAlone`, #1991, exact; `path = file` or a
  constructor argument gave a call).
- **Called with a count:** the same call outside a loop, and `operator=` or a
  constructor from a pointer anywhere. Both only expand down to
  `assign(pointer, count)`.
- **Expanded without a loop:** a constructor from a literal with its length, when
  the text does not fit into the object: `std::string path("data/msg/lobby_text_", 20);`
  (`Menu/Logo::StateLoad`, #2032, and `AutoTalk::Load`, both exact). Without the
  length it stays a call.
- **Called with the pointer alone:** `text = source` in a file that declares
  `extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);`
  in namespace `std`.
- One function can hold both forms: `Menu/PopupUlt::Open` (#1987, exact) clears
  each text with the first form and sets it with the third in the same loop.

A loop is not always enough: conditions in front of the call count against it.
In `SpecParamSystem::FinishFiles` (#2022, partial) cl expands the assignment behind
a search loop, but calls it when `if (kind != 9 || chara == -1) continue;` stands
before the search. If retail expands and ours calls, look at the tests around the
call before trying other forms of the call.

**It depends on the includes: a file with or without `<string>`.** All rules above hold
for a file that includes `<string>`, directly or through a header. In a file that gets
`std::string` and `std::wstring` only through `<vector>`, `<list>`, `<stdexcept>` or
`<functional>` (all include `<xstring>`, not `<string>`), cl also expands
`assign(pointer, count)` and its reallocation outside a loop, for `=` and for a
constructor from a pointer too, and it expands the destructor of a local string without an
`extern template`. Which headers bring `<string>`: `<sstream>`, `<locale>`, `<regex>`,
`<bitset>`, and many headers of this project.

- Exact only without `<string>`: `AddItem` of `OptionForGallery` and `OptionForStandAlone`,
  `MakeTextKey` of `MenuTrainingHud` and `MenuPhotoSettingsHud`, `CmnGuideWindow::SetText`,
  `Menu/OggyBase::SetMessageSourceFile`, `TtlHudDetailWindow::UpdateTexts` (#2207, #2162),
  `AutoTalk::SetText` and `DeleteTalk` (#2222).
- Exact only with `<string>`: the constructor and destructor of `MenuOption`,
  `StringUtil::EscapeMarkup`, two map functions of `Message/OverrideMgr`.
- `extern template` lines written to get calls in a file with `<string>` can do harm once
  the header is gone: `AddAttachmentAction` of `XG/MapEvent` went from 6% to 99% when both
  went (#2243). Test them together, not one after the other.

The effect goes by file, not by class or header. `CmnDemoPlayer`, `Menu/Result`, `CMap`,
`LoadVs` and `EditMenu` also lose exact functions without `<string>`. Our sources get it
there through a header; if that header drops it, include it in the `.cpp` of the unit.

The cause is an earlier use of the same member, for the same character type (#2247,
compile-only probes with `Common/StringUtil`). An inline function that stands before the
code and is never called is enough, and `<string>` has many of them:

| Inline function before the code | Effect on the code behind it |
|---|---|
| `wstring(pointer, count)`, as in `operator""s` of `<string>` | `assign(pointer, count)` of `wstring` is called, not expanded |
| `a += b` with two `wstring`, or `a + b` | the first three `append(pointer)` of `EscapeMarkup` are expanded, not only two |
| constructor from a pointer, copy, `push_back`, `append(pointer)` | none seen |

Uses with `char` do not change the code for `wchar_t`. The order of the functions in the
file makes no difference. `<xlocnum>` (in every stream header) has both effects for `wchar_t`;
`<streambuf>`, `<system_error>`, `<mutex>` and `<future>` only change the code for `char`;
`<memory>`, `<functional>`, `<thread>` and `<chrono>` change neither. `StringUtil` needs
the second use without the first, which no tried header gives, so its file or one of its
headers has an inline function that is not known. Do not add one to get the match.

The number of uses in the file matters. Scratch forms of `LevelUp::SetLevels` (#2259), in a
file without `<string>`: as the only user of `assign(pointer, count)` cl expands it with its
reallocation; one more function in the file that assigns a string, and it is called.
GUESS: `<string>` has the same effect because its inline functions, such as `to_wstring`,
are such users.
If the game expands a string function and ours
calls it, or the other way round, look at the includes first, also at those of the
project headers. Do not put `<string>` into a widely used header when `<vector>` or
`<stdexcept>` is enough; `Menu/OggyBase.h` has none for this reason.

**Older `extern template` lines can hide a match.** Many of these lines for string
functions were added before the effect of the include was known. Test a partial unit
without `<string>` both with and without them, and remove only the lines that hurt:
`ButtonGuide` (#2249) and `RecordXvs` (#2239) became fully exact and
`RecordTop::MakeStatTexts` (#2244) exact this way, but the `vector<int>` destructor of
`RecordTop` keeps its line. A function can also get worse, as `RecordTop::SetMark` did.
Two related findings from these units:

- An expanded helper counts against the inlining budget. `MakeStatTexts` of both
  Record units is exact only with the steps of each line written out.
- `text.assign(L"", 0)` takes the text pointer before it stores the size;
  `text.clear()` stores the size first (`ButtonGuide::vf09`).

Earlier versions of this page explained the same difference with
`std::basic_string<unsigned short>` (#2136 to #2145). Nothing uses that type any more.

## Loops, Comparisons & Call Boundaries

- **Unsigned vs. signed vector size comparison:**
  - `m_vec.size() > i` emits `cmp rax, rsi; ja`
  - `i < m_vec.size()` emits `cmp rdx, rax; jb`
  - `for (int i = 0; i < 32u; ++i)` emits `movsxd rcx, edi` for array indexing
    and unsigned `cmp edi, 0x20; jb` for the loop bound (seen in `TtlDeckSelect`).
- **A loop over an array of known size that counts up beside its pointer:** if retail
  keeps `inc ebx; add rdi, 4; cmp ebx, 4; jb` for a small array and cl counts down
  (`sub edi, 1; jne`), uses a 64-bit index or unrolls the loop, write an `int` counter
  against a bound of type `size_t`:
  `for (int i = 0; i < sizeof(array) / sizeof(array[0]); ++i)`.
  It also works for one element, where cl otherwise drops the loop, and in a template with
  the array as a reference. An unsigned counter or an `int` against a literal gives the
  other forms; so does a bound of type `unsigned int` (`NUM` of a template). Exact with it:
  the constructor, `Load` and `Release` of `Demo/Effects`, `Stage::Release`,
  `CharaAttach::BeginToon`, `CLobbyStatueManager::ReleaseEntries`,
  `TtlBattleAction::StateOpenCommand` and the destructor of `TtlBattleFinish` (#2295).
  Not every loop has this form: `CLobbyStatueManager::vf03` counts down over the same array.
  To find candidates, look for `cmp reg32, N; jb` backwards in the target only.
- **Range-based `for` vs. a loop with iterators over the value of a map:**
  `for (T*& x : found->second)` keeps the found node in `rax` and swaps the registers of
  the end and of a parameter. If retail loads the first element into the register that
  held the node (`mov rdi, [rbx+20h]; mov rbx, [rbx+18h]`), write
  `for (auto it = found->second.begin(), end = found->second.end(); it != end; ++it)`
  with `T*& x = *it;` as its first line. `*it` without the name gives a counted loop.
  Four functions of `Demo/Sound` match with it (#2254). The declaration of both iterators
  in the head matters on its own, too: `const auto end = v.end();` before the loop exchanged
  the registers of iterator and counter (`Lobby/VfxManager::SetVisible`, #2617, exact).
- **The end of a vector read before its beginning:** declare it first,
  `for (auto end = v.end(), it = v.begin(); it != end; ++it)`. A range-based `for` and
  the usual order read the beginning first (`XG/NaviMesh`, two functions exact, #2261).
- **Iterator load order:**
  Caching `auto it = v.begin(); auto end = v.end();` before a loop reproduces
  `[rcx+0]` before `[rcx+8]` load ordering (seen in `VfxManager`).
- **Sequential null-checks before `Finalize()` + `delete`:**
  Writing two sequential guards (`if (p) { p->Finalize(); } if (p) { delete p; p = nullptr; }`)
  reproduces loading `p` into a nonvolatile register before `Finalize()` and
  reloading `[this+off]` before `delete` (seen in `PartnerCustomize`).
- **By-value vs. `const T&` temporaries:**
  Passing a signed `int` to `const unsigned int&` creates a stack temporary while
  keeping the loop counter in a register (seen in `RecordEmblem`). Passing an
  `int` instead of `bool` for a 0/1 flag emits `xor r8d, r8d; cmp ...; sete r8b`
  zero-extension (seen in `RecordEmotion`).
- **`std::memset` vs. scalar zeroing:**
  `std::memset(&field, 0, 8)` emits `xor eax, eax; mov [rbx+off], rax`, whereas
  direct field assignment reuses an already-zeroed callee-saved register like
  `rsi` (seen in `RoomControl`, `TtlMenuFigureSelect`).
  Inline memset of an odd size (e.g. `0x5f`) is not expanded; it calls `memset`.
  In an inline sub-object constructor, `memset` of a pointer array also keeps a zero
  register of its own next to the null member initializers (seen in `CmnBg`).
- **Rolled zeroing loops (8 qword stores per iteration, `sub rdx, 1; jne`, then
  tail stores):** this comes from a counted loop (`for (int i = 0; i < N; ++i)
  m_words[i] = 0;`) inside a *separate small inline constructor* of the
  sub-object. v141 fully unrolls the same loop when it sits in the larger owning
  constructor, and it also fully unrolls arrays of elements with zeroing
  constructors. Value-init (`m_arr()`) calls `memset`. Dword loops are merged
  into qword stores, so 42 ints give 2 iterations plus 5 qwords. Seen in `Main`
  (20 pointers at +0xe0) and `QuestStats` (14 three-int slots at +0x9c).
- **Tail call after a stack record:** a local whose address is passed to a call
  blocks a later tail call in the same scope. Closing the local's scope first
  (`{ const Param p[2] = ...; Set(&p[mode]); }`) lets v141 emit the final
  `jmp` (seen in `SearchSetting::vf09`).
- **Several ids, one flag:** `if (id == 1 || id == 2 || ...)` over constants
  below 32 gives `cmp`/`ja` plus `bt` without a subtract; a `switch` whose cases
  compute a value gives a jump table. `int x = id == 2; if (!x) x = id == 7;`
  gives two `sete`, while `id == 2 || id == 7` gives branches (seen in
  `DuelDialog::Open`).
- **Choosing a member function pointer:** `if (x != k) m_state = &A; else m_state =
  &B;` loads `A`, skips on `jne` and loads `B` over it, with one shared store. A
  conditional expression builds two 16-byte temporaries, and the `x == k` order
  swaps the two loads (seen in `StampList::StateMain`).
- **Table values next to a member store:** read the table entries into locals
  before `m_items[i] = item;` and then call through `m_items[i]`. Calling through
  the local drops the loop counter; reading the tables in the call's argument
  list puts the store between the loads (seen in `StampList::BindPad`).
- **Packed color channels (xgcore, v140):** `value = (value & mask) | (byte << n);`
  in one statement keeps the 32-bit mask. `value &= mask; value |= byte << n;`
  is narrowed to a byte store (seen in `EmColor32`).
- **Sin/cos pairs under `/fp:fast` (xgcore):** take both from one inline helper
  with out-references (`EmSinCos(s, c, angle)`). Two local `sinf`/`cosf` results
  give the same size but another operand order in the rotated sums (seen in
  `EmSpritePolygon::Rotate` and `EmSpriteAccum::ApplyTrans`).
- **Loads moved across stores when copying into a local struct (v141):**
  Declare the local inside nested positive checks (`if (received) { data = ...;
  if (data != nullptr) { State state; ... } }`). With early returns, or with the
  copy in an inline helper, v141 keeps the loads and stores in source order
  (seen in `NeQEnd::vf06` and `NeQStart::vf06`).

- **Element access in unrolled vertex loops (xgcore):** `vertices[i].x = ...` and a
  reference (`auto& v = vertices[i]; v.x = ...`) schedule the stores differently
  once the loop is unrolled. Try both. A vertex color typed `EmColor32` also
  matters: its copy operator makes `vertices[n] = vertices[0]` copy member by
  member with integer moves (seen in `EmSpriteCollision::drawRect`).

- **Inline the whole container method, not its member access (xgcore):**
  `container->m_techniques[i]->ApplyTechnique(ctx)` written in place and the same
  statement inside a small inline function have equal size but use other scratch
  registers, also in code that follows. When a same-size difference is only a
  scratch register, check whether retail inlined an exported method there. The
  exported signature counts too: unused branches fold away but still matter
  (seen in 22 `EmDrawUtil` wrappers).
- **Reference parameters in inline float helpers (`/fp:fast`):** constants passed
  by value fold early, so `* 2.0f` becomes `x + x`. With `const float&`
  parameters the multiplication stays (seen in `EmDrawUtil::DrawPlaneGridBase`,
  which uses `lerp(-1.0f, 1.0f, t)`).

- **Volatile registers live across a call to a private helper (xgcore, v140):**
  when the target keeps `this` or a pointer in `r8`-`r11` across a call, the
  compiler knew which registers the callee uses. Plain `cl /c` does the same if
  the callee is defined earlier in the TU with internal linkage
  (`static __declspec(noinline)`); an external definition in the same TU does
  not work. Write the helper's real body: its register use decides the result.
  `fncmp.py` skips static functions, so keep the manifest entry in the owning
  unit. See `Eva/EmMatrixMath.h` (`MultiplyMatrix`, `TransposeRotation`).
- **Declare unknown XG callees as C++, not `extern "C"` (`/EHsc`):**
  Under `/EHsc`, MSVC assumes `extern "C"` functions do not throw, so calling
  an unknown callee declared `extern "C"` drops the caller's EH unwind frame
  (`mov qword ptr [rsp+...], -2` and `nop`). Declare unknown XG callees as
  ordinary C++ functions unless there is evidence for C linkage (seen in
  `Log/Manager` `Log::ClearBuffer`).
- **Matrix products (xgcore):** `EmMatrix operator*(const EmMatrix& a, const
  EmMatrix& b) { EmMatrix r = a; return *MultiplyMatrix(&r, &b); }` gives the
  interleaved `load, load, store` row copies. Copying `*MultiplyMatrix(&t, &b)`
  into a named local or taking `a` by value gives `load, store` pairs.
- An in-place math helper can need to be a member (`EmQuat& operator*=(const
  EmQuat&)`) instead of `EmQuat* Multiply(EmQuat*, const EmQuat*)`: with the same
  expressions cl loads the operands in a different order when the destination is
  `this`. Try this when the size is right and only load order and registers
  differ. See `Eva/TransformMath.cpp`.
- **Stack slot shared by two matrices:** put the second one in its own inline
  helper (`setVsMatrix(device, reg, m)` with a local transposed copy).
- **`1 << i` in a loop** becomes an induction variable updated with `rol r, 1`;
  `_rotl(1, i)` does not.
- **List release loops:** `p = cur; cur = cur->next; delete p;` and `next =
  cur->next; delete cur; cur = next;` compile differently. Try both.
- **Range factors under `/fp:fast`:** repeated `1.0f / range` expressions with
  locals for near and far give the original `mulss` operand order; a named
  reciprocal does not.
- **`unsigned int` loop counters:** a constant-count loop that indexes a table
  and a member array can count down in the original. Try an unsigned counter
  before rewriting the loop.
- **A helper with an early return can change the registers of its callers.** The
  arguments of the cutscene commands come from `GetInt(texts, args, count, index)`.
  Written as `if (index >= count) return 0; ... return value != nullptr ? *value : 0;`
  it gave the registers of retail in 19 commands; with nested `if`s and one
  `return 0` at the end only the registers differed (`Demo/Command`, #2194). When many
  callers of one helper differ in nothing but registers, look at the helper.

- **A record copied with `memcpy` instead of an assignment.** Retail stores a
  constant into the target first and the vectors of the record after it, ours
  stores the constant last: `memcpy(target + 1, &record, sizeof(record))` keeps
  the order, `*reinterpret_cast<T*>(target + 1) = record` does not. Both give
  the same instructions and the same size otherwise. In a helper that many
  functions share, this decides all of them (`XG/HavokWorld`, eight commands).

- **A value that retail loads after a null test although it is an argument.** An
  expanded helper `Has(int index)` gets its index loaded before its first test. When
  retail loads it after the test, the helper takes the record and reads the member
  itself: `if (m_textures == nullptr) return false; const int index = draw.m_index;`
  (`Demo/CutTexture`, both callers).

## Inheritance, Alignment & Cross-DLL Imports

- **Imported `XG::Singleton<T>` from `render_pass_x64`:**
  Declare `extern template class RENDERPASS_API Singleton<Game::Common::Scene>;`
  (or `GameRenderPass`) so `GetInstancePtr()` emits the exact `__imp_?instance@?1??Instance@...`
  data relocation.
- **Base class tail-call destructors:**
  When a derived destructor writes an intermediate base's vtable and tail-calls
  a grandparent destructor (`mov [rdi], Base1_vtable; jmp ~Base0`), split `Base0`
  (out-of-line `virtual ~Base0()`) from `Base1 : public Base0` (inline `~Base1() {}`).
- **Base destructor called from every derived destructor:**
  When retail calls the base destructor out of line but expands it in the base's
  own deleting destructor, declare it in the header and define it `inline` in the
  base's `.cpp` next to the code that emits the vtable (seen in `Menu::Load`).
- **16-byte aligned `EmMatrix` in a derived struct:**
  Split vptr + scalars before `+0x20` into a base struct so `alignof(EmMatrix) == 16`
  does not shift `+0x08` fields to `+0x10`. Copy identity matrices via a cached
  `const EmMatrix& id = EmMathConst::mIdentity; dst.Row(0..3) = id.Row(0..3);`
  to match `movaps` + `movdqa` (seen in `VfxManager`).
- **Include order with `<windows.h>` / DirectX headers:**
  Include `Game/Menu/*.h` and `Job/Helper.h` before `Eva/EmCanvas.h` (or any
  header pulling in `<d3d11.h>` / `<windows.h>`), because `<objbase.h>` defines
  `#define interface struct`.
- **Rotation matrix helpers:**
  Element stores followed by chained constants (`m._22 = m._44 = 1.0f;
  m._12 = m._14 = ... = 0.0f;`) give scalar/qword immediate stores. An aggregate
  initializer loads `__xmm@` constants instead (`GE/DrawUtil` MakeSphereRotation).

## Battle packet payloads (`DBXV2`)

Seen in `NeSystemUlt` (#975) and `NeSystemTag` (#976); payloads are 12 bytes.

- **Head stores before the clearing `memset`:** a payload constructor can write
  head fields, clear the whole payload and then write the type and session. The
  early stores are dead but leave traces in array constructors: a byte store at
  `+3` in the first element, an eight-byte zero store at `+4`, or a loop that is
  unrolled in part (for example 2 x 16) because its body was larger.
- **Array of a wrapper struct:** `struct Entry { Payload data; }; Entry a[14];`
  keeps the eight-byte store at `+4` from the second element on. An array of bare
  payloads has only an eight-byte and a four-byte store per element.
- **`/GS` cookie with a constructor:** writing the tail of the payload out as a
  byte array (`unsigned char m_unknown09[3];`) gives a local payload the cookie.
  Try this before replacing the constructor with a member function.
- **`/GS` cookie, arrays in an anonymous union:** a local struct with a constructor
  whose arrays lie in an anonymous union or struct gets no cookie; with the same
  arrays as direct members it does (`InputMgr::PadConfig`, #2273).
- **Two rows of seven:** a loop over the 14 battle slots that runs twice over
  seven unrolled elements is a nested loop over a `[2][7]` array.
- **Loads hoisted above a branch:** an inline helper that takes the value by const
  reference (`Wrap(const unsigned int& index)`) keeps the load in each branch.

## Sprite animation value storage (`xgcore` / `DBXV2`)

`EMS_VALUE` is an inferred name for the 32-byte translation/motion key and
primary query record reviewed in #953. Its translation, motion and material members are views of the
known prefixes. Keep the full record when calling an opaque action query: the
translation/motion step and default paths copy 32 bytes even when the consumer
only reads three or five floats. The translation output must be 16-byte aligned.

Evidence is the confirmed action table `0x18034ebe0`: slots 50/54
(`0x180075930` / `0x1800763d0`) index keys with a 32-byte stride and copy both
16-byte pieces in step mode. Linear translation interpolation writes the first
vector; its cubic helper `0x180078b40` writes xyz and w=1. Slots 51/55
(`0x180075be0` / `0x180076680`) use the same key/copy extent and interpolate five
motion floats. These observations establish the common storage contract;
remaining bytes and the complete action interface still need separate review.
They do not establish a larger nominal `EMS_TRANS` or `EMS_MOTION` declaration.
Material queries can also have a separate optional output; its format and the
complete material-key layout are outside this shared primary-record view.

For the translation argument constructed by the Sprite renderer (#948), the
observed storage can be expressed with the shared value view:

```cpp
Eva::EMS_VALUE value;
value.vectors[0].Set(x, y, z, 1.0f);
value.vectors[1].Set(0.0f, 0.0f, 0.0f, 0.0f);
accum->SetTrans(&value.trans);
```

For query output, pass `&value` to the reviewed slot and then read the needed
prefix or `vectors[0]`. A standalone `EmVector` is only 16 bytes. Matching a
consumer's instructions does not prove that its temporary has enough storage
for an external query's complete write.

## Objects carved out of one allocation (v140, xgcore)

The `Eva` model classes size an allocation with `CalcHeapSize` and lay it out in
the constructor. `include/xgcore/Eva/EmPlacement.h` has the shared helpers. What
made these functions exact (#987):

- Declare the destructors `throw()`. With the implicit `noexcept`, cl 19.00 adds
  a terminate frame to a destructor that calls unknown functions, and to every
  function that expands it. `throw()` adds none. Use it only where retail shows
  no frame and the destructor is seen expanded or called that way.
- Construct with a placement form that has no matching `operator delete`. The
  standard form leaves cleanup state in the caller.
- Accumulate the size in a small class object instead of a local variable. This
  changes the register order, not the arithmetic.
- An inline helper evaluated twice (a test, then its use) loads its pointers
  before the branch. Storing the result first does not.

## Testing a noexcept question with the exception data (v140, xgcore)

A function with a C++ exception handler carries a flags word that says whether
it was compiled as noexcept, so it can test an exception declaration without
looking at the code (#2053, #2072):

1. Find the function in `.pdata` and follow it to its unwind info. The upper
   five bits of the first byte are the handler flags. If they are 0, there is
   no handler and the test says nothing.
2. After the unwind codes (rounded up to an even count) come the handler and
   the address of its `FuncInfo`, which starts with the magic `0x19930522`.
   The last field, at offset 36, is `EHFlags`.
3. Bit 4 (`FI_EHNOEXCEPT_FLAG` in `ehdata.h`) marks a noexcept function. A
   destructor without an exception declaration has 5, one with
   `noexcept(false)` has 1. Read our object the same way (`$cppxdata$` symbol).

- 5 in retail refutes `noexcept(false)`. `~ColorFadeNode` was such a case,
  although the declaration raised two partial scores.
- A deleting destructor that expands the destructor answers for it.
- No handler does not prove `noexcept(false)`. `throw()` gives none either, and
  retail has none in `~EmSpriteContext`, which calls the same function as the
  flagged deleting destructor of `EmTraceSamplers`. Record such a declaration
  as a guess.

## Freed strings and nodes: `std::_Deallocate` (v140, xgcore, #193, #870, #2735, #2736)

The game has one `std::_Deallocate(pointer, count, size)` at 0x180011560 and calls it 372
times. Our instance has the same instructions, apart from the heap receiver that link-time
code generation drops (#267). Its call of the heap lies in a noexcept region (`operator
delete`), so nothing leaves it.

- **The game knows that the call does not throw.** A nop after the call follows only in
  functions that are noexcept themselves (37 calls, function info flags 5) and where the
  exception state changes right after it (9 calls). The 174 other calls in functions with
  cleanup have none, and functions whose only cleanup is that string have no frame at all.
  Plain cl takes the call as one that may throw: it changes the state, so it adds the nop,
  and it keeps the frame. That the instance stands earlier in the object does not help.
- **Link-time code generation is the reason.** Eight units compiled as one probe with `/GL`
  and linked with `/LTCG` follow the rule of the game at all 86 calls, and seven partial
  functions of ours that free a string came out equal without a change of their source (#2735;
  instructions compared, not the names of the targets).
  So nops and frames of this kind are no sign of wrong source. Do not try further spellings, and do not declare anything noexcept for it.
- **`XG/Heap.h` keeps the call.** With its inline `operator delete`, most frees of a string
  stay calls; without it cl expands them. For nodes of a constant size it depends on the
  place: one `list::erase(it)` in a function without cleanup keeps the call
  (`GestureManager::Release` became exact). `clear()`, `erase` in a loop
  (`Scheduler::CleanupSection`) and `erase` under a lock (`RemoveEngine`, `RemoveEffect`)
  are expanded down to the heap call. `inline_level = 1`
  gives the same code as 2 here. Check the exact functions of the unit after adding the
  include: in `Eva/IEmFileSystem` it costs two getters.

## Repeated guards before a run of calls (DBXV2 quest categories)

The quest categories that scale casts by level (`QuestStoryCategory`,
`QuestPlayerRaidCategory`, `QuestHighLevelCategory`, #1081, #1084) set eight
stat rates, and retail tests `rate >= 0` again before some of the calls but
not others. Grouping the calls under one guard per rate, or putting the
guards in inline helpers, makes cl 19.16 merge them differently. Writing a
separate `if (rate >= 0.0f)` directly before each setter call reproduces
retail's grouping exactly: the compiler then merges the same neighbours.

A field read into a local before a virtual call (`int team = battle->m_team;
if (team != cast->GetTeam())`) keeps the load ahead of the call, as retail
does; written inline in the comparison, the load moves after the call.

## Missing callers in an `/Ob2` unit (DBXV2 text)

In the merged text unit (#1357), cl 19.16 expanded `ReleaseSlot` when its only
source call site was the `TextDraw` destructor. Adding the second reviewed
caller, slot configuration, kept that call out of line and matched both the
destructor and deleting wrapper without changing flags or inline keywords.
This is an observation from this unit, not a general compiler rule: an oversized
caller can indicate missing call sites elsewhere in the compilation group.
Implement the other reviewed callers before experimenting with inline keywords.

## Vectors and exits in the fighter states (DBXV2 `MobShareState*`)

Found while finishing the state units (#1429 to #1444), all with cl 19.16:

- A zero vector stored with `movdqa` was filled component by component and
  then copied (`EmVector zero; zero.x = 0.0f; ... out = zero;`). For fields without
  16-byte alignment (`movups`, and `movdqa` where the address happens to be aligned)
  the local is a plain `Vector4` (`Game/SystemTables`, #2944, exact). Assigning
  `EmVector(0, 0, 0, 0)` stores with `movaps`. This was the only difference in
  every user of the 0x80-byte battle vfx parameter block.
- Two vectors loaded first and stored to stack temporaries afterwards, with
  their addresses passed on, are by-value `EmVector` arguments.
- Several exits that each tail-call the same function are separate
  `if (a) return f(); if (b) return f();`. A combined `a || b` shares one call.
- A direction that retail reads back from a second stack copy is written
  `EmVector delta = Sub(a, b); EmVector dir = delta;`.
- `cond ? f(1) : f(2)` and `f(cond ? 1 : 2)` differ: with two immediate
  arguments loaded on separate paths, write the two calls out.
- A value that retail finishes computing before the next call, where cl delays
  part of the work, is often read through a `const T&` (`const int& action =
  bacId;`) or an inline helper with a reference parameter. The same helper
  turns load, change, store into one memory instruction.
- `x == a || x == b || ...` inside an inline bool helper becomes a single bit
  test. Written in the `if` itself or as a `switch`, cl splits it.
- An inline `bool Both(p, q)` loads both pointers before testing either.
- **An int flag from an inline helper stays an int.** `mov ecx, 0; sete cl; test ecx, ecx`
  or `mov edi, 1; test edi, edi` is a helper that returns `int`, stored into a
  second variable that also has a value on the other path (`MobShareStateSkill::OnEnter`).
- **`x <= 0` on an unsigned counter** compares like `x == 0` but keeps the
  compiler from assuming that `x` is 0 inside the branch: `add ax, 1; jne; inc ax`
  (`MobShareStateSkill::AssignSkillSeqId`).
- **`subps` followed by a `movdqa` store** is `_mm_store_ps` into a temporary
  `EmVector` that is then copied, not an assignment to the `__m128` member.
- **Tuning thresholds are `extern const float`** (`MobStateTuning.h`), read again
  at each use. A literal is pooled in a register instead.
- Under-the-ceiling code (#1483 to #1485): scale vectors with
  `Scale(float s, EmVector v)` taking the vector by value and storing the result
  with `_mm_store_ps(&r.x, ...)`; `_mm_mul_ps` on members directly lets cl fold
  the loads differently.
- Two vectors edited and stored back: set both `y` components first, then store
  both. Store, edit, store swaps the registers.
- A length computed from `float x = v.x; float y = v.y; float z = v.z;` locals
  in the function body differs from the same expression in an inline helper.
- `float ticks = 1.0f / rate * 60.0f;` used as `ticks * 2.0f` in two branches:
  cl folds one branch to `* 120.0f` and keeps an `addss` in the other.

## Small loops and limits in the battle display (DBXV2 `HudSub_*`)

Found in the members of `HudCockpit` (#1936, #1954, #1960), all with cl 19.16.
Each point names one unit as evidence:

- **`for (int i = 0; i < sizeof(a) / sizeof(a[0]); ++i)`**, a signed index and an
  unsigned count, keeps a copy loop: cl unrolls it by eight with a 32-bit counter
  and closes it with `jb`. With an unsigned index cl expands the loop completely
  (`HudSub_22::GetRange`, exact). Short loops too: with 10 values the test stays
  around a body unrolled ten times, although it runs once
  (`Menu/CharaBg::UpdateFigure`, #2038, exact).
- **An `unsigned char` counter** keeps a small loop that clears arrays at one
  element per step. With an `int` counter cl unrolls it completely into larger
  stores (constructor of `HudSub_07`, exact).
- **`x <= limit ? x : limit` gives `cmovg`**, `x < limit ? x : limit` gives
  `cmovge`. The values are the same, so the instruction shows which comparison
  the source has (`HudSub_02::Update`, exact).
- **`i >= first && i <= last`** becomes one subtraction, an unsigned compare and
  `ja`. With `i < end` the compare uses the count instead of the last index
  (`HudSub_02::Draw`; the range test is as in retail, but the function is still
  partial because two registers are exchanged).
- **A scaled vector that is added to a point**: `Scale(EmVector v, float s)` with
  the vector by value, `_mm_set1_ps(s)` as the first factor, `_mm_load_ps(&v.x)`
  as the second and `_mm_store_ps` into the result. The product then lands in the
  register of the scale and the vector keeps its own. The addition starts with a
  copy of the point (`EmVector r = a; r.v = _mm_add_ps(r.v, b.v);`). Eight other
  forms gave the registers exchanged (`AIBehaviorMove::DashAndAttack`, exact).
- **`if`/`else` with an assignment of one of two table addresses** loads the
  address of the `if` side first; the conditional operator loads them in the
  other order (`MobAction::GetActionTableId`, exact).
- **A matrix row that is loaded after the stores before it**: read it with
  `_mm_loadu_ps(matrix->m[3])`. A copy of the `__m128` member lets cl move the
  load up, between the instructions of the previous vector
  (`MapNode::MoveBodies`, exact). In the same function a quotient stored with
  `_mm_store_ps` into a new `EmVector` that is returned gives `movdqa`; an
  assignment to its `__m128` gives `movaps`. This is not a general rule for
  matrix products: there `_mm_loadu_ps` lowered several partial functions.
- **Virtual calls through a member**: `m_window->GetId(name)` on a class with
  virtual methods copies the pointer once more (`mov rax, [member]`, `mov rcx, rax`,
  `mov r8, [rax]`) than a call through a hand-written function table or a local
  pointer. If only these few instructions differ, declare the interface and write
  each call through the member (`Menu/Logo::StateNotice`, #2032, and
  `Chat/LogWindow::sub_1402a5670`, #2043, both exact).
- **A matrix product that multiplies a copy of the right row**: when retail
  copies a row of the right matrix, multiplies the copy by the repeated factor
  and adds into it, name all four products and add into them:
  `rz = _mm_add_ps(rz, rw); rx = _mm_add_ps(rx, ry); rx = _mm_add_ps(rx, rz);`
  with the row of the left matrix passed as an `EmVector` by value and
  `_mm_mul_ps(right, _mm_set1_ps(row.w))`. One nested expression schedules all
  products first. This gave the instructions of the product in
  `PhysVarChar::MakeBody` and `Chara::OnCreateAttachBody` (both still partial).
  When retail multiplies the repeated factor by the row instead, this form is
  the wrong one (`CharaAttachPhysics::AddBody` fell from 88% to 6%).

## Exits of expanded helpers in the battle AI (DBXV2 `AIBehavior*`, `BattleAI`)

All with cl 19.16 and `/Ob1`. The exits of a helper that cl expands can change
the registers and the frame of the whole caller, also far away from the helper.
When a caller differs from its first instructions on, look at its helpers first.

- **Return early in the helper** instead of collecting one result.
  `if (command == nullptr) return 0;` at the top of every helper made
  `AIBehaviorAttack::Update` exact. In `AIBehaviorFootwork::Press` the returns
  stand inside the branches; with one result variable `Update` had other
  registers for the fighter and the memory from the start.
- **An inner `switch` as an inline method** with its own returns gave the
  register of the outer switch in `AIBehaviorQuest::Update` (`Leave`, exact).
  This does not always help: the same step in `AIBehaviorMove::DashAndOrder`
  made it worse, and cl may call the method instead of expanding it.
- **`if (test) { result = 1; } else { result = 0; }`** gives a branch,
  `result = test;` gives `setcc`. `BattleAI::CheckRule` has both forms, so choose
  by what retail shows for each condition. The function is still partial.
- **A local variable that only shortens an expression can exchange the operands**
  of an addition elsewhere in the function. `AIBehaviorFootwork::Walk` became
  exact when it read `memory.m_owner` each time.
- **Compare the calls of a partial function with retail before setting
  `inline_level = 2`.** The setting made one small function of `BattleAI` exact,
  but let cl expand three helpers in `CheckRule` that retail calls. The small
  function has the statements of its helper written out, and the normal level fits
  the whole unit.

## The same stores in both arms of an `if` (DBXV2 fighter stats)

Found in `SpecParamSystem::SetupStats` (#2008, exact, 3188 bytes), where both arms
set the same 36 members:

- **Equal stores move behind the `if` only while their order agrees.** cl pairs
  the stores of both arms from the end and stops at the first one whose partner
  lies behind a pair it has already made. The stores before that stay in the
  arms, and equal expressions are no longer moved above the `if`. If a function
  is much shorter than retail although all values are right, look for two
  members that one arm sets in the other order: retail's last store inside the
  arms marks the place. Exchanging one pair changed the size from 2459 to 3188
  bytes.
- **A local `float[32]` lies above the other locals**, a struct of 32 floats does
  not. The stack place shows which of the two the source has.

## Order of large locals on the stack (`DBXV2`, MSVC v141)

Measured with small test functions (`/O2 /Ob1 /EHsc`), not yet checked against
a set of exact functions:

- **Not the declaration.** Declaration order, scope depth and the order of first
  use do not change the place. Within a group, the locals lie from the lowest
  address up by **falling references / size**. Every `lea` of the address and
  every direct load or store in the generated code counts once; loops and
  conditional blocks have no extra weight. A tie keeps the order of appearance.
- **Locals that share a slot count together:** their references are added up and
  divided by the size of the slot. Which locals share follows from the same
  ranking, so one reference more or less can change the partner.
- **Buffers form a second group above the others**, whatever their count. An
  array of numbers or characters makes its struct a buffer, also inside a member
  or a union. So does a struct whose scalars all have one type (five `int`), and
  a struct of one `__m128`. An array of pointers, or scalars of mixed types,
  does not. With `/GS` a buffer usually brings the security cookie with it.
- **An opaque `unsigned char m_unknown[N]` is therefore not neutral:** it moves
  the local up. If retail has such a struct among the plain locals, its members
  are of mixed types. Changing the stand-in shows this, but does not show what
  the members are.
- Open: a buffer struct with a pointer member that is read and passed to a call
  was placed below a `std::string` with more references. The cause is unknown.
- **A struct with a pointer member lies below a `std::wstring`, whatever the
  counts** (`LogView::sub_1402a2ad0`, #2089). The string has 14 references, the
  movie value two, and retail puts the value below. With `number` as a plain
  `double` ours put it above; with the real union (`double`, `const char*`,
  `const wchar_t*`) the function became exact. This is the open case above seen
  from the other side: reference counts alone predicted the wrong order here.
- **Two arrays that seem to lie in the wrong order can be one struct.**
  `LogWindowEx::sub_1402a5fe0` (#2093) has `int modes[4]` directly below
  `const wchar_t* labels[4]`. As separate arrays the pointers lie lower, whatever
  the counts; as members of one local struct the order is that of the members.
- Applied so far: `MapNode::PlaceBreakShape` moved closer to retail after its
  byte array became mixed members. The place of `MapBodyInfo` in
  `PhysVarChar::MakeBody` and `MapNode::CreatePhysics` (retail: above the other
  large locals) is not explained by these rules.

## Optional callbacks and choices (render_pass `PortraitManager`)

Found in #2082, cl 19.16 with `/Ob1`. Each step changed registers far away from it:

- **Try an optional callback in a small `inline` helper**
  (`if (p.draw) p.draw(p.draw_user, context);` with `p` as the parameter).
  Written in place, cl moved the load of the pointer above the stores before it
  and gave other registers to locals of the caller. `PortraitUnit::Render` and
  `renderFigureNormalForPortrait` became exact. Not every callback needs it: the
  two calls of `set_light` in `Render` match written in place. Test each helper
  alone, keep only those that an exact function needs, and mark them as a GUESS.
- **A choice between two values as a conditional expression into a new local**
  can keep the branch
  (`unsigned int source = color != INVALID ? color : unit.canvas;`). Assigning over
  the first value (`if (source == INVALID) source = target;`) gives `cmov`
  (`renderEdgeFilterForPortrait`, exact).
- **A gap in the frame that nothing reads** next to a local whose address goes
  to a callback: the local is larger than its declared type. In `Render` an
  `EmVector` was in truth an `EmMatrix`; the callbacks confirmed it.

## A local array that a loop passes to a call (DBXV2 `OggyBase::FlushSlots`)

- **The scope of the array decides whether cl combines reads of other memory.**
  With the array declared inside the loop, no address has left the function when
  a round starts, so cl keeps values from memory in registers across the stores
  into the array. With the array declared before the loop, the call of the
  previous round may have kept its address, and cl reads the other memory again
  after each store. If retail reads a member twice in a row with only a store
  into the argument array between, move the array out of the loop (#2058, 26% to
  exact).

## Small differences that come from hand-written helpers (DBXV2 `System/SaveIcon`)

Five functions became exact (#2062) when the source was written plainly:

- **The slot of a saved register differs, nothing else.** Look for a local whose
  address goes into a call, such as the argument of `std::list::remove`. If retail
  has it in the home slot of the first parameter and ours in that of the
  parameter itself, the source copies the parameter: `HandlePrefix* handle = job;`.
- **Two branches that end in the same setter.** Write the call in each branch.
  cl merges the common end itself; filling locals and calling once after the `if`
  builds a member pointer before the test. The same with a constant argument:
  `f(p, near ? 1 : 4)` gives `cmov`, two calls in `if`/`else` give a branch
  around the second `mov` and one call (`Common/Chara::vf108`, #2098, exact).
- **A byte loop against a literal** (`inc rdx; cmp cl, [r10+rdx-1]; cmp rdx, 7`)
  is `std::strcmp(text, "Opened") == 0`, not a loop of the source.
- **A member pointer that is built before another argument is computed:** put the
  call that computes it into the argument list, not into a local before it.
- **A test that retail repeats although its result is known** (after an inline
  helper returned null, or on the next round of a loop): read a member into a
  local before the test. That raised `Common/Chara::RegisterModels` from 57% to
  81%; it is not a rule yet.
- **`shufps 0xd2`, `movss`, `shufps 0xc9`** is how cl writes one float into the
  third element of a vector that lives in a register: `m.m[0][2] = -s;`. Do not
  write the shuffles. If retail keeps a dead `movdqa` of a row, the rows were
  copied as `EmVector` (`out.Row(0) = identity.Row(0)`) (`Common/Chara`, #2098:
  `CalcPelvisOffset` from 1% to 72%).
- **Three floats whose addresses go to one call** lie in the home slots of the
  parameters when they are separate locals. If retail has them next to each other
  in the frame, they are the members of one vector (same unit).
- **The order of the stores of index and count** in front of a loop whose values
  live on the stack: `for (size_t i = 0, n = x->count; i < n; ++i)` stores the
  index first, a count declared before the loop is stored first
  (`SkeletonWalk::WalkAll`, #2115: from 97% to exact in two units).
- **A pointer that walks up beside a counter that runs down** came from an index
  loop that reads the element twice, once for the null test and once for the
  local (`CharaResourceBase::AddColorFade`, #2115). With a single read cl keeps the index.

## Locals in blocks, rectangles and colors (DBXV2 `Message/TextDrawMulti`)

- **Two large locals in separate blocks share a slot, and then dead stores
  stay.** `DrawTextCanvasDecal` copies a whole `ScreenInfo`, reads four words
  of it, and later builds a matrix in the same stack slot. With both locals at
  function level cl drops the unread part of the copy and the frame grows by
  the size of the matrix. One block is not enough: the copy and the matrix each
  need their own.
- **`unpcklps` for a rectangle** is `__m128 rect = _mm_set_ps(bottom, right, top, left)`.
  A `Vector4` initializer stores four floats and brings a stack cookie.
  `_mm_setr_ps` gives the same instructions but evaluates the other way round.
- **A color written by bytes** (`mov word [c+1]`, `mov byte [c]`, `mov byte [c+3]`)
  is a small function that stores red, green, blue and alpha one by one. The
  local may lie in the home slot of a dead parameter.
- **`delete[] buffer`** calls the inline, non-throwing `operator delete`, which
  adds an unwind state whose action is `std::terminate` and a `nop` after
  `HeapFree`. A guard object or a plain `HeapFree` has neither.
- **`shl`/`test`/`not` against `bt`/`btr`/`bts`:** a local for the mask gives the
  first group, the mask written in the expression gives the second.
- **A helper that is called in one place and expanded with constants in
  another** hides as a long function with impossible branches removed
  (`ReleaseSlot` = `ConfigureEntryCache(kind, slot, 0, 0, 0)` + `FreeSlot`).
- **Tail padding:** a copy of a class leaves out padding. A copy that skips the
  last word shows that the word is no member (`TextParam`, +0x44).

## Null tests, limits and maxima (DBXV2 `Vfx/ObjectContainer`, `Vfx/ParticleContainer`)

- **A null value that is tested twice.** Retail has `test p; je L; p = p->member; L: test p; je`,
  while cl jumps past the second test in our build. The ternary calls an inline getter there:
  `player != nullptr ? player->GetStage() : nullptr`. With `player->m_stage` in its
  place cl skips the second test (`ObjectContainer::JobDraw`, #2166).
- **`count > 0` instead of `count != 0`** for an unsigned count in front of
  `for (unsigned int i = 0; i < count; ++i)`: only the first removes the second
  test before the loop (`ObjectContainer::ObjectContainer`, #2166).
- **`maxss` followed by `comiss`, `ja`, `movaps`** is the largest of three from a
  nested macro, `MAX(MAX(x, y), z)`. The macro writes the inner maximum twice, an
  inline function does not (`ParticleContainer::vf00`, #2167).
- **`mov eax, [p + 0x88]; cmp eax, [other]`** instead of the load of the other
  side first: the member is read by an inline getter, `p->GetId() == other->id`
  (`ParticleContainer::vf00`, #2167).

## Where a load stands, and other signs in a frame (DBXV2 `Vfx/Manager`, `Vfx/ResourceContainer`)

- **A member that is read before a `switch`, though only some cases use it.** cl moves
  the load of a local with a single use down to that use. In `Manager::ResolveId`
  `case 1: case 11: id = current; break;` moves the load into the case. With the
  assignment written out for each case the local has two uses, the load stays where the
  local is declared, and cl still merges the two cases (`Manager::Func963B00` and
  `Func963B70`, #2216, exact). The declaration has to stand where the game loads it.
  A search through the open partials outside Battle, Quest and Camera found no other
  function with this cause.
- **The size of a local buffer** can be read from its place. An array of 16 bytes or
  more is aligned to 16. In `ResourceContainer::BuildPath` (#2202, exact) a buffer that
  shares its place with a `std::string` is 0x10 bytes long; 8, 12, 0x20 and 0x28 bytes
  each gave another place or another frame. The size came from a second caller of the
  same function.
- **`std::string` through `<vector>` or through `<string>`.** Without the direct
  `#include <string>` cl expands a constructor from a pointer that it calls with it
  (`Vfx/VfxUtil`, `FindOwnerBone`, #2195, partial for another reason). In
  `Vfx/ResourceContainer` and `XG/MapSoundSource` the include changes nothing.
- **A deleting destructor that tests bit 1 of its argument** (`test dl, 2`) and calls
  the array helper is the vector deleting destructor. cl emits it only in a file that
  makes an array of the class (0x140266d60 of `XG/MapSoundSource`, #2230).
- **The bits that mark live temporaries are numbered in source order** (`or edi, 1`,
  `or edi, 2` around string expressions). If a branch whose code comes last has the lowest
  bit, it comes first in the source: turn the condition round (`AddAttachmentAction`,
  #2243).

## A string that is set from an offset or to "" (DBXV2 `XG/MapCollision`)

- When the game loads the address of the string **before** it tests the offset
  (`lea rcx,[string]; test eax,eax; lea rdx,[base+rax]; jne; lea rdx,""; call operator=`),
  the source has an assignment in each branch:
  `if (data->name) m_name = data->GetName(); else m_name = "";`. With a conditional
  expression (`m_name = data->name ? ... : ""`), also inside a getter or a setter, the
  `lea rcx` comes after the branch (`MapCollisionFile::Load`, #2246, exact).
- **A destructor that is called in one file and expanded in its own.** Without `inline`
  and with `inline_level = 2` cl emits the function and still expands it in the other
  functions (`~MapCollisionFile`, #2246, exact).
- **A deleting destructor that expands a destructor the game also has on its own** needs the
  same setting: at the default level cl calls the destructor there, with `inline_level = 2`
  it gives both forms (`DArtSearchSystem`, #2573, exact). Compare the whole unit at both
  levels; the setting can expand other helpers that the game calls.

## Counters, tables and prefixes (DBXV2 `XG/MapMotion`, #2253)

- **A 64-bit counter and limit in the game do not mean `__int64` in the source.** cl
  widens `int num; for (int i = 0; i < num; ++i)` itself when `i` indexes a table. With
  `__int64` written out the registers of the whole function moved (`BindNodes`, 27 to
  77% by this change alone).
- **A value loaded through a register into the same register**
  (`movzx ecx,[rax+6]; mov ecx,[rcx+rax]; movzx eax,[rcx+rax+8]`) came from a getter
  with an optional table: `if (!table) table = At(base, base->table_offset); return
  At(base, table[index]);`, called with `nullptr`. Without the parameter cl takes a new
  register (`GetKind`, `ApplyMaterial`, exact).
- **The branch with the assignment first.** `if (!*p) p = name; else ++p;` gave the
  exact code of a name without its prefix; `*p ? p + 1 : name` gives a `cmov` or the
  branches the other way round (`BindNodes`, both forms exact).

## Matrices, bit sets and STL helpers (DBXV2 `XG/MapObject`, #2281)

- **A whole matrix copy, then the row.** `m_matrix = m_local; m_matrix.Row(3) = position;`
  gives `movaps` loads and a `movdqa` store for the last row. One access through `r[]` or
  `__m128` anywhere in the function turns all copies into `movups` (`SetPosition`, exact).
- **A product helper that takes its first matrix by value** keeps the matrix built just
  before in registers (`SetMatrix`, 4 to 97% by this change alone).
- **Which STL helpers are expanded.** When the game calls `_Assign_range` or
  `_Destroy_range` and cl expands them, declare exactly that instantiation as
  `extern template` in the .cpp. The other way round, an `extern template` for
  `basic_string::assign(const char*)` also stops the expansion of the constructor from a
  literal (`Clone`, `UpdateView` and the two name tests, exact).
- **The order of the additions at the end of a loop** is the order of the steps in the
  source. If a record pointer is added before the element pointer, both are variables that
  move: `++i, ++nodes, ++parts` (`Clone`); `++bounds, ++i` puts the pointer first
  (`UpdateView`).
- **A body looked up by value**: `HasBody(MapBodyId body)` in place of a reference, when
  the id is loaded once before the index is masked (`ReleasePhysics`, exact).

## Default values that are statics of the file (DBXV2 `Quest/Event/ChangeFade`, #2359)

- **A global that is loaded before the vtable store of a constructor** is a `static` of the
  same file: cl knows that no store through a pointer reaches it and moves the load up.
  With `extern float` the load stays behind the stores. Check who writes the address: here
  one small function near the start of the code section did, the start-up initialiser of
  `static float s_fadeOutTime = SecondsToFrames(2.0f);`. It then belongs to the unit
  (`??__Es_fadeOutTime@...`) and matches with it (`ChangeFade`, `ChangeRecovery`: the
  constructors 53 to 100%, four initialisers exact).
- **`lea rcx, [obj+off]` before the branch of `id == ... && obj.IsDone()`**: name the
  member object first and compare the id through it:
  `Motion& motion = chara->m_motion; if (motion.m_id == id && motion.IsDone())`
  (`ChangeFade::vf11`, `ChangeGate::vf05` and `vf11`, exact).

## A vector turned by a matrix: which product comes first (DBXV2 `AIBehaviorQuest`, #2370)

- cl orders the sums of `_mm_add_ps` by the weight of their terms, whatever the source says:
  the y component needs one more shuffle than x, so the y product is computed first and is
  the target of the first `addps`. Swapping the terms, `+=` steps, a reference result or
  named products change nothing.
- **If the game has the x product first**, copy the row before scaling it. The copy is a
  statement of its own and keeps its place:

  ```cpp
  inline EmVector Scale(const EmVector& row, float scale) {
      EmVector r = row;
      r.v = _mm_mul_ps(r.v, _mm_set1_ps(scale));
      return r;
  }
  inline EmVector Turn(EmVector v, const EmMatrix& m) {  // v by value
      return Add(Add(Scale(m.Row(0), v.x), Scale(m.Row(1), v.y)), Scale(m.Row(2), v.z));
  }
  ```

  The rotation of `EmMathConst::vZ` in `GoToGate` matches with it. Not solved: the origin
  that is loaded last and is the target of the final `addps`.
- It does not fit functions where each component is shuffled on its own copy of the
  register (`shufps xmm0, xmm0, 55h`; `ILobbyChara::GetForward`, `Mob::GetDir`).

## Called and expanded, late loads and late stores (#2571 to #2643)

- **A body that the game calls in one place and has in place in another** is a plain `inline`
  function that holds the body itself, at the default level: cl decides at each use. No
  second function that is only called, and no `__forceinline`. `GetLayer` of `Lobby/CMap`
  (#2582) is exact on its own and in place in others. If one file only calls it and another
  expands it, define it `inline` in the .cpp that expands it and only declare it in the
  header (`MapNode::RemoveUnbroken`, called in `XG/MapEvent::RemoveNodeAction`, #2638, exact).
- **Several bits of one member.** `(m_flags & A) && (m_flags & B)` becomes one test of the
  combined mask (`and` with `A | B`, then `cmp`). When the game tests bit by bit, the source
  has an early return for each (`Common/DemoLauncher`: `IsReturned` has the first form,
  `IsActive` the second, #2571, both exact).
- **A global that is loaded after the empty string was set up.** `std::string path(s_names[0])`
  loads the pointer first. With an inline getter as the argument, `path(GetFilePart(0))`, the
  load comes after the size and the capacity are stored (`Demo/Player::RequestFile`, #2631,
  exact). An empty string with an assignment has the same order but lacks a `nop`. The getter
  is a guess; the game shows only the order.
- **One store of an expanded constructor stands later than the others.** Two causes. The
  caller sets the member again to the same value: cl drops the first store and keeps the
  later one (`play.id = 0;` after the constructor, `LobbyCharaAction` 0x140492ff0, #2626,
  exact). Or the constructor sets the member in its body, behind members that come later in
  the class (`Common::ShadowParam`; the constructor of `Demo/SceneParam`, #2629, and
  `Menu/Main::UpdateScene`, #2630, are exact with it). The constructor of `SceneParam` shows
  the order of the source, because cl does not move the stores there.
- **A row of a table chosen by an index with a limit.** `const unsigned int id = m_ride_id;
  ... table[id <= LAST ? id : 0]` gives `mov`, `cmp`, `cmovbe` into a second register without
  a sign extension (`Lobby/CharaRide::UpdateGroundEffect`, #2615, exact). It goes by place:
  the same form in the shared getter of that unit broke 17 exact functions.
- **Retail has no security cookie, ours has one (xgcore, v140).** The local is not an array. A class
  of named members with a constructor (`struct EmCorners { EmCorners() {} EmVector upper_left, ...; }`)
  that is handed on by the address of its first member gets no cookie; a plain array does, and so does
  a class with an array inside, even with a constructor. Seven `SetVertices` of `Eva/EmParticleDraw`
  are exact with it (#2823). If retail has the cookie and the layout differs, one of two arrays may be
  such a class: arrays lie next to the cookie.
- **One vtable load in front of a branch, two in retail (xgcore, v140).** When both arms of a test make a
  virtual call on the same object, cl loads the vtable once before the branch. If retail loads it in
  each arm, one arm belongs to an inline helper that returns null on failure, and the caller tests its
  result (`Eva/IEmSpriteAction::Instantiate`, #2833, exact).
- **A nop behind the call in the constructor of a guard (xgcore, v140).** If retail has none, the guard
  only unlocks, and the lock is a statement after it (`EmTexture::Release`,
  `EmTextureContainer::Release`, #2826, exact).
- **An unused home slot next to an interlocked operation (xgcore, v140).** When retail saves
  `rbx` or `rsi` 8 bytes higher than ours and the rest is the same, keep the result in a named
  local: `long count = _InterlockedDecrement(&ref); if (count == 0) ...`. cl reserves a home slot
  for it and still writes `lock xadd` and `cmp eax, 1`. `_InterlockedExchangeAdd(&ref, -1) == 1`
  or the decrement without a local give the same instructions without the slot. The same goes for
  `_InterlockedCompareExchange` (`EmLockFreeSync::Lock`, exact; also 20 functions of
  `GE/CommandsDX11` and `GE/ShaderCommandsDX11`). Not tested with v141.
- **Callers that never set `rcx` (xgcore): the linker dropped the receiver.** When a helper takes its
  first real argument in `rdx` and no caller sets `rcx`, it is a member whose unused `this` was
  dropped by link-time code generation. A static member or a free function would take that argument
  in `rcx`. No source form without `/GL` is known that leaves the receiver out: cl 19.00 passes it
  for a member, a static function and a class in an unnamed namespace alike. So keep the member and
  leave the callers partial. To check, look at bodies that are already exact: `remapCapabilities`
  (0x1800e15f0) and `addStickButtons` (0x1800daf20) read `rdx` and never `rcx`.
- **A member that is raised or stored before the next member is read, behind a helper (xgcore).** In
  `m_cursor += 4; ++m_count; m_size = m_cursor - m_buffer;` cl reads the cursor again before it
  raises the count, as retail does, if the lines before stand in the function itself. When a
  `__forceinline` helper with a reference parameter does the write and moves the cursor, the count
  comes first. All three `Capture` functions of `Afx/InputCodecExtended` are exact without the
  helper (#2768). The same goes for an old value that retail reads before the new one: an inline
  setter reads its argument first (`Eva/EmMaterial::copyMaterialParam`, #2774).
- **A 64-bit position split into two halves (xgcore).** `LARGE_INTEGER position; position.QuadPart =
  m_position;` with `LowPart` and `HighPart` gives other registers in the whole function than a cast
  and a shift (`EmFileHandleWin::Read`, #2777, exact).
- **The home slots name the parameter to copy (v141).** When only the home slots of the saved registers
  or of small locals differ, copy a parameter (or `this`) into a local at the top of the function and
  use the local: `MapPhysicsWorld* world = physics;` (`XG/SecondaryConstraint::OnCreate`, #2766, exact).
  If a local of the game lies in the home slot of a parameter and ours does not, that is the parameter
  to copy: `count` in `DynToon/DynToonBlock::EstimateVertexDataSize` (#2922, exact), `this` in
  `Game/Lobby/CMap::DrawObjectListJob` (#2932, exact; a copy of its other parameter changed
  nothing). It does not always work: `Game/Demo/CutTexture::Add` (#2933) and
  `XG/SecondaryBody::MoveToBoneMatrix` (#2762) keep their difference.
- **Retail reads all vectors before it stores anything else (v141).** Pass each vector by value through
  an inline helper: `static inline __m128 LoadRow(MapVector4 v) { return
  _mm_loadu_ps(reinterpret_cast<const float*>(&v)); }`. The copy for the parameter is the early read
  (`XG/HavokWorld::QueueTransform`, #2828, exact). It did not help where the vectors are
  constants (`Game/Common/SceneShaderParamRecord::Clear`, #2885).
- **Two equal blocks whose stores stand in a different order (v141).** That is a loop of two rounds
  that cl unrolled, not two statements: `for (int i = 0; i < 2; ++i) { if (m_motions[i])
  m_channels[i].Restart(); }` (`XG/MapObjectModel::Restart`, #2834, exact).
- **`movaps` in retail and `movups` in ours, or the other way round (v141).** One access to a `__m128`
  anywhere in the function decides how all vector copies in it are written. If ours has `movups` too
  many, look for the only intrinsic and copy the struct there instead: `params[i] =
  reinterpret_cast<const Vector4&>(diffuse)` in place of `_mm_storeu_ps(&params[i].x, diffuse.v)`
  (`DynToon/DynToonLightInterface::ApplyShaderConstants`, #2864, exact).
- **`_mm_store_ps` and `_mm_storeu_ps` are different stores to cl (v141), even where both give `movups`.**
  Through a pointer to an aligned member the aligned form lets a caller that expands the function use
  `movaps`, and still keeps its place among the neighbouring stores; an assignment to the `__m128`
  member also gives `movaps`, but cl moves it across the store before it (constructor of
  `PostFx/PostFxState_Yebis`, #2941, exact in both modules; its expansion in
  `Game/Common/SceneShaderParam::Apply` went from 94.86 to 98.06%).
- **A saved register that the function never uses (v140, xgcore)** belongs to a function the linker expanded
  there. Look for an existing member with the same statements and move its body into the header as an
  inline member (`Eva/EmDrawContext::CopyContext` expands the `CopyContext` of its two members, #2949,
  exact; both stay exact on their own).
