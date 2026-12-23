# QQ Bang mixing

How the clothing mixing shop decides the stats of a QQ Bang, and which
functions and translation units hold that logic. Research notes for v1.27.00:
none of these functions has matching source yet, and names in *italics* are
proposals that have not been applied to `config/DBXV2/symbols.txt`.

## Evidence

- Read from the code of `DBXV2.exe`.
- A plain reimplementation of the steps below was compared with the shipped
  function `0x140543e40`, run in a CPU emulator with its imports and item lookup
  replaced. Same inputs and same clock values gave the same result in
  12,000 of 12,000 random cases (clothes of 1 to 5 stars, no mixing item or a
  mixing item of 1 to 7 stars).
- Not checked: the item tables (`data/system/item/*.idb`), which are game data.
  So the star value of each mixing item is not established here.
- Percentages marked "simulated" come from 120,000 runs per case, with small
  random clock gaps between the seeds.

## Functions and translation units

| VA | Size | Proposed name | Likely unit | Role |
|---|---|---|---|---|
| `0x140543e40` | 0xe37 | *ItemList::MakeQQBang* | `Game/Menu/ItemList` | All of the mixing logic; returns the packed stats |
| `0x140547d56` (body `0x140547d7d`) | | part of an ItemList member | `Game/Menu/ItemList` | In mode 10, calls the function above and stores the result for the confirmation window |
| `0x140545a00` (body `0x140545a0a`) | | part of an ItemList member | `Game/Menu/ItemList` | Takes the clothes, mixing item and money, then gives the result |
| `0x140617be0` | 0x23 | *PackQQBangStat(index, value)* | unnamed item helper unit | Clamps to -5..+5 and shifts into place |
| `0x140617a30` | 0x1a | *GetQQBangStat(index, packed)* | same | Reads one stat back |
| `0x140618230` | 0xb1 | *GetQQBangRank(packed)* | same | Rank from the sum of the positive stats |
| `0x140617c10` | 0x1b | *GetQQBangIcon(packed)* | same | Rank to icon number, table `0x1410d7038` |
| `0x1406182f0` | 0x4f | *GetQQBangPrice(packed)* | same | Rank to money, table `0x1410d7bd0` onwards |
| `0x140616b80` | 0x86 | *GiveItem* | same | Type 9 (QQ Bang) skips the item table check, because its id is the packed stats |
| `0x140667730` | 0x8e | *FindItem(type, id)* | unnamed item lookup unit | Returns the 0x310-byte item record |

The unit of `0x140543e40` is inferred from its object layout, its address between
known `ItemList` members and its only caller. It should extend the existing
`Game/Menu/ItemList` unit. The helpers at `0x1406165f0`-`0x140618340` and the
lookups around `0x140667390`-`0x140667880` have no confirmed class or unit name.

Data used:

| Address | Values | Use |
|---|---|---|
| `0x1410b8880` | 40, 30, 20, 10 / 10, 20, 30, 40 | Roll thresholds, even / odd star total |
| `0x1414bba70` | 50, 85, 100 | Cumulative odds of +1, +2, +3 from a 6-star mixing item |
| `0x1410d7bc0` | 16, 14, 11, 7 (then 4, 0) | Positive sum needed for each rank |

`ItemList` fields: `+0x1f0` mode (9 recipes, 10 QQ Bang), `+0x244`/`+0x246`
first clothing id/type, `+0x248`/`+0x24a` second clothing id/type, `+0x24c`
mixing item (`type << 16 | id`, -1 for none), `+0x250` result
(`9 << 24 | packed`), `+0x320` detail window, `+0x338` a vector the mixing
function clears. `CSDetailWindow` `+0x228` holds six floats: the
size of one arrow for each stat.

Item record fields: `+0x00` id, `+0x02` stars, and in the first effect the
six stats at `+0xb0`, `+0xb4`, `+0xbc`, `+0xdc`, `+0xe4`, `+0xe8`. In menu order
they are health, ki, stamina, basic attacks, strike supers and ki blast supers.

## Packed format

Six 4-bit fields, health in the lowest. Each holds `stat + 5`, so 0 is -5 and
10 is +5. This packed number is the item id.

## Algorithm

Each piece of clothing first becomes six whole numbers: `effect / arrow size`,
rounded to nearest and limited to -5..+5.

1. **Best of both.** For each stat, take the higher value of the two clothes.
2. **Choose how much to keep.** Add the two star counts and roll 1-100.

   | Roll | Chance | Even star total | Odd star total |
   |---|---|---|---|
   | 40-100 | 61% | keep 3 | 3 wild |
   | 30-39 | 10% | keep 2, 1 wild | keep 1, 2 wild |
   | 20-29 | 10% | keep 1, 2 wild | keep 2, 1 wild |
   | 10-19 | 10% | 3 wild | keep 3 |
   | 1-9 | 9% | nothing | nothing |

3. **Kept stats** are the highest ones from step 1. Ties are broken at random.
4. **Wild stats** are picked at random from the rest. Each becomes a random
   size from 0 to `star total / 2` (rounded up), positive or negative with
   equal chance. The clothes' own values are ignored.
5. **Pay for the positives.** Every other stat starts at 0. For each positive
   point so far, one point is taken from a random one of three of those stats,
   never below -5. A negative wild stat is not refunded.
6. **Mixing item**, if any:
   - *5 stars or fewer:* add 1 to `stars + 1` single points (equal chance)
     to random stats. Stats at -5 or +5 are never picked. It stops when all six
     are at -5 or +5, or when the positives add up to 15.
   - *6 stars or more:* raise every stat below -3 to -3. Then, in order, give
     each stat +1 (50%), +2 (35%) or +3 (15%). Anything above +5 moves to a
     random other stat, and moves on again if that one also passes +5.

If step 2 rolls "nothing", steps 3 to 5 leave all six stats at 0.

The game seeds a new `EmRandom` from `GetTimeBaseCount()` for each stage. No
player, level, luck or clothing slot value is read, and swapping the two
clothes makes no difference.

## Rank

The rank uses only the sum of the **positive** stats:

| Positive sum | 0-3 | 4-6 | 7-10 | 11-13 | 14-15 | 16+ |
|---|---|---|---|---|---|---|
| Rank | 1 | 2 | 3 | 4 | 5 | 6 |

## Limits

These assume clothes of 1 to 5 stars.

| | No mixing item | Item of 5 stars or fewer | Item of 6 stars or more |
|---|---|---|---|
| Range of one stat | -5..+5 | -5..+5 | -2..+5 |
| Largest positive sum | 15 | 15 | 24 |
| Most stats at +5 | 3 | 3 | 4 |
| Best total of all six | 0 | +6 (item stars + 1) | +24 |
| Highest rank | 5 | 5 | 6 |

Six stats at +5 cannot be made. Five cannot either: after the -3 floor the best
five stats add up to at most 9, and with at most +3 each they reach 24, not 25.

## Simulated odds

Clothes A are +5/+5/+5/-5/-5/-5 in both slots. "6-star item" means the 6+ branch.

| Clothes | Mixing item | Same stats again | All zero | Three +5 | Four +5 | Rank 6 |
|---|---|---|---|---|---|---|
| A, 5 + 5 stars | none | 61% | 9% | 62% | - | - |
| A, 5 + 4 stars | none | 10% | 9% | 11% | - | - |
| A, 5 + 5 stars | 6-star | - | - | 62% | 2.9% | 59% |
| A, 5 + 4 stars | 6-star | - | - | 14% | 0.5% | 14% |
