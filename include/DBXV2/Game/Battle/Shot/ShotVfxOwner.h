#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Battle {

struct BcmEntry;
struct HitResultEntry;
struct HitShape;

namespace Shot {

class Actor;

// -----------------------------------------------------------------------------
// Binary BSA (Battle Shot Action) structures parsed by Shot::Actor and BsaRunner.
// -----------------------------------------------------------------------------
struct BsaConditionItem {
    // 0x00: 0 always, 1 and 2 the shot has hit, 3 the stage is in its way, 4 the
    // target is within m_matchValue08, 5 its time runs at another speed, 6 it has
    // not hit, 7 only names the next entry, 8 the state of the fighter (flags),
    // 9 the fighter is within m_matchValue08, 10 and 11 bits 25 and 26 of the runner
    std::uint16_t m_condType00;
    // 0x02: 1 starts no entry, 2 stays at its frame, 4 marks the fighter (types 4
    // and 9), 8 only at the speed m_matchValue08 (type 5), 0x20 moves the shot to
    // the second list of the fighter. For type 8 one of these: 0x40 takes damage,
    // 0x80 state 0x15 or 0x16, 0x100 1 health or less, 0x200 Mob::vf62, 0x400 has no
    // shot of the skill, 0x800 bit 24 of the runner
    std::uint16_t m_condFlags02;
    std::int16_t m_next04;        // 0x04 (entry to start when the condition holds)
    std::int16_t m_frame06;       // 0x06 (frame to go to)
    float m_matchValue08;         // 0x08
    float m_metricValue0c;        // 0x0c
};
static_assert(sizeof(BsaConditionItem) == 0x10, "BsaConditionItem size");

// Items of the other sections. Every one starts at a frame of the entry and
// some have a last frame too. GUESS: names of the structures and fields.
struct BsaFrames {
    std::int16_t m_first00;
    std::int16_t m_last02;
};

// Moves the shot, 0x140257960.
struct BsaMoveItem {
    std::uint8_t m_mode00;        // 0x00 (0 sets the velocity, 1 adds to it, 2 and 3 do so with the acceleration, 4 stops)
    std::int8_t m_node01;         // 0x01 (1 for the first one)
    // 0x02. These do only this and end the item: 0x1000 comes back to the
    // fighter, 2 starts the homing, 4 ends it, 8 and 0x10 set and clear m_speed3c.
    // The others change the direction in this order, at first it is the present
    // one: 1 takes m_dir08 as a direction of the stage, 0x20 as one of the shot,
    // 0x400 the way the fighter faces; 0x40 and 0x80 spread it by an angle between
    // m_minAngle2c and m_maxAngle28 (0x40 less for a near target, 0x80 also down).
    // 0x100 stops the shot and turns it to the target, 0x200 ends that, 0x800 looks
    // for the target again first
    std::uint16_t m_flags02;
    float m_speed04;              // 0x04 (units per second, for flags 2 and 0x1000 the largest angle of the homing in degrees, for 0x100 the share of a turn per frame)
    float m_dir08[3];             // 0x08
    float m_turnRate14[3];        // 0x14 (of the homing, per axis and 1/60 second)
    float m_farDistance20;        // 0x20 (from here on the full angle)
    float m_nearDistance24;       // 0x24 (up to here none)
    float m_maxAngle28;           // 0x28 (degrees)
    float m_minAngle2c;           // 0x2c
};
static_assert(sizeof(BsaMoveItem) == 0x30, "BsaMoveItem size");

// A volume that hits, 0x140256410.
struct BsaHitItem {
    std::uint32_t m_unk00;
    union {
        std::uint32_t m_flags04;  // 0x04. Bit 1: hits every fighter of another side wherever he is, in each step
                                  // until m_hits30 is reached (needs an attribute; only the machine of the shot does
                                  // it, the others test the volume). Bit 17: counts as a shot of the other side.
                                  // Bit 19: also adds a volume that pushes and breaks objects of the stage
        struct {
            std::uint16_t m_unk04;
            std::uint16_t m_hitFlags06;  // 0x06
        };
    };
    std::uint8_t m_unk08[0x28];
    std::int8_t m_hits30;         // 0x30 (how often the attribute may hit; a step counts once, however many it hits; 0 or less for no limit)
    std::int8_t m_attr31;         // 0x31 (index into BsaRunner::m_attrD8, -1 for none)
    std::int16_t m_power32;       // 0x32 (strength against other shots, reflecting skills and actions)
    std::uint8_t m_flags34;       // 0x34 (bit 0: hits the target only, and nobody without one)
    std::uint8_t m_unk35[0x05];
    std::int16_t m_damage3a;      // 0x3a (number of the damage in the BDM file)
    std::int16_t m_nextDamage3c;  // 0x3c (the one after the first hit of the attribute, -1 for the same)
    std::int16_t m_lastDamage3e;  // 0x3e (the one of its last hit, -1 for the same; an absorbed shot gives the ki of its second record)
};
static_assert(sizeof(BsaHitItem) == 0x40, "BsaHitItem size");

// A volume that meets other shots, 0x140257220.
struct BsaClashItem {
    std::uint8_t m_unk00[0x32];
    std::int16_t m_power32;       // 0x32 (from 100 on nothing deflects or stops the shot)
    std::int16_t m_hitTable34;    // 0x34 (damage entry with the effects of the clash)
    std::uint16_t m_unk36;
};
static_assert(sizeof(BsaClashItem) == 0x38, "BsaClashItem size");

// What the items with a volume have in common, 0x14025b230.
struct BsaVolumeItem {
    std::int16_t m_shape00;       // 0x00 (0 sphere, 1 capsule, 2 box)
    std::int16_t m_unk02;
    std::uint32_t m_flags04;      // 0x04 (1: the capsule reaches from the start of the shot, 4: does not turn with it)
    float m_offset08[3];
    float m_radius14;             // 0x14 (of a box: half of its width)
    union {
        struct {
            float m_height18;
            float m_depth1c;
            float m_angles20[3];
        } m_box;
        struct {
            float m_from18[3];
            float m_to24[3];
        } m_capsule;
    };
};
static_assert(sizeof(BsaVolumeItem) == 0x30, "BsaVolumeItem size");

// Changes the strength of the shot, 0x140257400.
struct BsaHpItem {
    float m_value00;
    std::uint32_t m_flags04;      // 0x04 (1 adds to the value, 2 is for the limit, 4 takes percent)
};

// Plays a part of an animation, 0x140257520.
struct BsaMotionItem {
    std::int16_t m_id00;
    std::int16_t m_start02;
    std::int16_t m_end04;
    std::int16_t m_unk06;
};

// Sends an effect of the shot into its end, 0x1402570d0.
struct BsaEffectEndItem {
    std::int16_t m_id00;
    std::int16_t m_type02;
    std::int16_t m_effect04;
    std::int16_t m_node06;
    std::uint32_t m_flags08;
    std::uint32_t m_unk0c;
};
static_assert(sizeof(BsaEffectEndItem) == 0x10, "BsaEffectEndItem size");

// Starts an effect, 0x1402585e0.
struct BsaEffectStartItem {
    std::int16_t m_type00;
    std::int16_t m_id02;
    std::int16_t m_effect04;
    std::int16_t m_node06;
    std::uint32_t m_flags08;      // 0x08 (bit 8: belongs to the fighter)
    float m_offset0c[3];
};

// Starts an effect of the screen, 0x1402575e0.
struct BsaScreenItem {
    std::int16_t m_id00;
    std::int16_t m_node02;
    std::uint32_t m_unk04[2];
    float m_offset0c[3];
};

// Plays or stops a sound, 0x140257750.
struct BsaSoundItem {
    std::uint16_t m_bank00;
    std::uint16_t m_flags02;
    int m_cue04;
};

// Lets the fighter reflect shots, 0x140258360.
struct BsaReflectItem {
    std::uint16_t m_mode00;       // 0x00 (0 starts, 1 stops)
    std::uint16_t m_unk02;
    float m_level04;
    float m_super08;
    float m_kind0c;               // 0x0c (1 ultimate, 2 awoken, 3 both)
    float m_scale10;
    float m_value14;
    float m_unk18[2];
};
static_assert(sizeof(BsaReflectItem) == 0x20, "BsaReflectItem size");

// Slows other shots of the fighter down, 0x1402584d0.
struct BsaTimeItem {
    float m_scale00;
    int m_category04;
    int m_id08;
    int m_mode0c;
    float m_duration10;
};

// Raises the level of a skill, 0x140258560.
struct BsaLevelItem {
    std::int16_t m_id00;
    std::int16_t m_kind02;
    std::int16_t m_amount04;
    std::uint8_t m_clear06;
    std::uint8_t m_unk07;
};

// An effect that waits for its end. The volume comes first.
struct BsaEffectItem {
    std::uint8_t m_unk00[0x30];
    std::int16_t m_type30;        // 0x30
    std::int16_t m_node32;        // 0x32 (bone that the effect sits at)
    int m_id34;                   // 0x34
    int m_effect38;               // 0x38
};

// A volume of its own layer, 0x1402587b0. It plays an effect on every fighter
// who stands in it, as long as he does.
struct BsaSpecialItem : BsaEffectItem {
    float m_offset3c[3];          // 0x3c (from the bone, or a place in the stage)
    float m_direction48[3];       // 0x48 (angles from the way the fighter faces, or a direction in the stage)
    std::uint32_t m_flags54;      // 0x54 (1: plays again before it ends, 2: adds the slope of the fighter,
                                  // 4: only if a camera shows him, 8: only the player's own, 0x10: the offset is a place,
                                  // 0x20: the direction is one of the stage, 0x40: never a second one while it plays)
};
static_assert(sizeof(BsaSpecialItem) == 0x58, "BsaSpecialItem size");

struct BsaSectionHeader {
    std::int8_t m_sectionType00;  // 0x00 (0 = conditions/expiration, 3 = hitbox, etc.)
    std::uint8_t m_unk01[5];      // 0x01
    std::uint16_t m_itemCount06;  // 0x06
    std::uint32_t m_framesOff08;  // 0x08 -> BsaFrames[m_itemCount06]
    std::uint32_t m_itemsOff0c;   // 0x0c (relative to this BsaSectionHeader)

    const BsaConditionItem* GetConditionItem(std::uint32_t index) const {
        if (index >= m_itemCount06 || m_itemsOff0c == 0) {
            return nullptr;
        }
        const char* base = reinterpret_cast<const char*>(this) + m_itemsOff0c;
        if (base == nullptr) {
            return nullptr;
        }
        return reinterpret_cast<const BsaConditionItem*>(base) + index;
    }
    const void* GetItems() const {
        return m_itemsOff0c != 0 ? reinterpret_cast<const char*>(this) + m_itemsOff0c : nullptr;
    }
    const BsaFrames* GetFrames() const {
        if (m_framesOff08 == 0) return nullptr;
        return reinterpret_cast<const BsaFrames*>(reinterpret_cast<const char*>(this) + m_framesOff08);
    }
    template <class T>
    const T* GetItem(std::uint32_t index) const {
        if (index >= m_itemCount06) return nullptr;
        const T* items = static_cast<const T*>(GetItems());
        return items != nullptr ? &items[index] : nullptr;
    }
    const BsaFrames* GetFrames(std::uint32_t index) const {
        if (index >= m_itemCount06) return nullptr;
        const BsaFrames* frames = GetFrames();
        return frames != nullptr ? &frames[index] : nullptr;
    }
};
static_assert(sizeof(BsaSectionHeader) == 0x10, "BsaSectionHeader size");

// An effect where the shot meets the stage, 0x140259030.
struct BsaStageEffectItem {
    std::int16_t m_type00;        // 0x00 (0 common effects, 1 the only one for water, 6 of the skill) (GUESS)
    std::int16_t m_id02;
    std::int16_t m_effect04;      // 0x04 (-1 for none)
    std::uint8_t m_unk06[0x12];
};
static_assert(sizeof(BsaStageEffectItem) == 0x18, "BsaStageEffectItem size");

// A sound there.
struct BsaStageSoundItem {
    std::uint16_t m_bank00;       // 0x00 (0 to 3)
    std::uint16_t m_unk02;
    int m_cue04;                  // 0x04 (-1 for none)
};
static_assert(sizeof(BsaStageSoundItem) == 0x08, "BsaStageSoundItem size");

struct BsaEntryHeader {
    std::uint8_t m_unk00[0x04];   // 0x00
    std::uint16_t m_stageEffectCount04;  // 0x04
    std::uint16_t m_stageSoundCount06;   // 0x06
    std::uint32_t m_stageEffectsOff08;   // 0x08 -> BsaStageEffectItem[m_stageEffectCount04]
    std::uint32_t m_stageSoundsOff0c;    // 0x0c -> BsaStageSoundItem[m_stageSoundCount06]
    std::uint32_t m_flags10;      // 0x10 (see BsaRunner::m_entryFlags1c; Actor: bit 8 = owner up-align, bit 10 = horizontal pitch lock)
    std::uint8_t m_unk14[0x02];   // 0x14
    std::int16_t m_end16;         // 0x16 (frame at which the entry ends, or begins again with bit 0 of the flags)
    std::int16_t m_loopStart18;   // 0x18 (frame at which it begins again)
    std::int16_t m_next1a;        // 0x1a (entry that follows this one, -1 for none)
    std::int16_t m_next1c;        // 0x1c (the one after the event of the flag 0x400)
    std::int16_t m_nextHit1e;     // 0x1e (the one after a hit)
    std::int16_t m_next20;        // 0x20 (the one after the event of the flag 0x200)
    std::uint16_t m_sectionCount22; // 0x22
    std::uint32_t m_sectionsOff24;  // 0x24 -> BsaSectionHeader[m_sectionCount22]
    float m_initOffsetX28;        // 0x28
    float m_initOffsetY2c;        // 0x2c
    float m_initOffsetZ30;        // 0x30

    const BsaSectionHeader* GetSections() const {
        if (m_sectionsOff24 == 0) {
            return nullptr;
        }
        return reinterpret_cast<const BsaSectionHeader*>(
            reinterpret_cast<const char*>(this) + m_sectionsOff24);
    }
    const BsaStageEffectItem* GetStageEffects() const {
        if (m_stageEffectsOff08 == 0) return nullptr;
        return reinterpret_cast<const BsaStageEffectItem*>(reinterpret_cast<const char*>(this) + m_stageEffectsOff08);
    }
    const BsaStageSoundItem* GetStageSounds() const {
        if (m_stageSoundsOff0c == 0) return nullptr;
        return reinterpret_cast<const BsaStageSoundItem*>(reinterpret_cast<const char*>(this) + m_stageSoundsOff0c);
    }
    const BsaStageEffectItem* GetStageEffect(std::uint16_t index) const {
        if (index >= m_stageEffectCount04) return nullptr;
        const BsaStageEffectItem* items = GetStageEffects();
        return items != nullptr ? &items[index] : nullptr;
    }
    // The limit is the number of effects, not of sounds, as in the game.
    const BsaStageSoundItem* GetStageSound(std::uint16_t index) const {
        if (index >= m_stageEffectCount04) return nullptr;
        const BsaStageSoundItem* items = GetStageSounds();
        return items != nullptr ? &items[index] : nullptr;
    }
    // The first section of a type.
    const BsaSectionHeader* FindSection(int type) const {
        const BsaSectionHeader* section = GetSections();
        if (section == nullptr) return nullptr;
        for (unsigned int i = 0; i < m_sectionCount22; section++, i++) {
            if (section->m_sectionType00 == type) return section;
        }
        return nullptr;
    }
};

struct BsaFileHeader {
    std::uint8_t m_unk00[0x12];     // 0x00
    std::uint16_t m_entryCount12;   // 0x12
    std::uint32_t m_entryTableOff14;// 0x14 -> uint32_t[m_entryCount12] relative offsets

    const BsaEntryHeader* GetEntry(std::uint32_t index) const {
        if (m_entryTableOff14 == 0 || index >= m_entryCount12) {
            return nullptr;
        }
        const std::uint32_t* table = reinterpret_cast<const std::uint32_t*>(
            reinterpret_cast<const char*>(this) + m_entryTableOff14);
        const std::uint32_t rel = table[index];
        if (rel == 0) {
            return nullptr;
        }
        return reinterpret_cast<const BsaEntryHeader*>(
            reinterpret_cast<const char*>(this) + rel);
    }
};

// How often an attribute has hit, and how often it may (8 bytes). m_unk04 is set
// by the first contact, a hit or a reflection.
struct ShotAttrEntry {
    ShotAttrEntry() : m_current00(0), m_max02(-1), m_unk04(0) {}
    void Reset() {
        m_current00 = 0;
        m_max02 = -1;
        m_unk04 = 0;
    }
    std::int16_t m_current00;     // 0x00
    std::int16_t m_max02;         // 0x02
    int m_unk04;                  // 0x04 (it has hit since the last frame)
};
static_assert(sizeof(ShotAttrEntry) == 0x08, "ShotAttrEntry size");

// RTTI ShotVfxOwner@Shot@Battle@Game@XG (vtable 0x140f98af8): what the effects
// of a shot ask for its place and its time. A part of BsaRunner.
class ShotVfxOwner : public Vfx::IVfxOwner {
public:
    ShotVfxOwner() : m_actor08(nullptr) {}
    virtual int vf00(void* arg) override;                                // 0x140260b60
    virtual void GetMatrix(Eva::EmMatrix& out) const override;           // 0x1402607e0
    virtual void vf02(void* out, unsigned int node) override;            // 0x140260990
    virtual void vf03(void* out, unsigned int node) override;            // 0x140260900 (folded with [7])
    virtual int vf04() const override;                                   // 0x140260b40
    virtual ~ShotVfxOwner() {}                                           // 0x140254910
    virtual int vf06(void* arg) override;                                // 0x1402608e0
    virtual void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;  // 0x140260900
    virtual void vf08(void* out, unsigned int node) override;            // 0x140260930 (folded with [9])
    virtual void vf09(void* out, unsigned int node) override;            // 0x140260930
    virtual void vf10(Eva::EmVector& out) override;                      // 0x140260830
    virtual void vf11(Eva::EmVector& out) override;                      // 0x140260a80
    virtual Vfx::EffectSfix32 GetMotionStep() override;                  // 0x140260a30
    virtual int vf14() override;                                         // 0x1402608b0
    virtual void vf15(Eva::EmVector& out) override;                      // 0x1402609d0
    virtual int IsVisible() override;                                    // 0x140260ad0

    Actor* m_actor08;                         // 0x08
};
static_assert(sizeof(ShotVfxOwner) == 0x10, "ShotVfxOwner size");

// Plays an entry of a BSA file for a shot (0x140254550 to 0x14025d080): moves
// it, runs the items of the entry on their frames, holds its hits and effects
// and picks the entry that comes next. Part of Shot::Actor at +0xd0. Times are
// frames in 16.16 fixed point.
// GUESS: the name of the class and all names of methods and members.
class BsaRunner {
public:
    BsaRunner();                                                                    // 0x140254550
    ~BsaRunner();                                                                   // 0x140254820

    // Ends the entry and starts the one that follows it, if there is one, else
    // the shot is over. Bit 0 of the argument stops the shot at once, bit 1 too
    // if it is a beam from its start (runner flag 0x80000), bit 2 takes
    // m_nextEntry28a first. The shot of another machine waits for that one.
    void Cancel(int arg);                                                           // 0x140254c80
    void Deactivate();                                                              // 0x140254ee0
    void OnEvent03(int type, short node, int effect);                               // 0x1402550d0
    void CancelByOwner();                                                           // 0x1402551c0
    void OnHitReaction(const void* pkt);                                            // 0x1402551e0
    void SetTimeScale(float scale, float duration);                                 // 0x140255210
    void StartEntry(const BsaEntryHeader* entry, const void* bdmData,
                    int category, int id);                                          // 0x140255240
    void SetAlpha(float alpha);                                                     // 0x1402553c0
    void PostTick();                                                                // 0x140255460
    // An effect that ends by itself after some frames, and what ends it.
    void AddEffect(const BsaEffectItem* item, Vfx::IVfxOwner* owner, int frames);   // 0x140255480
    void RemoveEffect(const BsaEffectItem* item, Vfx::IVfxOwner* owner);            // 0x140255680
    void ResetHits();                                                               // 0x1402556f0
    void OnEvent36();                                                               // 0x140255980
    void StopEffects();                                                             // 0x1402559c0
    void SetEffectTime(const BsaEffectItem* item, Vfx::IVfxOwner* owner, int frames);  // 0x140255c30
    void SetHavokWorld(void* havokWorld);                                           // 0x140255e60
    void TransitionEntry(const BsaEntryHeader* entry);                              // 0x140255e90
    void ApplyNetTime(float rate, std::uint64_t bcmEntry, std::uint64_t slot,
                      std::uint16_t flags);                                         // 0x140255ed0
    void Update();                                                                  // 0x140255f00
    void StopEffect(const BsaEffectItem* item, Vfx::IVfxOwner* owner);              // 0x140256250
    void OnForceDeactivate();                                                       // 0x1402563a0

    // One function per type of item. They run the item of a number at a time of
    // the entry; the result is 1 when the entry has changed, else 0.
    int RunHit(const BsaSectionHeader* section, unsigned int index, const int* time);          // 0x140256410
    int RunCondition(const BsaSectionHeader* section, unsigned int index, const int* time);    // 0x140256ab0
    int RunEffectEnd(const BsaSectionHeader* section, unsigned int index, const int* time);    // 0x1402570d0
    int RunClash(const BsaSectionHeader* section, unsigned int index, const int* time);        // 0x140257220
    int RunHp(const BsaSectionHeader* section, unsigned int index, const int* time);           // 0x140257400
    int RunMotion(const BsaSectionHeader* section, unsigned int index, const int* time);       // 0x140257520
    int RunScreen(const BsaSectionHeader* section, unsigned int index, const int* time);       // 0x1402575e0
    int RunSound(const BsaSectionHeader* section, unsigned int index, const int* time);        // 0x140257750
    int RunMove(const BsaSectionHeader* section, unsigned int index, const int* time);         // 0x140257960
    int RunReflect(const BsaSectionHeader* section, unsigned int index, const int* time);      // 0x140258360
    int RunTime(const BsaSectionHeader* section, unsigned int index, const int* time);         // 0x1402584d0
    int RunLevel(const BsaSectionHeader* section, unsigned int index, const int* time);        // 0x140258560
    int RunEffectStart(const BsaSectionHeader* section, unsigned int index, const int* time);  // 0x1402585e0
    int RunSpecial(const BsaSectionHeader* section, unsigned int index, const int* time);      // 0x1402587b0

    typedef std::unordered_map<unsigned int, unsigned int> HitIds;
    static int GetHitId(HitIds* ids, unsigned int index);    // 0x140259be0, number of the hit of an item
    void GetItemShape(HitShape* shape, const void* item);         // where the volume of an item is and how large, angles in radians
    int GetInputIndex();                                          // 0x140259b00, number of the input in its file, or -1
    short GetDamageId(const BsaHitItem* item);                  // 0x140259b70, number of the damage
    // What a volume calls when it meets something. m_defender40 of the hit is
    // the fighter of the shot, m_attacker48 the one that it met.
    // Hit of RunHit: the other one may reflect, absorb or ignore the shot, or
    // have one of its own in the way; else it counts.
    static void HandleHit(void* runner, const HitResultEntry* hit);      // 0x140259d20
    // Contact of RunClash: the shot loses health to a melee attack, or an action
    // sends it back, throws it off its way or catches it.
    static void HandleClash(void* runner, const HitResultEntry* hit);    // 0x14025a420
    // Contact of RunSpecial: plays the effect of the item on the other fighter
    // and keeps it for a frame more.
    static void HandleSpecial(void* runner, const HitResultEntry* hit);  // 0x14025aaf0

    int RunNothing(const BsaSectionHeader* section, unsigned int index, const int* time);  // items of type 5, 0x14001f590 (folded)
    void LimitLastStep();            // 0x14025b1f0, the last step is no longer than a frame
    int CheckEnd();                  // 0x140258960, counts the hits; 1 when the shot is used up, too far away or stopped by the stage. It waits for the end of m_wait38 when all attributes are used up, but not with entry flag 2
    int OnStageHit(Eva::EmVector* pos, const Eva::EmVector* normal, int layer, int material);  // 0x140259030, 1 when it ends the entry
    int RunItems(int types);         // 0x14025b7d0, runs the items of the types whose bits are set; 1 when the entry has changed
    int AdvanceTime(float step);     // 0x14025ba00, moves the time of the entry on; 0 when the entry is over
    // Homing, turning, acceleration and then the step; step in seconds. A goal
    // without a bone is taken one unit higher. A beam of another machine stands.
    void Move(float step);           // 0x14025bb50
    void FollowOwner();              // 0x14025c7e0, notes where the shot was and moves it with its fighter

    typedef std::unordered_map<Vfx::IVfxOwner*, float> EffectTimes;  // seconds left
    typedef std::unordered_map<const BsaEffectItem*, EffectTimes> Effects;

    const BsaEntryHeader* m_entry00;          // 0x000 (+0x0d0 in Actor)
    const void* m_bdmData08;                  // 0x008
    const BcmEntry* m_bcmEntry10;             // 0x010, input that the fighter began the action with
    std::uint32_t m_runnerFlags18;            // 0x018 (1: just started, 2: over, 4: another time scale, 0x10: has hit, 0x20: lost to another shot, 0x40: moves and tests nothing, 8: has been tested against the stage, 0x80: has no hits left, so nothing deflects it, 0x200: met the ground, 0x400: met the stage, 0x800: met layer 6 and has played its effect, 0x100: thrown off its way, hits no more, 0x10000: homing, 0x20000: see m_speed3c, 0x40000: goes to m_redirectTarget50, 0x80000: a beam from its start, 0x200000: stands and turns to the target, 0x800000: comes back)
    // 0x01c, a copy of BsaEntryHeader::m_flags10. What ends the entry (GetNextEntry
    // then picks the one that follows): 1 begins again at its last frame instead, 2
    // ends when one attribute has no hits left (without it the shot flies on and
    // hits no more), 4 at any contact with the stage, 8 at the ground, 0x20 when the
    // fighter changes his state. For a hit: 0x10 stays where it is instead of going
    // back to the contact, and the statuses 6 and 7 end it; 0x800 is not ended by
    // an action that absorbs it. 0x200 runs at the time of the fighter. For FollowOwner: 0x100 moves with
    // the fighter, but not while he takes damage (0x1000), has 1 health or less
    // (0x2000) or Mob::vf62 holds (0x4000)
    std::uint32_t m_entryFlags1c;
    int m_category20;                         // 0x020
    int m_id24;                               // 0x024
    int m_currentTime28;                      // 0x028 (+0x0f8 in Actor)
    int m_previousTime2c;                     // 0x02c
    int m_unk30;                              // 0x030
    unsigned int m_loops34;                   // 0x034 (GUESS)
    union {
        int m_wait38;                         // 0x038, the time of the entry stands still while this is above 0 (GUESS: name)
        struct {
            std::int16_t m_unk38;
            std::int16_t m_unk3a;             // 0x03a, its full frames
        };
    };
    float m_speed3c;                          // 0x03c, with bit 0x20000. RunMove sets both, but no unit on main reads the speed.
                                              // Only Actor::vf20 returns the bit, and no call of it is known
    float m_homingAngle40;                          // 0x040, with bit 0x10000 or 0x800000: the homing ends when the goal is further than these degrees off the way
    int m_pad44[3];
    Eva::EmVector m_redirectTarget50;         // 0x050 (+0x120 in Actor)
    Eva::EmVector m_velocity60;               // 0x060 (+0x130 in Actor), units per second
    Eva::EmVector m_acceleration70;           // 0x070, added to the velocity, per second
    Eva::EmVector m_turnRate80;               // 0x080, how much of the way to the goal is added to the direction, per axis
    Eva::EmMatrix m_matrix90;                 // 0x090
    int m_motionD0;                           // 0x0d0
    int m_motionTimeD4;                       // 0x0d4
    std::vector<ShotAttrEntry> m_attrD8;      // 0x0d8 (+0x1a8 in Actor)
    Actor* m_actorBackPtrF0;                  // 0x0f0 (+0x1c0 in Actor)
    ShotVfxOwner m_ownerF8;                   // 0x0f8 (+0x1c8 in Actor)
    int m_state108;                           // 0x108, state of the fighter at the start
    float m_contactRate10c;                   // 0x10c, how far along its last step the shot met something, 0 to 1; FollowOwner sets it back to there and clears this
    float m_radius110;                        // 0x110, of the last volume
    float m_damageRate114;                    // 0x114
    int m_skillSlot118;                       // 0x118, -1 for none
    float m_range11c;                         // 0x11c, the shot ends when one coordinate is farther than this from 0
    int m_clashPower120;                      // 0x120, its strength when it lost to another shot; 0 if it won or passed an equal one, or if the other had 1500 or more. From 100 on the end of the entry tells the battle (CheckEnd)
    int m_pad124[3];
    Eva::EmVector m_clashPos130;              // 0x130, where it met the other shot
    Eva::EmVector m_vec140;                   // 0x140, where it last met the stage; contacts closer than the radius (at most 3) are ignored
    float m_timeScale150;                     // 0x150
    int m_pad154[3];
    Eva::EmVector m_followVelocity160;        // 0x160, of a target that flies away
    Eva::EmRandom m_random170;                // 0x170
    float m_lookRate180;                         // 0x180, with bit 0x200000: share of the turn to the target per frame, 1 for all of it
    int m_pad184;
    HitIds m_hits188;     // 0x188, cleared with the hits of an entry
    HitIds m_hits1c8;     // 0x1c8
    HitIds m_hits208;     // 0x208, for the items of type 4
    HitIds m_hits248;     // 0x248, cleared by StartEntry only
    std::int16_t m_unk288;                    // 0x288, Mob +0x6674
    std::int16_t m_nextEntry28a;              // 0x28a, -1 for none
    int m_turnAtOnce28c;                      // 0x28c, the next turn to the fighter is a full one
    signed char m_node290;                    // 0x290
    int m_fromNet294;                         // 0x294, the values came from another machine
    std::int16_t m_netFlags298;               // 0x298
    Effects m_effects2a0;                     // 0x2a0
    int m_unk2e0;                             // 0x2e0, how long the shot rests after a hit (GUESS)
    int m_pad2e4[3];

private:
    // The entry that follows this one, -1 for none.
    int GetNextEntry(int arg) const {
        if ((arg & 4) && m_nextEntry28a > -1) return m_nextEntry28a;
        if ((m_entryFlags1c & 2) && (m_runnerFlags18 & 0x10) && m_entry00->m_nextHit1e > -1) return m_entry00->m_nextHit1e;
        if ((m_entryFlags1c & 4) && (m_runnerFlags18 & 0x400) && m_entry00->m_next1c > -1) return m_entry00->m_next1c;
        if ((m_entryFlags1c & 8) && (m_runnerFlags18 & 0x200) && m_entry00->m_next20 > -1) return m_entry00->m_next20;
        if (m_entry00->m_next1a > -1) return m_entry00->m_next1a;
        return -1;
    }
    void ResetTime();
    void MarkOwner(const BsaConditionItem* item, int met);
    void StopItem(const BsaEffectItem* item);
    void Finish();
};
static_assert(sizeof(BsaRunner) == 0x2f0, "BsaRunner size");

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
