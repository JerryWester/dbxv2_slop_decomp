#include "Game/Common/ModelPartSet.h"
#include <cstring>
#include "Eva/Model.h"
#include "Eva/Skeleton.h"
#include "XG/Heap.h"

namespace std {
extern template list<XG::Game::Common::AttachResource*>::~list();  // 0x140046b10
}

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(ModelPartSet) == 0x60, "ten parts and a list");

ModelPartSet::ModelPartSet() { std::memset(m_parts, 0, sizeof(m_parts)); }

ModelPartSet::~ModelPartSet() {
    Clear();
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] != nullptr) {
            delete m_parts[i];
            m_parts[i] = nullptr;
        }
    }
}

void ModelPartSet::RegisterModels(Eva::Skeleton* skeleton) {
    if (skeleton == nullptr) return;
    for (unsigned int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] != nullptr) skeleton->RegisterModel(m_parts[i]->GetModel(), i, 0);
    }
}

void ModelPartSet::Show(ModelPartResource** shown) {
    if (shown == nullptr) return;
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] == nullptr) continue;
        if (shown[i] != nullptr) shown[i]->DetachToon();
        m_parts[i]->AttachToon();
        shown[i] = m_parts[i];
    }
    for (std::list<AttachResource*>::iterator it = m_attachments.begin(), end = m_attachments.end(); it != end; ++it) {
        if (*it != nullptr) (*it)->AttachToon();
    }
}

void ModelPartSet::ShowReplaced(ModelPartResource** shown, int part, int keep_own) {
    if (shown == nullptr) return;
    for (unsigned int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] == nullptr || shown[i] == nullptr) continue;
        if (part != -1 && i != part) continue;
        if (!m_parts[i]->CanReplaceModel(shown[i])) continue;
        if (shown[i] != nullptr) shown[i]->DetachToon();
        shown[i]->RestoreModel();
        if (!keep_own) m_parts[i]->ReplaceModel(shown[i]);
        m_parts[i]->AttachToon();
        shown[i] = m_parts[i];
    }
}

void ModelPartSet::Update() {
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] != nullptr) m_parts[i]->Update();
    }
    for (std::list<AttachResource*>::iterator it = m_attachments.begin(), end = m_attachments.end(); it != end; ++it) {
        if (*it != nullptr) (*it)->Update();
    }
}

int ModelPartSet::GetAttachments(std::list<AttachResource*>* attachments) {
    for (std::list<AttachResource*>::iterator it = m_attachments.begin(), end = m_attachments.end(); it != end; ++it) {
        AttachResource* attachment = *it;
        if (attachment != nullptr) attachments->push_back(attachment);
    }
    return 1;
}

ModelPartResource* ModelPartSet::GetPart(unsigned int part) {
    if (part >= PART_NUM) return nullptr;
    return m_parts[part];
}

int ModelPartSet::IsReady() {
    for (unsigned int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] != nullptr && !m_parts[i]->IsReady()) {
            // The id is not used; what is left of a debug message (GUESS).
            Eva::Model* model = m_parts[i]->GetModel();
            if (model != nullptr) model->GetId();
            return 0;
        }
    }
    for (std::list<AttachResource*>::iterator it = m_attachments.begin(), end = m_attachments.end(); it != end; ++it) {
        if (*it != nullptr && !(*it)->IsReady()) return 0;
    }
    return 1;
}

// Requests the parts that have a model or attachments of their own.
void ModelPartSet::Load(const ModelPartSetData* data, int quality, int request_flags) {
    if (data == nullptr) return;
    Clear();
    for (unsigned int i = 0; i < PART_NUM; ++i) {
        const ModelPartData* part = data->GetPart(i);
        if (part == nullptr) continue;
        if (part->m_model_number < 0 && part->m_attachment_num <= 0) continue;
        ModelPartResource* resource = new (nullptr, -1, nullptr) ModelPartResource();
        if (resource == nullptr) continue;
        resource->Load(i, data->GetPart(i), quality, request_flags);
        m_parts[i] = resource;
    }
}

void ModelPartSet::AddAttachment(const AttachModelData* data, int unk21c, int quality,
                                 DynToon::DynToonRUController* controller, const ToonFlags* flags, int request_flags) {
    if (data == nullptr) return;
    AttachResource* attachment = new (nullptr, -1, nullptr) AttachResource();
    if (attachment == nullptr) return;
    attachment->Load(data, unk21c, quality, controller, flags, request_flags);
    m_attachments.push_back(attachment);
}

void ModelPartSet::ChangeQuality(const ModelPartSetData* data, int quality, int request_flags) {
    if (data == nullptr) return;
    for (unsigned int i = 0; i < PART_NUM; ++i) {
        const ModelPartData* part = data->GetPart(i);
        if (part == nullptr) continue;
        if (part->m_model_number < 0 && part->m_attachment_num <= 0) continue;
        if (m_parts[i] != nullptr) {
            m_parts[i]->ChangeQuality(i, data->GetPart(i), quality, request_flags);
        } else {
            ModelPartResource* resource = new (nullptr, -1, nullptr) ModelPartResource();
            if (resource == nullptr) continue;
            resource->Load(i, data->GetPart(i), quality, request_flags);
            m_parts[i] = resource;
        }
    }
}

void ModelPartSet::LoadPart(int part, const ModelPartData* data, int quality, int request_flags) {
    if (part < 0 || part > PART_NUM - 1 || data == nullptr) return;
    ModelPartResource* resource = m_parts[part];
    if (resource == nullptr) {
        resource = new (nullptr, -1, nullptr) ModelPartResource();
        if (resource == nullptr) return;
    }
    resource->Load(part, data, quality, request_flags);
    m_parts[part] = resource;
}

void ModelPartSet::ChangePartQuality(int part, const ModelPartData* data, int quality, int request_flags) {
    if (part < 0 || part > PART_NUM - 1 || data == nullptr) return;
    if (m_parts[part] != nullptr) {
        m_parts[part]->ChangeQuality(part, data, quality, request_flags);
    } else {
        ModelPartResource* resource = new (nullptr, -1, nullptr) ModelPartResource();
        if (resource == nullptr) return;
        resource->Load(part, data, quality, request_flags);
        m_parts[part] = resource;
    }
}

void ModelPartSet::Clear() {
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] != nullptr) {
            delete m_parts[i];
            m_parts[i] = nullptr;
        }
    }
    for (std::list<AttachResource*>::iterator it = m_attachments.begin(), end = m_attachments.end(); it != end; ++it) {
        if (*it != nullptr) delete *it;
    }
    m_attachments.clear();
}

void ModelPartSet::ReleaseLod(int lod) {
    for (int i = 0; i < PART_NUM; ++i) {
        if (m_parts[i] != nullptr) m_parts[i]->ReleaseLod(lod);
    }
    for (std::list<AttachResource*>::iterator it = m_attachments.begin(), end = m_attachments.end(); it != end; ++it) {
        if (*it != nullptr) (*it)->ReleaseLod(lod);
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
