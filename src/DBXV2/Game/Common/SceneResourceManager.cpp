#include <functional>
#include <string>
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneResourceManager.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

// Stage table; only the first member, the name, is read here.
struct StageName {
    const char* name;
    unsigned char unknown08[0x20];
};
extern const StageName g_140fa74b8[];

const char* sub_1402d6000(unsigned int stage);  // GUESS: the name of a stage
unsigned int sub_1403b4120();                   // GUESS: number of the names below
std::string sub_1403b4500(unsigned int index);

enum { STAGE_NUM = 0x49 };

extern const char* s_lighting_path;
extern const char* s_environment_path;
extern const char* s_environment_directory;
extern const char* s_environment_extension;
extern const char* s_noise_directory;
extern const char* s_noise_path;
extern const char* s_noise_extension;
const char* s_lighting_path = "data/lighting/cmn_toon/cmn.emb";
const char* s_environment_path = "data/lighting/environment/cmn.emb";
const char* s_environment_directory = "data/lighting/environment/";
const char* s_environment_extension = ".emb";
const char* s_noise_directory = "data/lighting/noise/";
const char* s_noise_path = "data/lighting/noise/cmn.emb";
const char* s_noise_extension = ".emb";

typedef SceneResourceManager::ResourceSlot ResourceSlot;
typedef SceneResourceManager::LoadParameter LoadParameter;
typedef SceneResourceManager::TextureIds TextureIds;

// Which resources count as the same: the lighting and the texture without a
// stage exist once.
static int IsSameLighting(const LoadParameter& a, const LoadParameter& b) {
    return a.type == b.type;
}

static int IsSameEnvToon(const LoadParameter& a, const LoadParameter& b) {
    return a.type == b.type && a.index == b.index;
}

static int IsSameOffEnvToon(const LoadParameter& a, const LoadParameter& b) {
    return a.type == b.type;
}

static int IsSameNoise(const LoadParameter& a, const LoadParameter& b) {
    return a.type == b.type && a.index == b.index;
}

static int IsValidLighting(const ResourceSlot& slot, Scene* scene) {
    return scene->IsInitCompleted();
}

static int IsValidEnvToon(const ResourceSlot& slot, Scene* scene) {
    int id = slot.ids.env_toon;
    return scene->IsValidEnvToonTextureId(id);
}

static int IsValidOffEnvToon(const ResourceSlot& slot, Scene* scene) {
    return scene->IsInitCompleted();
}

static int IsValidNoise(const ResourceSlot& slot, Scene* scene) {
    int id = slot.ids.noise;
    return scene->IsValidNoiseTextureId(id);
}

static void RequestLighting(ResourceSlot& slot, LoadParameter parameter) {
    slot.file = RequestFile(s_lighting_path, 1, 0x80);
    slot.state = SceneResourceManager::STATE_LOADING;
    slot.parameter.type = parameter.type;
    slot.parameter.index = -1;
}

static void RequestEnvToon(ResourceSlot& slot, LoadParameter parameter) {
    std::string path = s_environment_path;
    if (parameter.index < STAGE_NUM) {
        path = s_environment_directory;
        path += sub_1402d6000(parameter.index);
        path += s_environment_extension;
    }
    slot.file = RequestFile(path.c_str(), 1, 0x80);
    slot.state = SceneResourceManager::STATE_LOADING;
    slot.parameter = parameter;
}

static void RequestEnvToonByIndex(ResourceSlot& slot, LoadParameter parameter) {
    std::string path = s_environment_path;
    if (parameter.index <= sub_1403b4120()) {
        path = s_environment_directory;
        path += sub_1403b4500(parameter.index - 1);
        path += s_environment_extension;
    }
    slot.file = RequestFile(path.c_str(), 1, 0x80);
    slot.state = SceneResourceManager::STATE_LOADING;
    slot.parameter = parameter;
}

static void RequestNoise(ResourceSlot& slot, LoadParameter parameter) {
    std::string path = s_noise_path;
    if (parameter.index < STAGE_NUM) {
        path = s_noise_directory;
        path += g_140fa74b8[parameter.index].name;
        path += s_noise_extension;
    }
    slot.file = RequestFile(path.c_str(), 1, 0x80);
    slot.state = SceneResourceManager::STATE_LOADING;
    slot.parameter = parameter;
}

static void RequestOffEnvToon(ResourceSlot& slot, LoadParameter parameter) {
    slot.file = RequestFile(s_environment_path, 1, 0x80);
    slot.state = SceneResourceManager::STATE_LOADING;
    slot.parameter.type = parameter.type;
    slot.parameter.index = -1;
}

static int SetUpLighting(ResourceSlot& slot, Scene* scene) {
    slot.ids = TextureIds();
    return scene->SetResourceLighting(slot.file->GetData(), slot.file->GetSize());
}

static int SetUpEnvToon(ResourceSlot& slot, Scene* scene) {
    slot.ids = TextureIds();
    return scene->SetResourceEnvToon(slot.ids.env_toon, slot.file->GetData(), slot.file->GetSize());
}

static int SetUpNoise(ResourceSlot& slot, Scene* scene) {
    slot.ids = TextureIds();
    return scene->SetResrouceNoise(slot.ids.noise, slot.file->GetData(), slot.file->GetSize());
}

static int SetUpOffEnvToon(ResourceSlot& slot, Scene* scene) {
    slot.ids = TextureIds();
    return scene->SetResourceOffEnvToon(slot.file->GetData(), slot.file->GetSize());
}

SceneResourceManager::SceneResourceManager() {}

SceneResourceManager::~SceneResourceManager() {
    Clear();
}

inline int SceneResourceManager::IsState(unsigned int slot, int state) const {
    return slot < SLOT_NUM && m_slots[slot].state == state;
}

int SceneResourceManager::GetTextureIds(TextureIds& out, const unsigned int& slot) const {
    if (slot <= SLOT_NUM - 1 && m_slots[slot].state == STATE_SET_UP) {
        out = m_slots[slot].ids;
        return 1;
    }
    return 0;
}

int SceneResourceManager::IsLoadCompleted() const {
    for (unsigned int i = 0; i < SLOT_NUM; ++i) {
        if (i > SLOT_NUM - 1 || m_slots[i].state == STATE_LOADING) return 0;
    }
    return 1;
}

inline unsigned int SceneResourceManager::FindSlot(const LoadParameter& parameter) const {
    std::function<int(const LoadParameter&, const LoadParameter&)> is_same[TYPE_NUM] = {
        IsSameLighting, IsSameEnvToon, IsSameOffEnvToon, IsSameNoise, IsSameEnvToon,
    };
    for (unsigned int i = 0; i < SLOT_NUM; ++i) {
        if (m_slots[i].state != STATE_EMPTY && is_same[m_slots[i].parameter.type](m_slots[i].parameter, parameter)) {
            return i;
        }
    }
    return -1;
}

inline unsigned int SceneResourceManager::FindEmptySlot() const {
    for (unsigned int i = 0; i < SLOT_NUM; ++i) {
        if (m_slots[i].state == STATE_EMPTY) return i;
    }
    return -1;
}

unsigned int SceneResourceManager::Request(const LoadParameter& parameter) {
    std::function<void(ResourceSlot&, LoadParameter)> request[TYPE_NUM] = {
        RequestLighting, RequestEnvToon, RequestOffEnvToon, RequestNoise, RequestEnvToonByIndex,
    };
    std::function<int(const ResourceSlot&, Scene*)> is_valid[TYPE_NUM] = {
        IsValidLighting, IsValidEnvToon, IsValidOffEnvToon, IsValidNoise, IsValidEnvToon,
    };
    unsigned int slot = FindSlot(parameter);
    if (slot != -1) {
        return is_valid[parameter.type](m_slots[slot], Scene::GetInstancePtr()) ? slot : -1;
    }
    slot = FindEmptySlot();
    if (slot != -1 && parameter.type < TYPE_NUM) request[parameter.type](m_slots[slot], parameter);
    return slot;
}

inline int SceneResourceManager::SetUpSlot(unsigned int index, Scene* scene) {
    if (index >= SLOT_NUM) return 0;
    if (IsState(index, STATE_LOADING)) return 0;
    if (m_slots[index].file == nullptr) return 0;
    if (IsState(index, STATE_SET_UP)) return 0;
    std::function<int(ResourceSlot&, Scene*)> set_up[TYPE_NUM] = {
        SetUpLighting, SetUpEnvToon, SetUpOffEnvToon, SetUpNoise, SetUpEnvToon,
    };
    ResourceSlot& slot = m_slots[index];
    int result = set_up[m_slots[index].parameter.type](slot, scene);
    if (result) {
        m_slots[index].state = STATE_SET_UP;
        if (m_slots[index].file != nullptr) {
            Common::ReleaseFile(m_slots[index].file);
            m_slots[index].file = nullptr;
        }
    }
    return result;
}

int SceneResourceManager::SetUp(Scene* scene) {
    if (scene == nullptr) return 0;
    if (!IsLoadCompleted()) return 0;
    int result = 1;
    for (unsigned int i = 0; i < SLOT_NUM; ++i) result &= SetUpSlot(i, scene);
    return result;
}

inline void SceneResourceManager::ReleaseFile(unsigned int slot) {
    if (slot > SLOT_NUM - 1) return;
    if (m_slots[slot].file != nullptr) {
        Common::ReleaseFile(m_slots[slot].file);
        m_slots[slot].file = nullptr;
    }
}

inline void SceneResourceManager::ClearSlot(unsigned int slot) {
    if (slot > SLOT_NUM - 1) return;
    ReleaseFile(slot);
    m_slots[slot].ids = TextureIds();
    m_slots[slot].parameter = LoadParameter();
    m_slots[slot].state = STATE_EMPTY;
}

void SceneResourceManager::ReleaseFiles() {
    for (unsigned int i = 0; i < SLOT_NUM; ++i) ReleaseFile(i);
}

void SceneResourceManager::Clear() {
    for (unsigned int i = 0; i < SLOT_NUM; ++i) ClearSlot(i);
}

void SceneResourceManager::Update() {
    for (unsigned int i = 0; i < SLOT_NUM; ++i) {
        if (m_slots[i].state != STATE_LOADING) continue;
        if (m_slots[i].file->IsLoaded()) {
            m_slots[i].state = STATE_LOADED;
        } else if (m_slots[i].file->vf02()) {
            ReleaseFile(i);
            m_slots[i].state = STATE_FAILED;
        }
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
