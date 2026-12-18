#pragma once

#include <cstdint>
#include <list>
#include <string>
#include <vector>

#include "Eva/EmMath.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Battle/Shot/IActor.h"
#include "Game/Vfx/LightContainer.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

namespace Shot {

class Runtime;

// -----------------------------------------------------------------------------
// Shot resource category IDs (stored in Shot::Resource::m_category70).
// Category 3 (skill lookup) is remapped via LookupSkillEntry(id, 0x80000):
//   flags = entry->m_flags0c;
//   if ((flags & 0xf00) == 0)          -> 5 (Super)
//   else sub = ((flags >> 8) & 0xf) - 1;
//        sub == 5                      -> 12 (0xc, Awoken/Special)
//        otherwise                     -> sub + 5 (5..9: Super/Ult/Eva/Blast/Awk)
//   id = entry->m_skillId0a (int16)
// Category 0 resolves to common skill bank ("data/skill/CMN/CMN").
// -----------------------------------------------------------------------------
enum ShotCategory : int {
    SHOT_CATEGORY_CMN    = 0,
    SHOT_CATEGORY_SKILL  = 3,   // Resolved via skill table into 5..9 or 12
    SHOT_CATEGORY_SUPER  = 5,
    SHOT_CATEGORY_ULT    = 6,
    SHOT_CATEGORY_EVA    = 7,
    SHOT_CATEGORY_BLAST  = 8,
    SHOT_CATEGORY_AWOKEN = 9,
    SHOT_CATEGORY_EXTRA  = 12,
};

// Resource async load state (Shot::Resource::m_loadState80).
enum ShotResourceState : int {
    SHOT_RES_UNLOADED = 0,
    SHOT_RES_FILES_REQUESTED = 1,  // Waiting for .shot.eepk, .bsa, _PLAYER.shot.bdm
    SHOT_RES_VFX_LOADING = 2,      // Waiting for Vfx::ObjectResource items + bone indices
    SHOT_RES_READY = 3,            // All assets & node indices resolved
};

// Standard 6 attach bone names on shot EMO models (table at 0x14148a108):
//   0: "ROOT"
//   1: "TRS"
//   2: "NULL_0"
//   3: "NULL_1"
//   4: "NULL_2"
//   5: "NULL_3"
constexpr int kShotBoneCount = 6;
constexpr unsigned int kShotDefaultMaxPerOwner = 36;  // 0x24

int FindBoneIndex(const char* name);        // 0x14025e180
const char* GetBoneName(int index);         // 0x14025e2e0

// Minimal views of binary EEPK container structures parsed by Shot::Resource.
// EEPK file header: +0x0c uint16 container count, +0x10 uint32 table offset (stride 0x30).
struct EepkObjectEntry {
    std::uint8_t m_unk00[3];      // 0x00
    std::uint8_t m_fileCount03;   // 0x03
    std::uint32_t m_typesOff04;   // 0x04 -> uint8_t[m_fileCount03] (0=EMO, 1=EMM, 2=EMB, 3=EMA)
    std::uint32_t m_namesOff08;   // 0x08 -> uint32_t[m_fileCount03] relative char* offsets

    const char* GetFileName(std::uint16_t index) const {
        if (m_namesOff08 == 0 || index >= m_fileCount03) {
            return nullptr;
        }
        const std::uint32_t* table = reinterpret_cast<const std::uint32_t*>(
            reinterpret_cast<const char*>(this) + m_namesOff08);
        const std::uint32_t rel = table[index];
        if (rel == 0) {
            return nullptr;
        }
        return reinterpret_cast<const char*>(this) + rel;
    }

    signed char GetFileType(std::uint16_t index) const {
        if (m_typesOff04 == 0 || index >= m_fileCount03) {
            return -1;
        }
        const std::uint8_t* table = reinterpret_cast<const std::uint8_t*>(
            reinterpret_cast<const char*>(this) + m_typesOff04);
        return static_cast<signed char>(table[index]);
    }
};
static_assert(sizeof(EepkObjectEntry) == 0x0c, "EepkObjectEntry size");

struct EepkContainerHeader {
    std::uint8_t m_unk00[0x1e];         // 0x00
    std::uint16_t m_objectCount1e;      // 0x1e
    std::uint32_t m_objectTableOff20;   // 0x20 -> EepkObjectEntry[m_objectCount1e]
    std::uint8_t m_unk24[0x0c];         // 0x24..0x30

    const EepkObjectEntry* GetObjectEntry(std::uint16_t index) const {
        if (m_objectTableOff20 == 0 || index >= m_objectCount1e) {
            return nullptr;
        }
        const std::uint32_t off = m_objectTableOff20 + static_cast<std::uint32_t>(index) * sizeof(EepkObjectEntry);
        if (off == 0) {
            return nullptr;
        }
        return reinterpret_cast<const EepkObjectEntry*>(reinterpret_cast<const char*>(this) + off);
    }
};
static_assert(sizeof(EepkContainerHeader) == 0x30, "EepkContainerHeader size");

struct EepkFileHeader {
    std::uint8_t m_unk00[0x0c];            // 0x00
    std::uint16_t m_containerCount0c;      // 0x0c
    std::uint16_t m_pad0e;                 // 0x0e
    std::uint32_t m_containerTableOff10;   // 0x10 -> EepkContainerHeader[m_containerCount0c]

    const EepkContainerHeader* GetContainer(std::uint16_t index) const {
        if (m_containerTableOff10 == 0 || index >= m_containerCount0c) {
            return nullptr;
        }
        const std::uint32_t off = m_containerTableOff10 + static_cast<std::uint32_t>(index) * sizeof(EepkContainerHeader);
        if (off == 0) {
            return nullptr;
        }
        return reinterpret_cast<const EepkContainerHeader*>(reinterpret_cast<const char*>(this) + off);
    }
};

// VFX object resource entry stored in Shot::Resource::m_vfxObjects58 (0xb0 bytes).
// Extends Vfx::ObjectResource (0x98 bytes) with 6 resolved EmObject node indices.
struct ShotObjectResource : public Vfx::ObjectResource {
    int m_boneIndices[kShotBoneCount];  // 0x98..0xb0 (ROOT, TRS, NULL_0..NULL_3)
};
static_assert(sizeof(ShotObjectResource) == 0xb0, "ShotObjectResource size");

// -----------------------------------------------------------------------------
// Shot::Resource (0x88 bytes)
// Owns the async-loaded .shot.eepk, .bsa, and _PLAYER.shot.bdm files plus the
// instantiated VFX object resources for one (category, id) projectile bank.
// Consumed by Hit::UnpackNetHitData (+0x48 BSA) and Hit::ResolveBdmFile (+0x50 BDM).
// -----------------------------------------------------------------------------
class Resource {
public:
    Resource();                                                                        // 0x14025e680
    ~Resource();                                                                       // 0x14025e7d0

    void UpdateLoad();                                                                 // 0x14025e900
    void RequestLoad(int category, int id, int loadFlag);                              // 0x14025eae0
    void Release(int force);                                                           // 0x14025eeb0
    void LoadEepkContainer(const EepkContainerHeader* container);                      // 0x14025f020
    int ResolveSkillPath(std::string& outPath, int category, int id, int skillFlag);   // 0x14025f2f0

    std::string m_dirPath00;                       // 0x00..0x1f (directory prefix ending in '/')
    std::string m_unkStr20;                        // 0x20..0x3f
    CharacterFileHandle* m_eepkFile40;             // 0x40 (.shot.eepk)
    CharacterFileHandle* m_bsaFile48;              // 0x48 (.bsa)
    CharacterFileHandle* m_bdmFile50;              // 0x50 (_PLAYER.shot.bdm)
    std::vector<ShotObjectResource> m_vfxObjects58;// 0x58..0x6f
    int m_category70;                              // 0x70 (ShotCategory)
    int m_id74;                                    // 0x74 (resolved skill/bank ID)
    int m_refCount78;                              // 0x78
    int m_loadFlag7c;                              // 0x7c
    int m_loadState80;                             // 0x80 (ShotResourceState 0..3)
    int m_pad84;                                   // 0x84
};
static_assert(sizeof(Resource) == 0x88, "Shot::Resource size");

// Network spawn descriptor passed to Shot::Manager::SpawnNetShot (0x14025d420).
struct ShotNetSpawnPacket {
    std::uint8_t m_unk00[0x08];   // 0x00
    int m_id08;                   // 0x08
    std::uint8_t m_unk0c[0x20];   // 0x0c
    signed char m_category2c;     // 0x2c
    std::uint8_t m_maxPerOwner2d; // 0x2d (0 => default 36 / 0x24)
};

// Hit-reaction packet passed to Shot::Manager::ApplyHitReaction (0x14025d6e0).
struct ShotHitReactionPacket {
    std::uint8_t m_unk00[0x30];   // 0x00
    int m_category30;             // 0x30
    int m_id34;                   // 0x34
    int m_key38;                  // 0x38
};

// Minimal view of Shot::Runtime (0x90 bytes, full implementation in Shot/Runtime TU).
class Runtime {
public:
    explicit Runtime(Resource* resource);                                              // 0x14025f5a0
    ~Runtime();                                                                        // 0x14025f9b0

    void Update(void* arg0, int arg1);                                                 // 0x14025fb50
    void PostUpdate();                                                                 // 0x14025fbe0
    void SpawnShot(int bsaIndex, const Eva::EmVector* pos, const Eva::EmVector* rot,
                   Mob* owner, Mob* target, const Eva::EmMatrix* mat,
                   std::uint16_t flags, int param);                                    // 0x14025fce0
    void SpawnNetShot(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target, int param); // 0x14025fda0
    void CancelByOwner(Mob* owner);                                                    // 0x14025fe10
    IActor* FindActor(Mob* owner, int index);                                          // 0x14025fe90
    IActor* FindActorByKey(Mob* owner, int key);                                       // 0x14025ff40
    unsigned int CountByOwner(Mob* owner);                                             // 0x14025ffe0
    void SetTimeScale(Mob* owner, float scale, float duration);                        // 0x140260060
    void SetSpeedScale(Mob* owner, float scale, float duration);                       // 0x140260100
    void SetFlag(Mob* owner, int flag);                                                // 0x140260320
    void SetAlpha(Mob* owner, float alpha);                                            // 0x1402603b0
    void Init(void* havokWorld);                                                       // 0x140260440
    void SetHavokWorld(void* havokWorld);                                              // 0x1402604b0

    std::uint8_t m_unk00[0x18];   // 0x00
    Resource* m_resource18;       // 0x18
    std::uint8_t m_unk20[0x70];   // 0x20..0x90
};
static_assert(sizeof(Runtime) == 0x90, "Shot::Runtime size");

// -----------------------------------------------------------------------------
// Shot::Manager (0x48 bytes, singleton at 0x14157f960, vtable 0x140f98d70)
// Global coordinator for all loaded BSA/EEPK/BDM shot banks and their active
// Shot::Runtime pools. Enforces the per-owner active shot cap (default 36).
// -----------------------------------------------------------------------------
class Manager : public Singleton<Manager> {
public:
    struct SlotEntry {
        Resource* m_resource;     // 0x00 (+0x10 in std::list node)
        Runtime* m_runtime;       // 0x08 (+0x18 in std::list node)
    };

    Manager();                                                                         // 0x14025d080
    virtual ~Manager() {                                                               // 0x14025d160
        MonitorLock lock(m_lock18);
        for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
            if (it->m_runtime != nullptr) {
                delete it->m_runtime;
                it->m_runtime = nullptr;
            }
            if (it->m_resource != nullptr) {
                delete it->m_resource;
                it->m_resource = nullptr;
            }
        }
        m_entries08.clear();
    }

    void Update(void* arg0, int arg1);                                                 // 0x14025d290
    void PostUpdate();                                                                 // 0x14025d300
    void SpawnShot(int category, int id, int bsaIndex,
                   const Eva::EmVector* pos, const Eva::EmVector* rot,
                   Mob* owner, Mob* target, const Eva::EmMatrix* mat,
                   std::uint16_t flags, int param);                                    // 0x14025d350
    void SpawnNetShot(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target,
                      int param);                                                      // 0x14025d420
    void DestroyRuntimes();                                                            // 0x14025d4d0
    void CancelByOwner(Mob* owner);                                                    // 0x14025d560
    Resource* GetResource(int category, int id);                                       // 0x14025d5b0
    IActor* FindActor(int category, int id, Mob* owner, int index);                    // 0x14025d5c0
    IActor* FindActorByKey(int category, int id, Mob* owner, int key);                 // 0x14025d5f0
    unsigned int CountActiveByOwner(int category, int id, Mob* owner);                 // 0x14025d620
    void ApplyHitReaction(Mob* owner, const ShotHitReactionPacket* pkt);               // 0x14025d6e0
    void SetTimeScale(int category, int id, Mob* owner, float scale, float duration);  // 0x14025d760
    void SetTimeScaleAll(Mob* owner, float scale, float duration);                     // 0x14025d7a0
    void SetSpeedScale(int category, int id, Mob* owner, float scale, float duration); // 0x14025d810
    void SetFlagAll(Mob* owner, int flag);                                             // 0x14025d850
    int IsAllLoaded() const;                                                           // 0x14025d8c0
    void UpdateLoad();                                                                 // 0x14025d8f0
    void RequestLoad(int category, int id, int loadFlag);                              // 0x14025d960
    void SetAlphaAll(Mob* owner, float alpha);                                         // 0x14025dae0
    void ReleaseResource(int category, int id);                                        // 0x14025db50
    void ClearAll();                                                                   // 0x14025dca0
    void CreateRuntimes(void* havokWorld);                                             // 0x14025dd80
    void SetHavokWorld(void* havokWorld);                                              // 0x14025de80

    Resource* FindResource(int category, int id) const;                                // 0x14025ded0
    Runtime* FindRuntime(int category, int id) const;                                  // 0x14025df70

    std::list<SlotEntry> m_entries08;  // 0x08..0x17
    Monitor m_lock18;                  // 0x18..0x3f
    int m_unk40;                       // 0x40
    int m_pad44;                       // 0x44
};
static_assert(sizeof(Manager) == 0x48, "Shot::Manager size");

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
