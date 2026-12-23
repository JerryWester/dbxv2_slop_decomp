#include "XG/Heap.h"
#include "Game/Demo/Effects.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Demo/FileName.h"
#include "Game/Vfx/Manager.h"
#include <string.h>

// The game calls these two and expands the copy in GetName.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);  // 0x140041b20
extern template void basic_string<char>::_Tidy_deallocate();                           // 0x140041a50
}

unsigned int sub_1402b9970();  // installed content level
int sub_1403f7800();           // asks for the level too

namespace XG { namespace Game {
namespace Common {
// Stage table, 73 entries; only the first member, the name, is read here.
struct StageName {
    const char* name;
    unsigned char unknown08[0x20];
};
extern const StageName g_140fa74b8[];
}

namespace Demo {

extern void* g_1415681c0;                      // the battle, null outside of one
// How the battle is set up; only the session is read here.
struct BattleSetup {
    unsigned char unknown00[0x10];
    Battle::Core::MainSystemSession m_session10;
};
extern BattleSetup* g_14157f2b8;
const void* sub_140263180(int skill, unsigned int flags);

namespace {
// These two get the Vfx::Manager as well, but lie far from its code; whose
// functions they are is not known.
struct ManagerBattleFiles {
    void sub_14026fca0(int count);
    void sub_14026fdb0(int count);
};
inline ManagerBattleFiles* BattleFiles(Vfx::Manager* manager) { return reinterpret_cast<ManagerBattleFiles*>(manager); }

enum {
    // Kinds of effect files. GUESS: names.
    kKindCommon = 0,
    kKindStage = 1,
    kKindChara = 2,
    kKindSkill = 3,
    kKindDemo = 4,
    kKindStage2 = 11,

    kStageNum = 73,
    kStageLobby = 42,  // "NLBY"
    kPlayerNum = 14,
    kSkillNum = 9,
    kCommonNum = 10,
    kSkillHasFile = 0x40000
};

// The common files that this version has.
inline int GetCommonPacks() {
    if (sub_1402b9970() < 7) return 7;
    return sub_1402b9970() < 0x27 ? 0x47 : 0x247;
}
}  // namespace

Effects::Effects() : m_loaded(0), m_singletons(nullptr) {
    Clear();
    CreateManager();
}

inline void Effects::Clear() {
    m_stage = -1;
    for (int i = 0; i < sizeof(m_extras) / sizeof(m_extras[0]); ++i) m_extras[i] = -1;
}

inline void Effects::CreateManager() {
    if (Vfx::Manager::GetInstancePtr() != nullptr) return;
    if (m_singletons != nullptr) {
        delete m_singletons;
        m_singletons = nullptr;
    }
    SingletonObjList* singletons = new (nullptr, -1, nullptr) SingletonObjList(32);
    m_singletons = singletons;
    if (singletons != nullptr) {
        singletons->push_back(
            new (nullptr, -1, nullptr) SingletonObj<Vfx::Manager>(new (nullptr, -1, nullptr) Vfx::Manager()));
    }
}

Effects::~Effects() {
    if (m_singletons != nullptr) {
        if (Vfx::Manager* manager = Vfx::Manager::GetInstancePtr()) manager->Func39D0(-1);
    }
    Release();
    if (m_singletons != nullptr) {
        delete m_singletons;
        m_singletons = nullptr;
    }
}

void Effects::StopOwner(Vfx::IVfxOwner* owner, unsigned int mask, int mode) {
    if (owner == nullptr) return;
    if (Vfx::Manager* manager = Vfx::Manager::GetInstancePtr()) manager->Func963930(owner, mask, mode);
}

void Effects::ResetOwner(Vfx::IVfxOwner* owner) {
    if (owner == nullptr) return;
    if (Vfx::Manager* manager = Vfx::Manager::GetInstancePtr()) manager->Func963A60(owner);
}

std::string Effects::GetName() {
    return m_name;
}

int Effects::IsReady() {
    if (m_loaded) {
        if (Vfx::Manager* manager = Vfx::Manager::GetInstancePtr()) {
            manager->Update();
            if (!manager->IsAllReady()) return 0;
        }
    }
    return 1;
}

void Effects::Load(const FileHeader* file) {
    if (file == nullptr || m_loaded) return;
    const FileRecord* record = static_cast<const FileRecord*>(file->GetSection30());
    if (record == nullptr) return;
    const char* texts = reinterpret_cast<const char*>(file);
    const char* name = GetName30(record, texts);
    if (name != nullptr && strcmp(name, "-noload") == 0) return;

    if (Vfx::Manager* manager = Vfx::Manager::GetInstancePtr()) {
        if (const char* stage = GetName08(record, texts)) {
            for (int i = 0; i < kStageNum; ++i) {
                if (strcmp(Common::g_140fa74b8[i].name, stage) == 0) {
                    m_stage = i;
                    break;
                }
            }
        }
        for (int i = 0; i < sizeof(m_extras) / sizeof(m_extras[0]); ++i) {
            const char* stage = GetName48(record, texts, i);
            if (stage == nullptr) continue;
            for (int j = 0; j < kStageNum; ++j) {
                if (strcmp(Common::g_140fa74b8[j].name, stage) == 0) {
                    m_extras[i] = j;
                    break;
                }
            }
        }

        const int packs = GetCommonPacks();
        for (int i = 0; i < kCommonNum; ++i) {
            if (packs & (1 << i)) manager->Request(kKindCommon, i, 0, 1, 1);
        }
        if (sub_1403f7800() && m_stage == kStageLobby) manager->Request(kKindCommon, 5, 0, 1, 1);
        BattleFiles(manager)->sub_14026fca0(11);
        if (m_stage >= 0) {
            manager->Request(kKindStage, m_stage, 0, 0, 1);
            manager->Request(kKindStage2, m_stage, 0, 1, 1);
        }
        for (int i = 0; i < sizeof(m_extras) / sizeof(m_extras[0]); ++i) {
            const int stage = m_extras[i];
            if (stage >= 0) {
                manager->Request(kKindStage, stage, 0, 0, 1);
                manager->Request(kKindStage2, stage, 0, 1, 1);
            }
        }
        if (g_1415681c0 != nullptr) {
            const BattleSetup* setup = g_14157f2b8;
            for (int i = 0; i < kPlayerNum; ++i) {
                if (setup->m_session10.m_players64[i].m_chara00 < 0) continue;
                manager->Request(kKindChara, setup->m_session10.m_players64[i].m_chara00, 0, 1, 1);
                for (int j = 0; j < kSkillNum; ++j) {
                    const int skill = setup->m_session10.m_players64[i].m_skills34[j];
                    if (sub_140263180(skill, kSkillHasFile)) manager->Request(kKindSkill, skill, 0, 1, 1);
                }
            }
        }
        manager->Request(kKindDemo, 0, 0, 1, 1);
        if (const char* demo = GetName30(record, texts)) {
            manager->RequestByName(kKindDemo, demo, 0, 1, 1);
            m_name = demo;
        }
    }
    m_loaded = 1;
}

void Effects::Release() {
    if (!m_loaded) return;
    if (Vfx::Manager* manager = Vfx::Manager::GetInstancePtr()) {
        const int packs = GetCommonPacks();
        for (int i = 0; i < kCommonNum; ++i) {
            if (packs & (1 << i)) manager->Unload(kKindCommon, i, true);
        }
        if (sub_1403f7800() && m_stage == kStageLobby) manager->Unload(kKindCommon, 5, true);
        BattleFiles(manager)->sub_14026fdb0(11);
        if (m_stage >= 0) {
            manager->Unload(kKindStage, m_stage, true);
            manager->Unload(kKindStage2, m_stage, true);
        }
        for (int i = 0; i < sizeof(m_extras) / sizeof(m_extras[0]); ++i) {
            const int stage = m_extras[i];
            if (stage >= 0) {
                manager->Unload(kKindStage, stage, true);
                manager->Unload(kKindStage2, stage, true);
            }
        }
        const BattleSetup* setup = g_14157f2b8;
        if (g_1415681c0 != nullptr) {
            for (int i = 0; i < kPlayerNum; ++i) {
                if (setup->m_session10.m_players64[i].m_chara00 < 0) continue;
                manager->Unload(kKindChara, setup->m_session10.m_players64[i].m_chara00, true);
                for (int j = 0; j < kSkillNum; ++j) {
                    const int skill = setup->m_session10.m_players64[i].m_skills34[j];
                    if (sub_140263180(skill, kSkillHasFile)) manager->Unload(kKindSkill, skill, false);
                }
            }
        }
        manager->Unload(kKindDemo, 0, true);
        if (m_name.size() > 0) manager->UnloadByName(kKindDemo, m_name.c_str());
    }
    m_loaded = 0;
    m_name.clear();
    Clear();
}
}}}
