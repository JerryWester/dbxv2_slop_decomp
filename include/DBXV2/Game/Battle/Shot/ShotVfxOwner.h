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

namespace Shot {

class Actor;

// -----------------------------------------------------------------------------
// Binary BSA (Battle Shot Action) structures parsed by Shot::Actor and BsaRunner.
// -----------------------------------------------------------------------------
struct BsaConditionItem {
    std::uint16_t m_condType00;   // 0x00 (5 = speed/metric trigger)
    std::uint16_t m_condFlags02;  // 0x02 (bit 3 = match float +0x08, bit 4 = enabled)
    std::uint32_t m_unk04;        // 0x04
    float m_matchValue08;         // 0x08
    float m_metricValue0c;        // 0x0c
};
static_assert(sizeof(BsaConditionItem) == 0x10, "BsaConditionItem size");

// Item of a section of type 3 (GUESS: field names).
struct BsaHitItem {
    std::uint8_t m_unk00[0x30];
    signed char m_hits30;         // 0x30 (how often the attribute may hit)
    signed char m_attr31;         // 0x31 (index into BsaRunner::m_attrD8, -1 for none)
    std::uint8_t m_unk32[0x0e];
};
static_assert(sizeof(BsaHitItem) == 0x40, "BsaHitItem size");

// Item that shows an effect (GUESS: field names).
struct BsaEffectItem {
    std::uint8_t m_unk00[0x30];
    std::int16_t m_type30;        // 0x30
    std::int16_t m_unk32;
    int m_id34;                   // 0x34
    int m_effect38;               // 0x38
};

struct BsaSectionHeader {
    std::uint8_t m_sectionType00; // 0x00 (0 = conditions/expiration, 3 = hitbox, etc.)
    std::uint8_t m_unk01[5];      // 0x01
    std::uint16_t m_itemCount06;  // 0x06
    std::uint32_t m_unk08;        // 0x08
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
    const BsaHitItem* GetHitItem(std::uint32_t index) const {
        if (index >= m_itemCount06 || m_itemsOff0c == 0) return nullptr;
        const char* base = reinterpret_cast<const char*>(this) + m_itemsOff0c;
        if (base == nullptr) return nullptr;
        return reinterpret_cast<const BsaHitItem*>(base) + index;
    }
};
static_assert(sizeof(BsaSectionHeader) == 0x10, "BsaSectionHeader size");

struct BsaEntryHeader {
    std::uint8_t m_unk00[0x10];   // 0x00
    std::uint32_t m_flags10;      // 0x10 (bit 8 = owner up-align, bit 10 = horizontal pitch lock)
    std::uint8_t m_unk14[0x06];   // 0x14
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

// How often an attribute has hit, and how often it may (8 bytes).
struct ShotAttrEntry {
    ShotAttrEntry() : m_current00(0), m_max02(-1), m_unk04(0) {}
    void Reset() {
        m_current00 = 0;
        m_max02 = -1;
        m_unk04 = 0;
    }
    std::int16_t m_current00;     // 0x00
    std::int16_t m_max02;         // 0x02
    std::uint32_t m_unk04;        // 0x04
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

    // Ends the entry and starts the one that follows it, if there is one. Bit
    // 0 of the argument stops the shot, bit 1 too if the entry allows it, bit
    // 2 takes the entry that a hit has asked for.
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

    int sub_140258960();             // whether the entry is over (GUESS)
    int sub_14025b7d0(int types);    // runs the items of some types; whether the entry began again (GUESS)
    int sub_14025ba00(float step);   // moves the shot; 0 ends the entry (GUESS)
    void sub_14025bb50(float step);
    void sub_14025c7e0();

    typedef std::unordered_map<Vfx::IVfxOwner*, float> EffectTimes;  // seconds left
    typedef std::unordered_map<const BsaEffectItem*, EffectTimes> Effects;

    const BsaEntryHeader* m_entry00;          // 0x000 (+0x0d0 in Actor)
    const void* m_bdmData08;                  // 0x008
    const BcmEntry* m_bcmEntry10;             // 0x010, input that the fighter began the action with
    std::uint32_t m_runnerFlags18;            // 0x018 (1: just started, 2: over, 0x10: has hit)
    std::uint32_t m_entryFlags1c;             // 0x01c, a copy of BsaEntryHeader::m_flags10
    int m_category20;                         // 0x020
    int m_id24;                               // 0x024
    int m_currentTime28;                      // 0x028 (+0x0f8 in Actor)
    int m_previousTime2c;                     // 0x02c
    int m_unk30;                              // 0x030
    unsigned int m_loops34;                   // 0x034 (GUESS)
    std::int16_t m_unk38;                     // 0x038
    std::int16_t m_unk3a;                     // 0x03a
    int m_unk3c;                              // 0x03c
    int m_unk40;                              // 0x040
    int m_pad44[3];
    Eva::EmVector m_redirectTarget50;         // 0x050 (+0x120 in Actor)
    Eva::EmVector m_velocity60;               // 0x060 (+0x130 in Actor)
    Eva::EmVector m_vec70;                    // 0x070
    Eva::EmVector m_vec80;                    // 0x080
    Eva::EmMatrix m_matrix90;                 // 0x090
    std::uint64_t m_unkd0;                    // 0x0d0
    std::vector<ShotAttrEntry> m_attrD8;      // 0x0d8 (+0x1a8 in Actor)
    Actor* m_actorBackPtrF0;                  // 0x0f0 (+0x1c0 in Actor)
    ShotVfxOwner m_ownerF8;                   // 0x0f8 (+0x1c8 in Actor)
    int m_state108;                           // 0x108, state of the fighter at the start
    int m_unk10c;                             // 0x10c
    int m_unk110;                             // 0x110
    float m_damageRate114;                    // 0x114
    int m_skillSlot118;                       // 0x118, -1 for none
    float m_range11c;                         // 0x11c
    int m_unk120;                             // 0x120
    int m_pad124[3];
    Eva::EmVector m_vec130;                   // 0x130
    Eva::EmVector m_vec140;                   // 0x140
    float m_timeScale150;                     // 0x150
    int m_pad154[3];
    Eva::EmVector m_followVelocity160;        // 0x160, of a target that flies away
    Eva::EmRandom m_random170;                // 0x170
    int m_unk180;                             // 0x180
    int m_pad184;
    std::unordered_map<unsigned int, unsigned int> m_hits188;     // 0x188, cleared with the hits of an entry
    std::unordered_map<unsigned int, unsigned int> m_hits1c8;     // 0x1c8
    std::unordered_map<unsigned int, unsigned int> m_hits208;     // 0x208, for the items of type 4
    std::unordered_map<unsigned int, unsigned int> m_hits248;     // 0x248, cleared by StartEntry only
    std::int16_t m_unk288;                    // 0x288, Mob +0x6674
    std::int16_t m_nextEntry28a;              // 0x28a, -1 for none
    int m_unk28c;                             // 0x28c
    signed char m_unk290;                     // 0x290
    int m_fromNet294;                         // 0x294, the values came from another machine
    std::int16_t m_netFlags298;               // 0x298
    Effects m_effects2a0;                     // 0x2a0
    int m_unk2e0;                             // 0x2e0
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
    void StopItem(const BsaEffectItem* item);
    void Finish();
};
static_assert(sizeof(BsaRunner) == 0x2f0, "BsaRunner size");

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
