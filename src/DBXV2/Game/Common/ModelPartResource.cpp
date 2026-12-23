#include <cstring>
#include "Eva/Model.h"
#include "XG/Heap.h"
#include "Game/Common/ModelPartResource.h"
#include "DynToon/DynToonRendererInterface.h"
#include "Game/Common/CharaMaterialController.h"

namespace XG {
namespace Game {
namespace Common {

// The path is passed by value, as in AttachResource.
static __forceinline void RequestTexture(TextureResource* texture, std::string path, int request_flags) {
    texture->Request(path.c_str(), 0, request_flags);
}

ModelPartResource::ModelPartResource()
    : ModelResourceBase(FILE_NUM), m_toon_color_method(DynToon::TRU_COLOR_CUSTOMIZE_METHOD_NONE), m_flags(0), m_unk214(0), m_model_number(-1) {
    memset(m_models, 0, sizeof(m_models));
    memset(m_unk204, 0, sizeof(m_unk204));
}

void ModelPartResource::AttachToon() {
    if (Eva::EmTextureContainer* texture = m_toon_texture.m_texture) {
        if (m_toon_controller.IsPrepared()) m_toon_controller.DetachTRU();
        if (DynToon::DynToonRendererInterface* renderer = DynToon::DynToonRendererInterface::GetInstancePtr()) {
            renderer->PrepareToonRenderingUnit(&m_toon_controller, texture, m_toon_simplified);
        }
        m_toon_controller.SetMainCluster(m_default_cluster);
        if (DynToon::TRUColorCustomizer* customizer = m_toon_controller.GetColorCustomizer()) {
            customizer->SetColorCustomizeMethod(m_toon_color_method);
        }
    }
    if (m_default_profile == -1 && m_material_controller != nullptr) {
        m_material_controller->ClearProfiles();
        m_default_profile = m_material_controller->AddProfile(m_toon_flags);
        m_material_controller->SelectProfile(m_default_profile);
        m_material_controller->ApplyProfile();
    }
    for (AttachResource* attachment : m_attachments) {
        if (attachment != nullptr) attachment->AttachToon();
    }
}

void ModelPartResource::SetToonFlags(const ToonFlags& flags) {
    ModelResourceBase::SetToonFlags(flags);
    if (Eva::Model* model = m_models[m_lod]) {
        if (m_materials != nullptr) model->AssignMaterial(m_materials, 0);
    }
}

void ModelPartResource::ReplaceModel(const ModelPartResource* other) {
    SetExtraData(1, m_models[0], other->m_materials, other->m_texture.m_texture);
    m_models[0] = other->m_models[0];
    m_models[0]->AssignMaterial(m_materials, 0);
    m_models[0]->AssignTexture(m_texture.m_texture, 0);
}

int ModelPartResource::CanReplaceModel(const ModelPartResource* other) const {
    return other->m_materials != nullptr && other->m_texture.m_texture != nullptr;
}

// Polls the files; the models are created once all are there.
void ModelPartResource::Update() {
    if (m_state == STATE_LOADING) {
        m_texture.Update();
        m_toon_texture.Update();
        for (AttachResource* attachment : m_attachments) {
            if (attachment != nullptr) attachment->Update();
        }
        if (IsLoaded()) {
            OnLoaded();
            m_state = STATE_READY;
        }
    }
}

int ModelPartResource::GetAttachments(std::list<AttachResource*>* attachments) {
    for (AttachResource* attachment : m_attachments) {
        if (attachment != nullptr) attachments->push_back(attachment);
    }
    return 1;
}

float ModelPartResource::GetUnknownC0C0(int index) { return m_unk204[index]; }

unsigned int ModelPartResource::GetFlags() { return m_flags; }

void ModelPartResource::DetachToon() {
    for (AttachResource* attachment : m_attachments) {
        if (attachment != nullptr) attachment->DetachToon();
    }
    ModelResourceBase::DetachToon();
}

// Requests the files of a part and of the models attached to it.
void ModelPartResource::Load(int chara, const ModelPartData* data, int quality, int request_flags) {
    if (data == nullptr) return;
    if (m_state != STATE_NONE) Release();
    const int lod = GetLodOfQuality(quality);
    const int toon = GetToonOfQuality(quality, lod);
    int found;
    {
        std::string path("");
        found = BuildFilePath(&path, data->m_name, data->GetPath(data->m_model));
        if (!found) found = BuildNumberedFilePath(&path, data->m_name, data->m_model_number, chara);
        if (found) {
            // Materials without a path of their own lie beside the model; an
            // animation is only requested with a path.
            auto request = [this, &data, &path, &request_flags](int index, const char* name, const char* extension) {
                std::string file("");
                const int own = BuildFilePath(&file, data->m_name, name);
                if (!own) file = path;
                if (index != FILE_ANIMATION || own) {
                    file += extension;
                    Battle::SetCharacterFile(&m_files, index, file.c_str(), 1, request_flags);
                }
            };
            if (!(quality & QUALITY_NO_MODEL)) {
                std::string file(path);
                file += GetLodSuffix(lod);
                file += ".emd";
                Battle::SetCharacterFile(&m_files, FILE_MODEL, file.c_str(), 1, request_flags);
            }
            request(FILE_MATERIAL, data->GetPath(data->m_material), ".emm");
            {
                std::string texture("");
                if (BuildFilePath(&texture, data->m_name, data->GetPath(data->m_texture)) ||
                    BuildNumberedFilePath(&texture, data->m_name, data->m_texture_number, chara)) {
                    {
                        std::string file(texture);
                        file += ".emb";
                        RequestTexture(&m_texture, file, request_flags);
                    }
                    {
                        std::string file(path);
                        if (data->m_flags & ModelPartData::FLAG_TOON_OF_TEXTURE) file = texture;
                        file += ".dyt.emb";
                        RequestTexture(&m_toon_texture, file, request_flags);
                    }
                }
            }
            request(FILE_ANIMATION, data->GetPath(data->m_animation), ".ean");
            Battle::RequestCharacterFiles(&m_files);
        }
    }
    SetDefaultToonFlags(toon, data->m_toon_color_method);
    for (unsigned int i = 0; i < data->m_attachment_num; ++i) {
        const AttachModelData* entry = data->GetAttachment(i);
        if (entry != nullptr && !(entry->m_flags & AttachModelData::FLAG_SINGLE_LOD)) {
            DynToon::DynToonRUController* controller = nullptr;
            const ToonFlags* flags = nullptr;
            if (found && (entry->m_flags & AttachModelData::FLAG_SHARE_TOON)) {
                controller = &m_toon_controller;
                flags = &m_toon_flags;
            }
            AttachResource* attachment = new (nullptr, -1, nullptr) AttachResource();
            if (attachment != nullptr) {
                attachment->Load(entry, -1, quality, controller, flags, request_flags);
                m_attachments.push_back(attachment);
            }
        }
    }
    m_toon_color_method = static_cast<DynToon::TRUColorCustomizeMethod>(data->m_toon_color_method);
    m_lod = lod;
    m_toon_simplified = toon & 1;
    m_default_cluster = data->m_toon_cluster;
    m_unk108 = data->m_unk1c;
    m_unk10c = data->m_unk20;
    m_flags = data->m_flags;
    m_unk204[0] = data->m_unk24[0];
    m_unk204[1] = data->m_unk24[1];
    m_unk204[2] = data->m_unk24[2];
    m_unk204[3] = data->m_unk24[3];
    m_model_number = data->m_model_number;
    m_state = STATE_LOADING;
}

// Loads the models of another level of detail when the quality asks for one.
void ModelPartResource::ChangeQuality(int chara, const ModelPartData* data, int quality, int request_flags) {
    if (data == nullptr) return;
    if (m_state == STATE_READY) {
        const int lod = GetLodOfQuality(quality);
        if (m_lod != lod) {
            const int toon = GetToonOfQuality(quality, lod);
            if (!(quality & QUALITY_NO_MODEL) && m_models[lod] == nullptr) {
                std::string path("");
                if (BuildFilePath(&path, data->m_name, data->GetPath(data->m_model)) ||
                    BuildNumberedFilePath(&path, data->m_name, data->m_model_number, chara)) {
                    std::string file(path);
                    file += GetLodSuffix(lod);
                    file += ".emd";
                    Battle::SetCharacterFile(&m_files, FILE_MODEL, file.c_str(), 1, request_flags);
                    Battle::RequestCharacterFiles(&m_files);
                }
            }
            SetDefaultToonFlags(toon, data->m_toon_color_method);
            unsigned int index = 0;
            for (AttachResource* attachment : m_attachments) {
                if (attachment != nullptr && !(attachment->GetFlags() & AttachModelData::FLAG_SINGLE_LOD)) {
                    const AttachModelData* entry = data->GetAttachment(index);
                    if (entry != nullptr && !(entry->m_flags & AttachModelData::FLAG_SINGLE_LOD)) {
                        attachment->ChangeQuality(
                            entry, quality,
                            entry->m_flags & AttachModelData::FLAG_SHARE_TOON ? &m_toon_flags : nullptr,
                            request_flags);
                    }
                }
                ++index;
            }
            m_model_number = data->m_model_number;
            m_lod = lod;
            m_toon_simplified = toon & 1;
            m_state = STATE_LOADING;
        }
    }
}

void ModelPartResource::RestoreModel() {
    if (HasExtraData()) {
        m_models[0]->AssignMaterial(static_cast<Eva::EmMaterialContainer*>(m_extra_data1), 0);
        m_models[0]->AssignTexture(static_cast<Eva::EmTextureContainer*>(m_extra_data2), 0);
        m_models[0] = static_cast<Eva::Model*>(m_extra_data0);
        m_has_extra_data = 0;
        m_extra_data0 = nullptr;
        m_extra_data1 = nullptr;
        m_extra_data2 = nullptr;
    }
}

void ModelPartResource::ReleaseLod(int lod) {
    if (!m_unk214) DeleteModel(lod);
    for (AttachResource* attachment : m_attachments) {
        if (attachment != nullptr) attachment->ReleaseLod(lod);
    }
}

int ModelPartResource::IsLoaded() {
    if (!ModelResourceBase::IsLoaded()) return 0;
    for (AttachResource* attachment : m_attachments) {
        if (attachment != nullptr && !attachment->IsReady()) return 0;
    }
    return 1;
}

// Creates the model of the current level of detail.
void ModelPartResource::OnLoaded() {
    if (m_models[m_lod] != nullptr) return;
    if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_MODEL)) {
        m_models[m_lod] = Eva::CreateModel(static_cast<const Eva::EMD_HEADER*>(data), 0);
        Battle::ResetCharacterFile(&m_files, FILE_MODEL);
        SetupModel(m_models[m_lod], FILE_MATERIAL, FILE_ANIMATION);
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
