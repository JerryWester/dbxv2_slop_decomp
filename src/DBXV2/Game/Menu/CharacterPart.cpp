#include "XG/Heap.h"
#include "Game/Menu/CharacterPart.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/ModelPartResource.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {

inline void Helper::Remove(HandlePrefix* handle) {
    handle->Detach();
    m_jobs.remove(handle);
}

}  // namespace Job

namespace Game {
namespace Menu {

inline void CharacterPart::Entry::Release() {
    for (int i = 0; i < SLOT_NUM; ++i) {
        if (m_resources00[i] != nullptr) {
            m_resources00[i]->Release();
            if (m_resources00[i] != nullptr) {
                delete m_resources00[i];
                m_resources00[i] = nullptr;
            }
            m_costumes10[i] = -1;
        }
    }
    m_taken18 = -1;
}

CharacterPart::CharacterPart() : m_data18(nullptr), m_job38(nullptr) {
    m_entries20.resize(PART_NUM);
}

Common::ModelPartResource* CharacterPart::Take(int part, int costume) {
    if (m_data18 == nullptr) return nullptr;
    Entry& entry = m_entries20[part];
    if (costume < 0) return nullptr;
    Common::ModelPartResource* result = nullptr;
    for (int i = 0; i < SLOT_NUM; ++i) {
        if (entry.m_costumes10[i] == costume) {
            if (entry.m_taken18 == i) break;
            if (entry.m_resources00[i] != nullptr && entry.m_resources00[i]->IsReady()) {
                result = entry.m_resources00[i];
                entry.m_taken18 = i;
            }
        }
    }
    return result;
}

void CharacterPart::ResetTaken(int part) {
    if (m_data18 != nullptr) m_entries20[part].m_taken18 = -1;
}

void CharacterPart::Release() {
    if (m_job38 != nullptr) {
        Remove(m_job38);
        m_job38 = nullptr;
    }
    for (int i = 0; i < PART_NUM; ++i) m_entries20[i].Release();
    m_data18 = nullptr;
}

void CharacterPart::Create(int is_updated) {
    Release();
    if (is_updated) {
        m_job38 = RegisterJobImpl(
            reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(2)), this,
            &CharacterPart::Update, this);
    }
}

int CharacterPart::IsReady(int part) {
    if (m_data18 != nullptr) {
        Entry& entry = m_entries20[part];
        for (std::ptrdiff_t i = 0; i < SLOT_NUM; ++i) {
            if (entry.m_costumes10[i] >= 0 && entry.m_resources00[i] != nullptr && !entry.m_resources00[i]->IsReady()) {
                return 0;
            }
        }
    }
    return 1;
}

int CharacterPart::Load(int part, int costume, int quality) {
    if (costume < 0) return 0;
    if ((quality & QUALITY_NO_ARMS) && part >= 1 && part <= 4) return 0;
    if (m_data18 == nullptr) return 0;
    const Common::CharaDataPartSet* set = m_data18->GetPartSet(costume);
    if (set == nullptr) return 0;
    const Common::CharaDataPart* data = set->GetPart(part);
    if (data == nullptr) return 0;
    Entry& entry = m_entries20[part];
    for (int i = 0; i < SLOT_NUM; ++i) {
        if (entry.m_costumes10[i] == costume) return 0;
    }
    Common::ModelPartResource* resource = nullptr;
    for (int i = 0; i < SLOT_NUM; ++i) {
        if (entry.m_taken18 != i) {
            if (entry.m_resources00[i] != nullptr) {
                entry.m_resources00[i]->Release();
                if (entry.m_resources00[i] != nullptr) {
                    delete entry.m_resources00[i];
                    entry.m_resources00[i] = nullptr;
                }
            }
            resource = XG_NEW Common::ModelPartResource();
            entry.m_resources00[i] = resource;
            entry.m_costumes10[i] = costume;
            break;
        }
    }
    resource->Load(part, reinterpret_cast<const Common::ModelPartData*>(data), quality, 0x80);
    return 1;
}

void CharacterPart::SetData(const Common::CharaDataFile* data) {
    if (m_data18 != nullptr && data != nullptr && m_data18->unk2c == data->unk2c && m_data18->unk2d == data->unk2d) {
        return;
    }
    for (int i = 0; i < PART_NUM; ++i) m_entries20[i].Release();
    m_data18 = data;
}

void CharacterPart::Update(Job::HandlePrefix* job) {
    CharacterPart* target = static_cast<CharacterPart*>(job->GetTarget());
    if (target == nullptr) return;
    Common::GetFrameDelta();
    for (int i = 0; i < PART_NUM; ++i) {
        if (target->m_data18 == nullptr) continue;
        Entry& entry = target->m_entries20[i];
        for (int j = 0; j < SLOT_NUM; ++j) {
            Common::ModelPartResource* resource = entry.m_resources00[j];
            if (resource != nullptr) {
                resource->Update();
                if (!resource->IsReady()) break;
            }
        }
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
