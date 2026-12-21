#include "Game/Battle/Shot/Manager.h"

#include "Eva/EmObject.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Battle {

// External battle/skill helpers referenced by Shot::Manager and Shot::Resource.
struct SkillTableEntry {
    std::uint8_t m_unk00[0x0a];   // 0x00
    std::int16_t m_skillId0a;     // 0x0a
    std::uint32_t m_flags0c;      // 0x0c (bits 8..11: skill bank sub-type)
};

struct HavokWorldHolder {
    std::uint8_t m_unk00[0x70];   // 0x00
    void* m_world70;              // 0x70
};

struct BattleManagerShotView {
    std::uint8_t m_unk00[0x4a68]; // 0x00
    void* m_stagePhysics4a68;     // 0x4a68
};

extern BattleManagerShotView* g_battleManagerShotView;        // 0x1415681c0
extern HavokWorldHolder** g_havokWorldBegin;                  // 0x141587a58
extern HavokWorldHolder** g_havokWorldEnd;                    // 0x141587a60

extern void InitShotBdmData(const void* bdmData);             // 0x140196150
extern const SkillTableEntry* LookupSkillEntry(int id, int flag); // 0x140263180
extern void FormatSkillPath(const SkillTableEntry* entry, char* outDir, char* outName); // 0x140262520

namespace Shot {

namespace {

const char* s_shotBoneNames[kShotBoneCount] = {
    "ROOT",
    "TRS",
    "NULL_0",
    "NULL_1",
    "NULL_2",
    "NULL_3",
};

inline void ResolveSkillCategoryAndId(int& category, int& id) {
    if (category == SHOT_CATEGORY_SKILL) {
        const SkillTableEntry* entry = LookupSkillEntry(id, 0x80000);
        if (entry != nullptr) {
            unsigned int flags = entry->m_flags0c;
            int sub;
            if ((flags & 0xf00u) == 0u) {
                sub = 0;
            } else {
                sub = static_cast<int>(((flags >> 8) & 0xfu) - 1u);
            }
            category = (sub == 5) ? SHOT_CATEGORY_EXTRA : (sub + 5);
            id = static_cast<int>(entry->m_skillId0a);
        }
    }
}

inline IActor* FindActorByKeyHelper(const Manager* mgr, int category, int id, Mob* owner, int key) {
    Runtime* rt = mgr->FindRuntime(category, id);
    if (rt == nullptr) {
        return nullptr;
    }
    return rt->FindActorByKey(owner, key);
}

}  // namespace

// 0x14025d080
Manager::Manager()
    : m_entries08(),
      m_lock18(0),
      m_unk40(0) {
}

// 0x14025d290
void Manager::Update(void* arg0, int arg1) {
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            it->m_runtime->Update(arg0, arg1);
        }
    }
}

// 0x14025d300
void Manager::PostUpdate() {
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            it->m_runtime->PostUpdate();
        }
    }
}

// 0x14025d350
Actor* Manager::SpawnShot(int category, int id, int bsaIndex,
                        const Eva::EmVector* pos, const Eva::EmVector* rot,
                        Mob* owner, Mob* target, const Eva::EmMatrix* mat,
                        std::uint16_t flags, int param) {
    Runtime* rt = FindRuntime(category, id);
    if (rt == nullptr) {
        return nullptr;
    }
    if (rt->CountByOwner(owner) >= kShotDefaultMaxPerOwner) {
        IActor* oldest = rt->FindActor(owner, 0);
        if (oldest != nullptr) {
            oldest->vf01(owner, 0);
        }
    }
    return rt->SpawnShot(bsaIndex, pos, rot, owner, target, mat, flags, param);
}

// 0x14025d420
void Manager::SpawnNetShot(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target, int param) {
    Runtime* rt = FindRuntime(static_cast<int>(pkt->m_category2c), pkt->m_id08);
    if (rt == nullptr) {
        return;
    }
    unsigned char maxCap = pkt->m_maxPerOwner2d;
    if (maxCap == 0) {
        maxCap = static_cast<unsigned char>(kShotDefaultMaxPerOwner);
    }
    if (rt->CountByOwner(owner) >= static_cast<unsigned int>(maxCap)) {
        IActor* oldest = rt->FindActor(owner, 0);
        if (oldest != nullptr) {
            oldest->vf01(owner, 0);
        }
    }
    rt->SpawnNetShot(pkt, owner, target, param);
}

// 0x14025d4d0
void Manager::DestroyRuntimes() {
    MonitorLock lock(m_lock18);
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            delete it->m_runtime;
            it->m_runtime = nullptr;
        }
    }
}

// 0x14025d560
void Manager::CancelByOwner(Mob* owner) {
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            it->m_runtime->CancelByOwner(owner);
        }
    }
}

// 0x14025d5b0
Resource* Manager::GetResource(int category, int id) {
    return FindResource(category, id);
}

// 0x14025d5c0
IActor* Manager::FindActor(int category, int id, Mob* owner, int index) {
    Runtime* rt = FindRuntime(category, id);
    if (rt == nullptr) {
        return nullptr;
    }
    return rt->FindActor(owner, index);
}

// 0x14025d5f0
IActor* Manager::FindActorByKey(int category, int id, Mob* owner, int key) {
    Runtime* rt = FindRuntime(category, id);
    if (rt == nullptr) {
        return nullptr;
    }
    return rt->FindActorByKey(owner, key);
}

// 0x14025d620
unsigned int Manager::CountActiveByOwner(int category, int id, Mob* owner) {
    ResolveSkillCategoryAndId(category, id);
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        Runtime* rt = it->m_runtime;
        if (rt != nullptr && rt->m_resource18 != nullptr &&
            rt->m_resource18->m_category70 == category &&
            rt->m_resource18->m_id74 == id) {
            return rt->CountByOwner(owner);
        }
    }
    return 0;
}

// 0x14025d6e0
void Manager::ApplyHitReaction(Mob* owner, const ShotHitReactionPacket* pkt) {
    if (owner == nullptr || pkt == nullptr) {
        return;
    }
    IActor* actor = FindActorByKeyHelper(this, pkt->m_category30, pkt->m_id34, owner, pkt->m_key38);
    if (actor == nullptr) {
        return;
    }
    if (actor->vf14() != 0) {
        actor->vf38(pkt);
    }
}

// 0x14025d760
void Manager::SetTimeScale(int category, int id, Mob* owner, float scale, float duration) {
    Runtime* rt = FindRuntime(category, id);
    if (rt != nullptr) {
        rt->SetTimeScale(owner, scale, duration);
    }
}

// 0x14025d7a0
void Manager::SetTimeScaleAll(Mob* owner, float scale, float duration) {
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            it->m_runtime->SetTimeScale(owner, scale, duration);
        }
    }
}

// 0x14025d810
void Manager::SetSpeedScale(int category, int id, Mob* owner, float scale, float duration) {
    Runtime* rt = FindRuntime(category, id);
    if (rt != nullptr) {
        rt->SetSpeedScale(owner, scale, duration);
    }
}

// 0x14025d850
void Manager::SetFlagAll(Mob* owner, int flag) {
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            it->m_runtime->SetFlag(owner, flag);
        }
    }
}

// 0x14025d8c0
int Manager::IsAllLoaded() const {
    for (std::list<SlotEntry>::const_iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_resource->m_loadState80 != SHOT_RES_READY) {
            return 0;
        }
    }
    return 1;
}

// 0x14025d8f0
void Manager::UpdateLoad() {
    MonitorLock lock(m_lock18);
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        it->m_resource->UpdateLoad();
    }
}

// 0x14025d960
void Manager::RequestLoad(int category, int id, int loadFlag) {
    MonitorLock lock(m_lock18);
    int resolvedCategory = category;
    int resolvedId = id;
    ResolveSkillCategoryAndId(resolvedCategory, resolvedId);

    Resource* res = nullptr;
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_resource->m_category70 == resolvedCategory &&
            it->m_resource->m_id74 == resolvedId) {
            res = it->m_resource;
            break;
        }
    }
    if (res == nullptr) {
        res = XG_NEW Resource();
        if (res == nullptr) {
            return;
        }
        SlotEntry slot;
        slot.m_resource = res;
        slot.m_runtime = nullptr;
        m_entries08.push_back(slot);
    }
    res->RequestLoad(category, id, loadFlag);
}

// 0x14025dae0
void Manager::SetAlphaAll(Mob* owner, float alpha) {
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            it->m_runtime->SetAlpha(owner, alpha);
        }
    }
}

// 0x14025db50
void Manager::ReleaseResource(int category, int id) {
    MonitorLock lock(m_lock18);
    ResolveSkillCategoryAndId(category, id);
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        Resource* res = it->m_resource;
        if (res->m_category70 == category && res->m_id74 == id) {
            res->Release(0);
            if (res->m_loadState80 == SHOT_RES_UNLOADED) {
                if (it->m_runtime != nullptr) {
                    delete it->m_runtime;
                    it->m_runtime = nullptr;
                }
                if (it->m_resource != nullptr) {
                    delete it->m_resource;
                    it->m_resource = nullptr;
                }
                m_entries08.erase(it);
            }
            break;
        }
    }
}

// 0x14025dca0
void Manager::ClearAll() {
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

// 0x14025dd80
void Manager::CreateRuntimes(void* havokWorld) {
    MonitorLock lock(m_lock18);
    if (havokWorld == nullptr) {
        if (g_battleManagerShotView->m_stagePhysics4a68 != nullptr) {
            int count = static_cast<int>(g_havokWorldEnd - g_havokWorldBegin);
            if (count > 0 && g_havokWorldBegin[0] != nullptr) {
                havokWorld = g_havokWorldBegin[0]->m_world70;
            } else {
                havokWorld = nullptr;
            }
        }
    }
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        Runtime* rt = it->m_runtime;
        if (rt == nullptr) {
            Resource* res = it->m_resource;
            rt = XG_NEW Runtime(res);
            it->m_runtime = rt;
            if (rt == nullptr) {
                break;
            }
        }
        rt->Init(havokWorld);
    }
}

// 0x14025de80
void Manager::SetHavokWorld(void* havokWorld) {
    for (std::list<SlotEntry>::iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        if (it->m_runtime != nullptr) {
            it->m_runtime->SetHavokWorld(havokWorld);
        }
    }
}

// 0x14025ded0
Resource* Manager::FindResource(int category, int id) const {
    ResolveSkillCategoryAndId(category, id);
    for (std::list<SlotEntry>::const_iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        Resource* res = it->m_resource;
        if (res->m_category70 == category && res->m_id74 == id) {
            return res;
        }
    }
    return nullptr;
}

// 0x14025df70
Runtime* Manager::FindRuntime(int category, int id) const {
    ResolveSkillCategoryAndId(category, id);
    for (std::list<SlotEntry>::const_iterator it = m_entries08.begin(); it != m_entries08.end(); ++it) {
        Runtime* rt = it->m_runtime;
        if (rt != nullptr && rt->m_resource18 != nullptr &&
            rt->m_resource18->m_category70 == category &&
            rt->m_resource18->m_id74 == id) {
            return rt;
        }
    }
    return nullptr;
}

// 0x14025e180
int FindBoneIndex(const char* name) {
    std::string target(name);
    for (int i = 0; i < kShotBoneCount; ++i) {
        if (target.compare(s_shotBoneNames[i]) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x14025e2e0
const char* GetBoneName(int index) {
    return s_shotBoneNames[index];
}

// 0x14025e680
Resource::Resource()
    : m_dirPath00(),
      m_unkStr20(),
      m_eepkFile40(nullptr),
      m_bsaFile48(nullptr),
      m_bdmFile50(nullptr),
      m_vfxObjects58(),
      m_category70(0),
      m_id74(0),
      m_refCount78(0),
      m_loadFlag7c(0),
      m_loadState80(SHOT_RES_UNLOADED) {
}

// 0x14025e7d0
Resource::~Resource() {
    Release(1);
}

// 0x14025e900
void Resource::UpdateLoad() {
    switch (m_loadState80) {
    case SHOT_RES_FILES_REQUESTED: {
        if (m_eepkFile40 == nullptr || m_eepkFile40->IsLoaded() == 0) {
            return;
        }
        if (m_bsaFile48 != nullptr && m_bsaFile48->IsLoaded() == 0) {
            return;
        }
        if (m_bdmFile50 != nullptr && m_bdmFile50->IsLoaded() == 0) {
            return;
        }
        const EepkFileHeader* eepk = static_cast<const EepkFileHeader*>(m_eepkFile40->GetData());
        for (std::uint16_t i = 0; i < eepk->m_containerCount0c; ++i) {
            LoadEepkContainer(eepk->GetContainer(i));
        }
        if (m_bdmFile50 != nullptr) {
            InitShotBdmData(m_bdmFile50->GetData());
        }
        m_loadState80 = SHOT_RES_VFX_LOADING;
        break;
    }
    case SHOT_RES_VFX_LOADING: {
        for (std::vector<ShotObjectResource>::iterator it = m_vfxObjects58.begin();
             it != m_vfxObjects58.end(); ++it) {
            it->Update();
        }
        for (std::vector<ShotObjectResource>::iterator it = m_vfxObjects58.begin();
             it != m_vfxObjects58.end(); ++it) {
            if (it->IsReady() == 0) {
                return;
            }
        }
        for (std::vector<ShotObjectResource>::iterator it = m_vfxObjects58.begin();
             it != m_vfxObjects58.end(); ++it) {
            it->Init();
            if (it->m_object != nullptr) {
                it->m_boneIndices[0] = 0;
                for (int i = 1; i < kShotBoneCount; ++i) {
                    it->m_boneIndices[i] = it->m_object->SearchNodeIndex(GetBoneName(i));
                }
            }
        }
        m_loadState80 = SHOT_RES_READY;
        break;
    }
    default:
        break;
    }
}

// 0x14025eae0
void Resource::RequestLoad(int category, int id, int loadFlag) {
    if (m_eepkFile40 == nullptr) {
        std::string basePath;
        if (ResolveSkillPath(basePath, category, id, 0x80000) == 0) {
            return;
        }

        std::string eepkPath;
        if (ResolveSkillPath(eepkPath, category, id, 0x1000000) == 0) {
            eepkPath = "data/skill/CMN/";
            eepkPath += "CMN";
            m_dirPath00 = "data/skill/CMN/";
        }
        eepkPath += ".shot.eepk";
        m_eepkFile40 = Common::RequestFile(eepkPath.c_str(), 1, 0x80);

        std::string bsaPath = basePath;
        bsaPath += ".bsa";
        m_bsaFile48 = Common::RequestFile(bsaPath.c_str(), 1, 0x80);

        std::string bdmPath = basePath;
        bdmPath += "_PLAYER.shot.bdm";
        m_bdmFile50 = Common::RequestFile(bdmPath.c_str(), 1, 0x80);

        m_loadState80 = SHOT_RES_FILES_REQUESTED;
    }
    ++m_refCount78;
    m_loadFlag7c = loadFlag;
}

// 0x14025eeb0
void Resource::Release(int force) {
    --m_refCount78;
    if (force == 0 && m_refCount78 > 0) {
        return;
    }
    for (std::vector<ShotObjectResource>::iterator it = m_vfxObjects58.begin();
         it != m_vfxObjects58.end(); ++it) {
        it->Release();
    }
    m_vfxObjects58.clear();

    Common::ReleaseFile(m_eepkFile40);
    m_eepkFile40 = nullptr;
    Common::ReleaseFile(m_bsaFile48);
    m_bsaFile48 = nullptr;
    Common::ReleaseFile(m_bdmFile50);
    m_bdmFile50 = nullptr;

    m_dirPath00.clear();
    m_refCount78 = 0;
    m_loadState80 = SHOT_RES_UNLOADED;
}

// 0x14025f020
void Resource::LoadEepkContainer(const EepkContainerHeader* container) {
    m_vfxObjects58.resize(container->m_objectCount1e);
    for (std::uint16_t i = 0; i < container->m_objectCount1e; ++i) {
        const EepkObjectEntry* entry = container->GetObjectEntry(i);
        int nextMotionSlot = 3;
        for (std::uint16_t j = 0; j < entry->m_fileCount03; ++j) {
            std::string path = m_dirPath00;
            path += entry->GetFileName(j);
            int slotType = -1;
            switch (entry->GetFileType(j)) {
            case 0:
                slotType = 0;
                break;
            case 1:
                slotType = 1;
                break;
            case 2:
                slotType = 2;
                break;
            case 3:
                slotType = nextMotionSlot++;
                break;
            default:
                break;
            }
            if (slotType >= 0) {
                m_vfxObjects58[i].Request(path.c_str(), slotType);
            }
        }
    }
}

// 0x14025f2f0
int Resource::ResolveSkillPath(std::string& outPath, int category, int id, int skillFlag) {
    if (category == SHOT_CATEGORY_CMN) {
        outPath = "data/skill/CMN/";
        outPath += "CMN";
        m_category70 = SHOT_CATEGORY_CMN;
    } else if (category == SHOT_CATEGORY_SKILL) {
        const SkillTableEntry* entry = LookupSkillEntry(id, skillFlag);
        if (entry == nullptr) {
            return 0;
        }
        char nameBuf[0x10];
        char dirBuf[0x80];
        FormatSkillPath(entry, dirBuf, nameBuf);
        outPath = dirBuf;
        outPath += nameBuf;
        unsigned int flags = entry->m_flags0c;
        int sub;
        if ((flags & 0xf00u) == 0u) {
            sub = 0;
        } else {
            sub = static_cast<int>(((flags >> 8) & 0xfu) - 1u);
        }
        m_category70 = (sub == 5) ? SHOT_CATEGORY_EXTRA : (sub + 5);
        id = static_cast<int>(entry->m_skillId0a);
    }
    m_id74 = id;
    m_dirPath00 = outPath;
    std::size_t slashPos = m_dirPath00.rfind("/");
    if (slashPos != std::string::npos) {
        m_dirPath00.erase(slashPos + 1);
    }
    return 1;
}

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
