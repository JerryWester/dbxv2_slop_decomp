#include "Game/Common/CmnDemoActor.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaParamFiles.h"
#include "Game/Common/JobManager.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/SystemResourceManager.h"
#include "Job/Functor.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Common {
// Pointer-only owned objects: their concrete types and sizes stay unknown.
struct DemoActorOwnedView { virtual ~DemoActorOwnedView(); };
// The external Helper lifetime call is 0x140046b80 here; its folded map
// label names CSysMsgListenerList. No provider body read or map rename.

CmnDemoActor::CmnDemoActor(int slot)
    : m_chara28(nullptr), m_resource30(nullptr), m_unknown40(nullptr),
      m_ownership48(0), m_unknown50(nullptr), m_startFrame58(0.0f),
      m_avatar5c(0), m_isLoaded60(0), m_unknown64(0), m_unknownb8(nullptr) {
    m_slot20 = slot;
    m_unknown38 = -1;
    m_unknown3c = -1;
    for (unsigned int i = 0; i < 10; ++i) m_owned68[i] = nullptr;
}

Job::HandlePrefix* CmnDemoActor::RegisterJob(int section, JobCallback callback, void* owner) {
    return RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(section)), this,
                           callback, owner);
}

IChara* CmnDemoActor::GetChara() {
    if (m_isLoaded60) return m_chara28;
    return nullptr;
}

int CmnDemoActor::IsLoaded() { return m_isLoaded60; }

void CmnDemoActor::SetUnknown64() { m_unknown64 = 1; }

void CmnDemoActor::sub_1402b3170() {
    if (m_ownership48 != 1) {
        if (m_chara28) m_chara28->vf169();
        if (m_chara28) {
            delete m_chara28;
            m_chara28 = nullptr;
        }
        if (m_resource30) m_resource30->Unload();
        if (m_resource30) {
            delete m_resource30;
            m_resource30 = nullptr;
        }
    }
    for (unsigned int i = 0; i < 10; ++i) {
        if (m_owned68[i]) {
            delete m_owned68[i];
            m_owned68[i] = nullptr;
        }
    }
    m_chara28 = nullptr;
    m_resource30 = nullptr;
    m_isLoaded60 = 0;
    m_unknown64 = 0;
    if (m_avatar5c > 0) {
        AvatarDataManager::GetInstancePtr()->RemoveEntry(m_avatar5c);
        m_avatar5c = 0;
    }
}

void CmnDemoActor::PlayMotion(int motion, int id, float) {
    m_chara28->vf21(motion, id, m_startFrame58, 0);
}

// Starts the motion over once it has finished.
void CmnDemoActor::Update(float elapsed) {
    m_chara28->vf01(elapsed, 0);
    const int index = m_chara28->vf162();
    const CharaAnimation* animation = m_chara28->vf104(-1);
    if (animation != nullptr) {
        const int id = animation->m_play.id;
        if (m_chara28->vf104(index)->m_flagsa4 & CharaAnimation::FLAG_FINISHED) m_chara28->vf21(index, id, m_startFrame58, 0);
    }
}

// Waits for the files and hands the motions to the character.
void CmnDemoActor::JobWaitLoad(Job::HandlePrefix* job) {
    m_resource30->Poll();
    if (m_resource30->m_state16c != CharaResourceBase::STATE_LOADED) return;
    if (m_resource30->Func8090(5) != nullptr) m_chara28->vf24(5, m_resource30->Func8090(5));
    if (m_resource30->Func8090(10) != nullptr) m_chara28->vf24(10, m_resource30->Func8090(10));
    if (m_resource30->Func8090(11) != nullptr) m_chara28->vf24(11, m_resource30->Func8090(11));
    if (m_resource30->Func8090(9) != nullptr) m_chara28->vf24(9, m_resource30->Func8090(9));
    m_chara28->vf23();
    m_isLoaded60 = 1;
    Remove(job);
}

// The motions all characters share and those of this one.
void CmnDemoActor::SetMotionFiles(const CharaResourceParam* param) {
    const CharaModelSpecFile* table = reinterpret_cast<const CharaModelSpecFile*>(g_mob_files->GetFile(0));
    std::string path("data/chara/CMN/CMN.ean");
    m_resource30->SetFile(0, path.c_str(), 0x80);
    char name[0x80];
    if (GetCharaFilePath(table, param->m_chara00, CharaModelSpec::FILE_EAN, name) != nullptr) {
        m_resource30->SetFile(5, name, 0x80);
    }
    if (GetCharaFilePath(table, param->m_chara00, CharaModelSpec::FILE_FCE_EAN, name) != nullptr) {
        m_resource30->SetFile(10, name, 0x80);
    }
    if (GetCharaFilePath(table, param->m_chara00, CharaModelSpec::FILE_EAN_4, name) != nullptr) {
        m_resource30->SetFile(11, name, 0x80);
    }
    std::string tail("data/chara/CMN/CMN.tal.ean");
    m_resource30->SetFile(9, tail.c_str(), 0x80);
}

} } }
