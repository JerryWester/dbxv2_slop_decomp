#include "Game/Common/AttachResource.h"
#include "Eva/Model.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

static const char* s_model_extensions[] = {".esk", ".emd"};  // FILE_SKELETON, FILE_MODEL

// The path is passed by value: the target copies it once more for the call.
static __forceinline void RequestTexture(TextureResource* texture, std::string path, int request_flags) {
    texture->Request(path.c_str(), 0, request_flags);
}

AttachResource::AttachResource()
    : ModelResourceBase(FILE_NUM), m_node_name(), m_flags(0), m_controller(nullptr), m_unk218(0), m_unk21c(-1) {
    for (int i = 0; i < 4; ++i) m_skeletons[i] = nullptr;
}

void AttachResource::SetToonFlags(const ToonFlags& flags) {
    ModelResourceBase::SetToonFlags(flags);
    if (Eva::Skeleton* skeleton = m_skeletons[m_lod]) {
        if (Eva::Model* model = skeleton->GetModel(0)) model->AssignMaterial(m_materials, 0);
    }
}

unsigned int AttachResource::GetFlags() { return m_flags; }

int AttachResource::GetUnknownAE80() { return m_unk21c; }

DynToon::DynToonRUController* AttachResource::GetController() {
    return m_controller != nullptr ? m_controller : &m_toon_controller;
}

const char* AttachResource::GetNodeName() { return !m_node_name.empty() ? m_node_name.c_str() : nullptr; }

const void* AttachResource::GetPhysicsData() { return Battle::GetLoadedCharacterFile(&m_files, FILE_PHYSICS); }

Eva::Skeleton* AttachResource::GetSkeleton() { return m_skeletons[m_lod]; }

void AttachResource::Load(const AttachModelData* data, int unk21c, int quality,
                          DynToon::DynToonRUController* controller, const ToonFlags* flags, int request_flags) {
    if (data == nullptr) return;
    if (m_state != STATE_NONE) Release();
    const int lod = GetLodOfQuality(quality);
    const int file_lod = data->m_flags & AttachModelData::FLAG_SINGLE_LOD ? 0 : lod;
    const int toon = GetToonOfQuality(quality, file_lod);
    {
        std::string path("");
        if (!BuildFilePath(&path, data->m_name, data->GetPath(data->m_model))) return;
        if (!RequestModel(data, file_lod, toon, flags, request_flags)) return;

        // Files without a path of their own lie beside the model; only the
        // material is requested then.
        auto request = [this, &data, &path, &request_flags](int index, const char* name, const char* extension) {
            std::string file("");
            const int found = BuildFilePath(&file, data->m_name, name);
            if (!found) file = path;
            if (index == FILE_MATERIAL || found) {
                file += extension;
                Battle::SetCharacterFile(&m_files, index, file.c_str(), 1, request_flags);
            }
        };
        request(FILE_MATERIAL, data->GetPath(data->m_material), ".emm");
        request(FILE_ANIMATION, data->GetPath(data->m_animation), ".ean");
        request(FILE_PHYSICS, data->GetPath(data->m_physics), ".scd");
        Battle::RequestCharacterFiles(&m_files);

        {
            std::string texture("");
            if (!BuildFilePath(&texture, data->m_name, data->GetPath(data->m_texture))) texture = path;
            {
                std::string file(texture);
                file += ".emb";
                RequestTexture(&m_texture, file, request_flags);
            }
            if (controller != nullptr) {
                m_controller = controller;
            } else {
                std::string file(path);
                if (data->m_flags & AttachModelData::FLAG_TOON_OF_TEXTURE) file = texture;
                file += ".dyt.emb";
                RequestTexture(&m_toon_texture, file, request_flags);
            }
        }
    }
    m_node_name = data->GetPath(data->m_node_name);
    m_unk21c = unk21c;
    m_lod = lod;
    m_toon_simplified = toon & 1;
    m_default_cluster = data->m_toon_cluster;
    m_unk108 = data->m_unk1c;
    m_unk10c = data->m_unk20;
    m_flags = data->m_flags;
    m_state = STATE_LOADING;
}

// Loads the model of another level of detail when the quality asks for one.
void AttachResource::ChangeQuality(const AttachModelData* data, int quality, const ToonFlags* flags,
                                   int request_flags) {
    if (data == nullptr) return;
    if (m_state == STATE_READY && !(data->m_flags & AttachModelData::FLAG_SINGLE_LOD)) {
        const int lod = GetLodOfQuality(quality);
        if (lod != m_lod) {
            const int toon = GetToonOfQuality(quality, lod);
            if (RequestModel(data, lod, toon, flags, request_flags)) {
                Battle::RequestCharacterFiles(&m_files);
                m_lod = lod;
                m_toon_simplified = toon & 1;
                m_state = STATE_LOADING;
            }
        }
    }
}

void AttachResource::ReleaseLod(int lod) {
    if (!(m_flags & AttachModelData::FLAG_SINGLE_LOD) && !m_unk218) DeleteSkeleton(lod);
}

// Creates the skeleton and the model of the current level of detail.
void AttachResource::OnLoaded() {
    if (m_skeletons[m_lod] != nullptr) return;
    if (const void* skeleton = Battle::GetLoadedCharacterFile(&m_files, FILE_SKELETON)) {
        m_skeletons[m_lod] = Eva::CreateSkeleton(static_cast<const Eva::ESK_HEADER*>(skeleton), 0);
        Battle::ResetCharacterFile(&m_files, FILE_SKELETON);
        if (m_skeletons[m_lod] != nullptr) {
            if (const void* data = Battle::GetLoadedCharacterFile(&m_files, FILE_MODEL)) {
                if (Eva::Model* model = Eva::CreateModel(static_cast<const Eva::EMD_HEADER*>(data), 0)) {
                    Battle::ResetCharacterFile(&m_files, FILE_MODEL);
                    m_skeletons[m_lod]->RegisterModel(model, 0, 1);
                    SetupModel(model, FILE_MATERIAL, FILE_ANIMATION);
                }
            }
        }
    }
}

int AttachResource::RequestModel(const AttachModelData* data, int lod, int toon, const ToonFlags* flags,
                                 int request_flags) {
    if (data == nullptr) return 0;
    if (m_skeletons[lod] == nullptr || m_skeletons[lod]->GetModel(0) == nullptr) {
        std::string path("");
        if (!BuildFilePath(&path, data->m_name, data->GetPath(data->m_model))) return 0;
        for (unsigned int i = 0; i < 2; ++i) {
            std::string file(path);
            file += GetLodSuffix(lod);
            file += s_model_extensions[i];
            Battle::SetCharacterFile(&m_files, i, file.c_str(), 1, request_flags);
        }
    }
    if (flags != nullptr) {
        m_toon_flags = *flags;
    } else {
        SetDefaultToonFlags(toon, 0);
    }
    return 1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
