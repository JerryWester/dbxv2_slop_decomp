# How damage reduction stacks

How bonuses from super souls, transformations, skills, racial passives and gear
combine into the damage a fighter takes, and which functions and translation
units hold that logic. Research notes for v1.27.00. Names in *italics* are
proposals that have not been applied to `config/DBXV2/symbols.txt`.

## Short answer

The bonuses are **additive** with each other. Their sum multiplies the base stat once:

```
factor = base * (1 + gear + racial + super soul + transformation + skill buff + ...)
```

Reductions are negative values, so two 20% reductions give `1 - 0.2 - 0.2 = 0.6`,
not `0.8 * 0.8 = 0.64`. A second, smaller group of effects (see "Hit category
effects") adds up on its own and then multiplies with this factor.

## Evidence

- Read from the code of `DBXV2.exe` and from the matching or partial source in
  this repository.
- The stat function `0x140057b20` was run in a CPU emulator with random base
  stats and random bonuses in the gear, racial, super soul and
  transformation/skill rows. All four damage-taken factors agreed with the
  formula above in 1,000 of 1,000 cases. Lookups of the fighter, the effect
  manager and the battle mode returned nothing, so the special quest mode below
  was not covered.
- The rest of this page comes from reading the code only.
- Not checked: the game data. Which effect a given super soul, skill or race
  uses is set in the item (`.idb`) and power-up (`.pup`) files.

## Functions and translation units

| VA | Proposed name | Unit | Role |
|---|---|---|---|
| `0x140057b20` | *EffectEngine::UpdateStats* | unnamed effect unit | Sums all bonuses, multiplies by the base, copies the result to the fighter |
| `0x14006a100` | *MobStatsB0::Add* | likely `Game/Battle/MobStatsB0` | Adds two stat blocks field by field |
| `0x14006b7f0` | *MobStatsB0::Multiply* | likely `Game/Battle/MobStatsB0` | Multiplies two stat blocks field by field |
| `0x14006ad30` | `MobStatsB0::ResetMultiplicative` | `Game/Battle/MobStatsB0` | Sets the factors to 1 |
| `0x14006bcc0` | *MobStatsB0::LimitKiStamina* | likely `Game/Battle/MobStatsB0` | Limits maximum ki and stamina; does not touch the damage factors |
| `0x14006c230` | *SumRows* | unnamed effect unit | Sum of the gear rows, also used for the racial rows |
| `0x14006d090`, `0x14006d100` | *SumActiveSoul*, *SumOtherSouls* | same | Sum of the super soul rows |
| `0x14006daa0` | *SumPowerUps* | same | Sum of the transformation and skill buff rows |
| `0x14006dc80` | *SetPowerUp* | same | Loads a power-up entry into its row |
| `0x14006e1a0` | *CopyPowerUp* | same | Copies power-up values to a stat row |
| `0x14005a360` | *LoadEquipment* | same | Loads gear, super soul and the racial passive |
| `0x140060130` | *GetEffectValue* | same | Value of an effect, with its stack count |
| `0x1400646f0` | *GetHitCategoryRate* | same | `1 + attacker sum + defender sum` |
| `0x14005e6d0` | *SumHitCategory* | same | Sums the matching entries of one fighter |
| `0x140296ef0` | *GetEquipmentRates* | likely `Game/Common/SpecParamSystem` | Base stats of clothes or QQ Bang |
| `0x140117e00`, `0x140117f90`, `0x140118080`, `0x140118220` | `MobStatsB0` members | `Game/Battle/MobStatsB0` | Pick the damage-taken factor for a hit |
| `0x1400cb680` | `Mob::vf70` | `Game/Battle/Mob` | Damage of a normal hit |
| `0x1400c6ae0` | `Mob::Damage` | `Game/Battle/Mob` | Applies the damage to health |

The effect engine is built by `0x14004c220`, one per fighter. It has no
confirmed class name; the functions between about `0x14004c000` and `0x14006f000`
belong to it, its rows and its manager.

## Stat fields

Offsets in `MobStatsB0`. Lower means less damage taken.

| Offset | Damage taken from | Effect type |
|---|---|---|
| `+0x98` | Basic attacks | 23 |
| `+0x9c` | Basic ki blasts | 24 |
| `+0xa0` | Strike supers | 25 |
| `+0xa4` | Ki blast supers | 26 |

A power-up entry holds the same four values at `+0x44` to `+0x50`.

## Algorithm

1. **Base.** For each factor, `(character + 1 + equipment) * level value`
   (`SpecParamSystem::SetupStats`). Attribute points do not enter these four. The
   equipment part is the sum of the clothes. If a QQ Bang is equipped, its six
   stats are used in place of all clothes stats, and none of them is a defense stat.
2. **Sum.** Start from 1 and add every row of every source:

   | Engine field | Source |
   |---|---|
   | `+0x9c0` | Effects of clothes and accessories |
   | `+0x9d8` | Racial passive |
   | `+0x9c8` | Super soul |
   | `+0x9d0` | Transformation and skill buffs |
   | `+0x680` | One more row; what fills it is not known |

3. **Multiply** the sum by the base, once.
4. In quest rule 7 only, multiply by one more buff and then add another.
5. Limit maximum ki and stamina. The damage factors are not limited here: a sum
   below zero stays below zero. What later code does with such a hit was not checked.

An effect that stacks adds its value again for each stack, so stacks are additive too.

**Transformations and timed skill buffs** have one row each per fighter. They add
to each other, but a new timed skill buff overwrites the previous one.

**Racial passives** are items too. For a created character `0x14005a360` takes
`character id - 100` (0 to 7) as an index into a table of item ids in the common
battle parameters (`+0x78`) and loads that item's three effects. Five characters with the
codes `TG1` to `TG5` use entries 2, 3, 4, 6 and 7. The table built into the
exe is empty (-1), so the ids come from game data.

## Hit category effects

Effect types 47 to 53 (attacker) and 54 to 58 (defender) do not go into the stat
rows. They are kept in lists and apply only to hits of a category, such as
ultimate, evasive or awoken skills, optionally from one opponent only.

```
rate = 1 + (sum of the attacker's entries) + (sum of the defender's entries)
```

The attacker's boosts and the defender's reductions share this sum. The rate then
multiplies with the stat factor, so 20% from each group gives `0.8 * 0.8 = 0.64`.

## Damage of a normal hit

```
damage = (attack * 0.01 * hit damage - flat part)
         * hit category rate
         * damage-taken factor
         * battle and player rates
         * support rate
```

The support rate (`m_sub2328.m_scale20`) is 1 unless another fighter sets it
through `Mob::GiveSupport`, kind 3. `Mob::Damage` applies one more separate
multiplier, `m_damageScale44`, while bit 4 of the stat flags is set; what sets
that bit is not identified. Giants and some bosses have their own extra factors.
