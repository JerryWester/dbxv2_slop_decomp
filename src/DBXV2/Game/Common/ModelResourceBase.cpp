#include "Game/Common/ModelResourceBase.h"
#include "DynToon/DynToonRendererInterface.h"
#include "Eva/Animation.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/Model.h"
#include "Game/Common/CharaMaterialController.h"
#include "Game/Common/Scene.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
}

namespace XG {
namespace Game {
namespace Common {
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);  // 0x140096320
void sub_140032a20(char* out, const char* format, ...);  // 0x140032a20 sprintf
const char* sub_14028ff40(int chara);                    // 0x14028ff40 the code of a character

// GUESS: names.
static const char* s_lod_suffixes[4] = {"", "_LOD01", "_LOD02", "_LOD03"};
// Toon flags (see SetDefaultToonFlags) of each level of detail.
static const int s_toon_of_lod[4] = {3, 3, 3, 3};         // quality bit 0x100
static const int s_less_toon_of_lod[4] = {0, 3, 3, 3};    // quality bit 0x200
}  // namespace Common
}  // namespace Game

namespace DynToon {

template <unsigned int SLOT>
inline DynToonLightApplyingMCbFunctor<SLOT>::DynToonLightApplyingMCbFunctor(const IDynToonLightSource* light,
                                                                            const Eva::EmMatrix& world)
    : m_light(light) {
    Eva::EmMatrix inverse;
    Game::Common::InvertMatrix(&inverse, &world);
    Eva::EmVector position;
    if (light != nullptr) {
        light->GetPosition(position);
    } else {
        position.Set(0.0f, 0.0f, 0.0f, 1.0f);
    }
    const __m128 xyz = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(position.x), _mm_load_ps(inverse.m[0])),
                                             _mm_mul_ps(_mm_set1_ps(position.y), _mm_load_ps(inverse.m[1]))),
                                  _mm_mul_ps(_mm_set1_ps(position.z), _mm_load_ps(inverse.m[2])));
    m_position.v = _mm_add_ps(_mm_load_ps(inverse.m[3]), xyz);
}

}  // namespace DynToon

namespace Game {
namespace Common {

// Guards the creation and the release of material containers.
static Monitor s_material_monitor;  // 0x1415829f0

static const Eva::EmMaterialCallbackId CALLBACK_ID = static_cast<Eva::EmMaterialCallbackId>(1);

ModelResourceBase::ModelResourceBase(int file_count)
    : m_files(file_count),
      m_materials(nullptr),
      m_sequencer(nullptr),
      m_material_controller(nullptr),
      m_lod(0),
      m_toon_simplified(0),
      m_default_profile(-1),
      m_custom_profile(-1),
      m_default_cluster(0),
      m_unk108(0),
      m_unk10c(0),
      m_state(STATE_NONE),
      m_has_extra_data(0),
      m_extra_data0(nullptr),
      m_extra_data1(nullptr),
      m_extra_data2(nullptr) {}

ModelResourceBase::~ModelResourceBase() { ModelResourceBase::Release(); }

void MaterialCallbackCaller::Call(Eva::EmDrawContext* context, Eva::EmMaterial* material,
                                  Eva::EmMaterialCallbackId id) {
    for (Entry& entry : m_entries) entry.functor->Call(context, material, id);
}

void SceneMaterialParameterApplyingMCbFunctor::Call(Eva::EmDrawContext* context, Eva::EmMaterial* material,
                                                    Eva::EmMaterialCallbackId id) {
    Scene* scene = Scene::GetInstancePtr();
    if (scene != nullptr && m_index >= 0) scene->ApplyCharaSubBufferDrawParam(m_index, context);
}

// Builds the toon rendering unit from the toon textures and selects the
// material profile of the default flags.
void ModelResourceBase::AttachToon() {
    if (Eva::EmTextureContainer* texture = m_toon_texture.m_texture) {
        if (m_toon_controller.IsPrepared()) m_toon_controller.DetachTRU();
        if (DynToon::DynToonRendererInterface* renderer = DynToon::DynToonRendererInterface::GetInstancePtr()) {
            renderer->PrepareToonRenderingUnit(&m_toon_controller, texture, m_toon_simplified);
        }
        m_toon_controller.SetMainCluster(m_default_cluster);
    }
    if (m_default_profile == -1 && m_material_controller != nullptr) {
        m_material_controller->ClearProfiles();
        m_default_profile = m_material_controller->AddProfile(m_toon_flags);
        m_material_controller->SelectProfile(m_default_profile);
        m_material_controller->ApplyProfile();
    }
}

inline void ModelResourceBase::ClearCustomProfile() {
    if (m_custom_profile != -1) {
        m_material_controller->RemoveProfile(m_custom_profile);
        m_custom_profile = -1;
    }
    if (m_material_controller->SelectProfile(m_default_profile)) m_material_controller->ApplyProfile();
}

// Draws the model with other flags until ResetToonFlags.
void ModelResourceBase::SetToonFlags(const ToonFlags& flags) {
    if (m_material_controller != nullptr) {
        ClearCustomProfile();
        int profile = m_material_controller->AddProfile(flags);
        if (profile != -1) {
            m_material_controller->SelectProfile(profile);
            m_material_controller->ApplyProfile();
            m_custom_profile = profile;
        }
    }
}

// Polls the files; the subclass takes them over once all are there.
void ModelResourceBase::Update() {
    if (m_state == STATE_LOADING) {
        m_texture.Update();
        m_toon_texture.Update();
        if (IsLoaded()) {
            OnLoaded();
            m_state = STATE_READY;
        }
    }
}

Eva::AnimationSequencer* ModelResourceBase::GetSequencer() { return m_sequencer; }

const ToonFlags* ModelResourceBase::GetToonFlags() { return &m_toon_flags; }

DynToon::DynToonRUController* ModelResourceBase::GetController() { return &m_toon_controller; }

int ModelResourceBase::GetUnknownDF90() { return m_unk10c; }

int ModelResourceBase::GetUnknownDFA0() { return m_lod; }

Eva::IEmMaterialCallbackFunctor* ModelResourceBase::GetFunctor(int index) {
    switch (index) {
    case FUNCTOR_LIGHT:
        return m_callers[CALLBACK_ID].Get(1);
    case FUNCTOR_SUB_BUFFER:
        return m_callers[CALLBACK_ID].Get(2);
    }
    return nullptr;
}

int ModelResourceBase::GetUnknownE000() { return m_unk108; }

int ModelResourceBase::GetDefaultCluster() { return m_default_cluster; }

void ModelResourceBase::DetachToon() {
    m_toon_controller.DetachTRU();
    if (m_default_profile == -1 && m_material_controller != nullptr) m_material_controller->Restore();
}

int ModelResourceBase::IsReady() { return m_state == STATE_NONE || m_state == STATE_READY; }

int ModelResourceBase::HasExtraData() { return m_has_extra_data; }

// Makes the materials take their toon texture from another controller, all of
// them from block 0.
void ModelResourceBase::ReplaceToonController(Eva::Model* model, DynToon::DynToonRUController* controller) {
    for (Eva::IEmMaterialCallbackFunctor* functor : m_functors) m_callers[CALLBACK_ID].Remove(functor);
    Eva::IEmMaterialCallbackFunctor* old = m_functors.front();
    m_functors.pop_front();
    delete old;
    m_functors.push_front(new (nullptr, -1, nullptr) DynToon::DynToonTextureSettingMCbFunctor(controller));
    for (Eva::IEmMaterialCallbackFunctor* functor : m_functors) m_callers[CALLBACK_ID].Add(functor, 0);

    DynToon::DynToonMaterialBlockMapper mapper;
    mapper.Build(m_materials);
    for (int i = 0; i < m_materials->GetSize(); ++i) {
        Eva::EmMaterial* material = m_materials->GetMaterial(i);
        if (material->UnregisterCallback(CALLBACK_ID, &m_callers[CALLBACK_ID])) {
            material->RegisterCallback(CALLBACK_ID, &m_callers[CALLBACK_ID]);
            DynToon::DynToonMaterialBlockMapper::AssignBlockIndexToMaterial(material, 0);
        }
    }
    model->AssignMaterial(m_materials, 0);
}

void ModelResourceBase::ResetToonFlags() {
    if (m_material_controller != nullptr) ClearCustomProfile();
}

void ModelResourceBase::SetExtraData(int enable, void* a, void* b, void* c) {
    m_has_extra_data = 0;
    m_extra_data0 = nullptr;
    m_extra_data1 = nullptr;
    m_extra_data2 = nullptr;
    if (enable) {
        m_has_extra_data = 1;
        m_extra_data0 = a;
        m_extra_data1 = b;
        m_extra_data2 = c;
    }
}

void ModelResourceBase::Release() {
    for (Eva::IEmMaterialCallbackFunctor*& functor : m_functors) {
        if (functor != nullptr) {
            delete functor;
            functor = nullptr;
        }
    }
    m_functors.clear();
    for (int i = 0; i < 4; ++i) m_callers[i].Clear();
    if (m_material_controller != nullptr) {
        delete m_material_controller;
        m_material_controller = nullptr;
    }
    m_toon_controller.DetachTRU();
    m_toon_texture.Release();
    m_texture.Release();
    {
        MonitorLock lock(s_material_monitor);
        if (m_materials != nullptr) {
            m_materials->Uninstantiate();
            m_materials = nullptr;
        }
    }
    if (m_sequencer != nullptr) {
        delete m_sequencer;
        m_sequencer = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files);
    m_lod = 0;
    m_toon_simplified = 0;
    m_default_cluster = 0;
    m_unk108 = 0;
    m_unk10c = 0;
    m_state = STATE_NONE;
    m_has_extra_data = 0;
    m_extra_data0 = nullptr;
    m_extra_data1 = nullptr;
    m_extra_data2 = nullptr;
}

int ModelResourceBase::IsLoaded() {
    return Battle::AreCharacterFilesReady(&m_files) && (m_texture.m_state == 0 || m_texture.m_state == 3) &&
           (m_toon_texture.m_state == 0 || m_toon_texture.m_state == 3);
}

// Gives the model its materials, textures and animations. The first call
// creates them from the loaded files, together with the material callbacks.
void ModelResourceBase::SetupModel(Eva::Model* model, unsigned int material_file, unsigned int animation_file) {
    if (model == nullptr) return;
    if (m_materials == nullptr) {
        if (const void* data = Battle::GetLoadedCharacterFile(&m_files, material_file)) {
            m_materials = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
            if (m_materials != nullptr) {
                const Battle::CharacterFileEntry* entry = Battle::GetCharacterFileEntry(&m_files, material_file);
                {
                    MonitorLock lock(s_material_monitor);
                    m_materials->Create(static_cast<const Eva::EMM_HEADER*>(data), entry->path);
                }
                Eva::IEmMaterialCallbackFunctor* toon =
                    new (nullptr, -1, nullptr) DynToon::DynToonTextureSettingMCbFunctor(GetController());
                Eva::IEmMaterialCallbackFunctor* light = new (nullptr, -1, nullptr)
                    DynToon::DynToonLightApplyingMCbFunctor<14>(nullptr, Eva::EmMathConst::mIdentity);
                Eva::IEmMaterialCallbackFunctor* sub_buffer =
                    new (nullptr, -1, nullptr) SceneMaterialParameterApplyingMCbFunctor();
                m_functors.push_back(toon);
                m_functors.push_back(light);
                m_functors.push_back(sub_buffer);
                m_callers[CALLBACK_ID].Add(toon, 0);
                m_callers[CALLBACK_ID].Add(light, 0);
                m_callers[CALLBACK_ID].Add(sub_buffer, 0);
                for (int i = 0; i < m_materials->GetSize(); ++i) {
                    Eva::EmMaterial* material = m_materials->GetMaterial(i);
                    material->RegisterCallback(CALLBACK_ID, &m_callers[CALLBACK_ID]);
                }
            }
        }
    }
    if (m_materials != nullptr) {
        model->AssignMaterial(m_materials, 0);
        if (m_material_controller == nullptr) {
            m_material_controller = new (nullptr, -1, nullptr) CharaMaterialController(m_materials);
        }
    }
    if (m_texture.m_texture != nullptr) model->AssignTexture(m_texture.m_texture, 0);
    if (m_sequencer == nullptr) {
        if (const void* data = Battle::GetLoadedCharacterFile(&m_files, animation_file)) {
            m_sequencer = Eva::CreateAnimationSequencer(static_cast<const Eva::EAN_HEADER*>(data));
        }
    }
}

// How a character is drawn: bit 0 of toon turns the simplified toon shading on,
// bits 1 and 2 are two more options of the shader.
void ModelResourceBase::SetDefaultToonFlags(int toon, int unk) {
    m_toon_flags.bits.reset();
    if (toon & 1) {
        m_toon_flags.Set(0);
        m_toon_flags.m_unk04 = unk;
    }
    if (toon & 2) m_toon_flags.Set(1);
    if (toon & 4) m_toon_flags.Set(2);
}

// "data/chara/<name>/<file>"; every ".." in the file goes one folder up.
int ModelResourceBase::BuildFilePath(std::string* path, const char* name, const char* file) {
    if (file == nullptr) return 0;
    path->assign("data/chara/");
    path->append(name);
    std::string rest(file);
    for (std::size_t up = rest.find(".."); up != std::string::npos; up = rest.find("..")) {
        const std::size_t folder = path->rfind("/");
        if (folder != std::string::npos) path->erase(folder);
        // GUESS: a slip of the game, meant is 3; the same for a leading "../".
        rest.erase(up, up + 3);
    }
    path->append("/");
    path->append(rest);
    return 1;
}

// "data/chara/<name>/<name>_<number>_<character>", the number with three or
// four digits.
int ModelResourceBase::BuildNumberedFilePath(std::string* path, const char* name, int number, int chara) {
    if (number < 0 || chara < 0) return 0;
    const int ones = number % 10;
    const int tens = number % 100 / 10;
    const int hundreds = number % 1000 / 100;
    char digits[8];
    if (number < 1000) {
        sub_140032a20(digits, "%d%d%d", hundreds, tens, ones);
    } else {
        sub_140032a20(digits, "%d%d%d%d", number % 10000 / 1000, hundreds, tens, ones);
    }
    path->assign("data/chara/");
    path->append(name);
    path->append("/");
    path->append(name);
    path->append("_");
    path->append(digits);
    path->append("_");
    path->append(sub_14028ff40(chara));
    return 1;
}

const char* GetLodSuffix(int lod) {
    if (static_cast<unsigned int>(lod) <= 3) return s_lod_suffixes[lod];
    return s_lod_suffixes[0];
}

int GetLodOfQuality(int quality) {
    int lod = 0;
    if (quality & 2) {
        lod = 1;
    } else if (quality & 4) {
        lod = 2;
    } else if (quality & 8) {
        lod = 3;
    }
    return lod;
}

int GetToonOfQuality(int quality, int lod) {
    if (quality & 0x100) return s_toon_of_lod[static_cast<unsigned int>(lod)];
    if (quality & 0x200) return s_less_toon_of_lod[static_cast<unsigned int>(lod)];
    return 0;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
