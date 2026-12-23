#include "Game/Lobby/CMap.h"

#include <algorithm>
#include <math.h>
#include <string.h>

#include "Eva/EmDrawContext.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"
#include "Game/Common/System/RenderSettings.h"
#include "XG/MapWorld.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
}

namespace std {
extern template basic_string<char>::~basic_string();
extern template void vector<XG::Game::Lobby::CMapEntry140*>::_Tidy();  // sub_14003e8b0
extern template void vector<XG::Job::HandlePrefix*>::_Tidy();         // sub_14003e8b0
extern template void vector<XG::Game::Lobby::CMapEntry158*>::_Tidy();  // sub_140070770
extern template void list<pair<const string, XG::Game::Lobby::CUniValue>>::clear() noexcept;  // sub_1403fa270
}

namespace XG {

// What the draw functions take as a MapDrawColor: retail sets it up as five bytes.
struct MapDrawFlags {
    unsigned char m_unknown0;
    unsigned char m_unknown1;
    unsigned char m_unknown2;
    unsigned char m_unknown3;
    unsigned char m_unknown4;
};
struct MapAttributeNode;
// A value found in the attributes of a map object.
struct MapAttributeValue {
    const void* GetData() const {
        return m_offset ? reinterpret_cast<const char*>(this) + m_offset : nullptr;
    }

    unsigned char m_unknown00[8];
    unsigned int m_offset;  // +0x8, from the start of the value
};
MapAttributeNode* sub_14033e370(void* attributes, const char* name, int index);
MapAttributeValue* sub_14033e240(MapAttributeNode* node, const char* name);
MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world);
void sub_140333b40(MapObject* object, void* context, int flags, void* color);
void sub_140333db0(MapObject* object, Eva::EmDrawContext* context, int flags, const MapDrawColor* color, int count);

namespace Game {
namespace Lobby {

extern int g_141588788;
extern void* g_141568168;
extern void sub_1402c8d60(void* mgr, int idx, int val);
extern void sub_140326340();

CMap::CMap() : m_unk448(0), m_unk44c(1.0f) {
    m_maps[0] = nullptr;
    m_vec158.clear();
    m_vec170.clear();
    m_unk3b8 = nullptr;
    m_unk3c0 = nullptr;
    m_unk3c8 = nullptr;
    m_unk3d0 = nullptr;
    m_unk3f0 = nullptr;
    m_unk3f8 = nullptr;
    m_unk400 = nullptr;
    m_unk408 = nullptr;
    m_unk410 = nullptr;
    m_unk440 = nullptr;
    m_unk3b0 = nullptr;
    memset(&m_maps[1], 0, 0x118);
    memset(m_unk200, 0, sizeof(m_unk200));
    m_jobs.clear();
    Finalize();
    Setup();
}

CMap::~CMap() {
    if (m_unk3b8 != nullptr) {
        m_unk3b8->OnDetach();
        m_unk3b8 = nullptr;
    }
    if (m_unk3c0 != nullptr) {
        m_unk3c0->OnDetach();
        m_unk3c0 = nullptr;
    }
    if (m_unk3c8 != nullptr) {
        m_unk3c8->OnDetach();
        m_unk3c8 = nullptr;
    }
    if (m_unk3d0 != nullptr) {
        m_unk3d0->OnDetach();
        m_unk3d0 = nullptr;
    }
    for (int i = 0; i < 0x19; ++i) {
        sub_1402c8d60(g_141568168, i, 0);
    }
    if (m_unk3f0 != nullptr) {
        delete m_unk3f0;
        m_unk3f0 = nullptr;
    }
    if (m_unk3f8 != nullptr) {
        delete m_unk3f8;
        m_unk3f8 = nullptr;
    }
    if (m_unk400 != nullptr) {
        delete m_unk400;
        m_unk400 = nullptr;
    }
    if (m_unk408 != nullptr) {
        delete m_unk408;
        m_unk408 = nullptr;
    }
    if (m_unk410 != nullptr) {
        delete m_unk410;
        m_unk410 = nullptr;
    }
    Finalize();
    sub_140326340();
}

namespace {

inline Eva::EmVector GetVectorAttribute(MapObject* object, const char* name, const Eva::EmVector& other) {
    MapAttributeNode* node = sub_14033e370(object->GetUnknown7490(), "Camera", 0);
    MapAttributeValue* value = sub_14033e240(node, name);
    if (value) {
        const float* data = static_cast<const float*>(value->GetData());
        return Eva::EmVector(data[0], data[1], data[2], data[3]);
    }
    return other;
}

inline float GetFloatAttribute(MapObject* object, const char* name, float other) {
    MapAttributeNode* node = sub_14033e370(object->GetUnknown7490(), "Camera", 0);
    MapAttributeValue* value = sub_14033e240(node, name);
    if (value) {
        return *static_cast<const float*>(value->GetData());
    }
    return other;
}

inline float LengthOf(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return sqrtf(y * y + x * x + z * z);
}

// Unchanged when it has no length.
inline Eva::EmVector Normalize(const Eva::EmVector& a) {
    Eva::EmVector v = a;
    const float length = LengthOf(v);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
    return v;
}

inline float Clamp(float value, float low, float high) {
    float result = low;
    if (value >= low) {
        result = value < high ? value : high;
    }
    return result;
}

}  // namespace

void CMap::PrepareDrawJob(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    draw->GetContext(job->GetContextId());
    if (m_step == 6 && GetMap()) {
        sub_1403fa320(job);
    }
}

void CMap::DrawEffectJob(Job::HandlePrefix* job) {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c > 0) {
        Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
        draw->GetContext(job->GetContextId());
        if (m_step == 6 && GetMap()) {
            sub_1403fa5c0(job);
        }
    }
}

int CMap::GetMapId() const { return m_map_id; }

MapWorld* CMap::GetBaseMap() const {
    int id = m_map_id;
    if (id >= 1 && id <= 6) {
        id = 1;
    }
    if (id == 0) {
        id = 1;
    }
    if (id == -1) {
        return nullptr;
    }
    return m_maps[id];
}

MapWorld* CMap::GetMap() const {
    if (m_map_id == -1) return nullptr;
    return m_map_id == 0 ? m_maps[0] : m_maps[m_map_id];
}

int CMap::GetMapNumber() const { return m_map_id == 0 ? 1 : m_map_id; }

int CMap::GetUnk370() const { return m_unk370; }

int CMap::GetRoomIndex() const {
    switch (m_map_id) {
        case 13: return 0;
        case 14: return 1;
        case 15: return 2;
    }
    return -1;
}

const std::string& CMap::GetUnk350() const { return m_str350; }

MapWorld* CMap::GetExtraMap(int index) const { return m_extra_maps[index]; }

MapWorld* CMap::GetLayer(int id) const {
    switch (id) {
        case -1:
        case 0:
            return nullptr;
    }
    return m_layers[id];
}

void* CMap::GetUnk3b0() const { return m_unk3b0; }

int CMap::GetCamera(const int& id, const char* name, Eva::EmVector* position, Eva::EmVector* target, float* fov,
                    int use_id) const {
    MapWorld* world;
    if (use_id) {
        world = GetLayer(id);
        if (!world) {
            return 0;
        }
    } else {
        world = GetMap();
        if (!world) {
            return 0;
        }
    }
    MapObject* object = world->FindObject(name);
    if (!object || !object->GetUnknown7490() || !sub_14033e370(object->GetUnknown7490(), "Camera", 0)) {
        return 0;
    }
    const Eva::EmVector direction = GetVectorAttribute(object, "Direction", Eva::EmMathConst::vZero);
    const float angle = GetFloatAttribute(object, "FovY", 0.0f);
    *position = object->m_matrix.Row(3);
    target->v = _mm_add_ps(direction.v, object->m_matrix.r[3]);
    *fov = angle;
    return 1;
}

int CMap::GetPlace(const int& id, const char* name, Eva::EmVector* position, float* angle, int use_id) const {
    MapWorld* world;
    if (use_id) {
        world = GetLayer(id);
        if (!world) {
            return 0;
        }
    } else {
        world = GetMap();
        if (!world) {
            return 0;
        }
    }
    MapObject* object = world->FindObject(name);
    if (!object) {
        return 0;
    }
    *position = object->m_matrix.Row(3);
    const Eva::EmVector front = Normalize(object->m_matrix.Row(2));
    float turn = acosf(Clamp(front.z, -1.0f, 1.0f));
    if (front.x < 0.0f) {
        turn = -turn;
    }
    *angle = turn;
    return 1;
}

int CMap::GetUnk374() const { return m_unk374; }

int CMap::IsUnk374InRange() const { return static_cast<unsigned int>(m_unk374) <= 16; }

int CMap::IsOutdoor(int id) const {
    if ((id >= 1 && id <= 6) || (id >= 13 && id <= 15)) {
        return 0;
    }
    return 1;
}

int CMap::IsReady() const { return m_step == 6; }

void CMap::DrawObjectJob(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    MapDrawFlags color = {1, 1};
    device->PushPriority();
    device->SetPrioritySubScene(30);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    Common::LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    context->GetGeDeviceContext()->SetColorBufferMask(7);
    const int flags = m_draw_flags;
    MapObject* object = static_cast<MapObject*>(job->GetTarget());
    sub_140333b40(object, context, flags | (object->m_world->m_physics ? 0x800 : 0xa00), &color);
    device->PopPriority();
    job->Detach();
}

void CMap::DrawObjectListJob(Job::HandlePrefix* job) {
    std::vector<MapObject*>* list = static_cast<std::vector<MapObject*>*>(job->GetTarget());
    if (!list) {
        job->Detach();
        return;
    }
    MapObject* object = list->at(0);
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    MapDrawFlags color = {1, 1};
    device->PushPriority();
    device->SetPrioritySubScene(30);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    Common::LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    context->GetGeDeviceContext()->SetColorBufferMask(7);
    const int flags = m_draw_flags;
    MapObjectModel* model = object->GetShownModel(object->m_shown_model);
    if (model) {
        int count = *reinterpret_cast<int*>(reinterpret_cast<char*>(model) + 0x208);
        if (object->m_flags & 0x40) {
            // GUESS: the second entry holds the number, not an object.
            count = static_cast<int>(reinterpret_cast<__int64>(list->at(1)));
        }
        sub_140333db0(object, context, flags, reinterpret_cast<const MapDrawColor*>(&color), count);
    }
    device->PopPriority();
    job->Detach();
}

void CMap::DrawSubScene16Job(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    std::vector<void*> args;
    args.reserve(2);
    args.push_back(job->GetTarget());
    args.push_back(reinterpret_cast<void*>(static_cast<unsigned __int64>(m_draw_flags)));
    Common::GameRenderPass::GetInstancePtr()->CallRenderPassSubSceneProcedure(
        context, static_cast<Common::RenderPassSubSceneId>(16), &CMap::sub_1403fd5b0, &args);
    job->Detach();
}

void CMap::DrawSubScene17Job(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    std::vector<void*> args;
    args.reserve(2);
    args.push_back(job->GetTarget());
    args.push_back(reinterpret_cast<void*>(static_cast<unsigned __int64>(m_draw_flags)));
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    scene->SetMrtGlare(context, Common::Scene::GLARE_TARGET_NONE);
    pass->CallRenderPassSubSceneProcedure(context, static_cast<Common::RenderPassSubSceneId>(18),
                                          &CMap::sub_1403fd9c0, &args);
    pass->CallRenderPassSubSceneProcedure(context, static_cast<Common::RenderPassSubSceneId>(17),
                                          &CMap::sub_1403fd7f0, &args);
    scene->SetMrtGlare(context, Common::Scene::GLARE_TARGET_NONE);
    job->Detach();
}

void CMap::DestroyLayers() {
    for (int i = 1; i < 17; ++i) {
        if (m_layers[i]) {
            MapWorld::Destroy(i + 16, 0);
            m_layers[i] = nullptr;
        }
    }
}

void CMap::RequestUnk1588788() { g_141588788 = 1; }

void CMap::SetUnk1a0(int value) { m_unk1a0 = value; }

void CMap::SetUnk1d8(void* value) { m_unk1d8 = value; }

MapObject* CMap::FindListObject(const int& id, const char* name, int index) const {
    MapWorld* world = GetLayer(id);
    if (world) {
        MapObjectList* list = world->FindList(name);
        if (list) {
            MapObject* object = sub_14033a370(list, index, world);
            if (object) {
                return object;
            }
        }
    }
    return nullptr;
}

void CMap::SetUnk370(int value) { m_unk370 = value; }

void CMap::SetUnk470(int value) { m_unk470 = value; }

void CMap::SetUnk374(int value, const std::string& name) {
    m_unk374 = value;
    m_str378 = name;
}

void CMap::SortMaps() {
    if (m_step != 6) {
        return;
    }
    MapWorld* world = GetMap();
    if (world) {
        world->Sort(0);
        world->Sort(1);
    }
    for (int i = 0; i < 2; ++i) {
        if (m_extra_maps[i]) {
            m_extra_maps[i]->Sort(0);
            m_extra_maps[i]->Sort(1);
        }
    }
}

void CMap::DetachJobs() {
    for (Job::HandlePrefix* job : m_jobs) {
        if (job) {
            job->Detach();
        }
    }
    m_jobs.clear();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
