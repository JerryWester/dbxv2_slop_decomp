#include "Game/Lobby/CMap.h"

#include <algorithm>
#include <math.h>
#include <string.h>

#include "Eva/EmDrawContext.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/MapShadowManager.h"
#include "Game/Common/Scene.h"
#include "Game/Common/System/RenderSettings.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/LobbyPhotoArt.h"
#include "Game/Lobby/VfxManager.h"
#include "Game/Movie/MainSystem.h"
#include "Job/Functor.h"
#include "XG/MapWorld.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
}

namespace std {
extern template void vector<XG::Game::Lobby::CMapEntry140*>::_Tidy();  // sub_14003e8b0
extern template void vector<XG::Job::HandlePrefix*>::_Tidy();         // sub_14003e8b0
extern template void vector<XG::MapObject*>::_Tidy();  // sub_140070770
extern template basic_string<char>& basic_string<char>::append(const char*, size_t);  // 0x14007a740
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
MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world);

namespace Game {

// The draw procedures of the maps, called only.
void sub_14026dc00(Eva::EmDrawContext* context, void* object);
void sub_14026dc20(Eva::EmDrawContext* context, void* object);
namespace Demo {
void DrawListUnculled(Eva::EmDrawContext* context, void* list);
void DrawListMaterials(Eva::EmDrawContext* context, void* list);
void DrawList(Eva::EmDrawContext* context, void* list);
}  // namespace Demo

namespace Lobby {

// XG::Game::Lobby::CResource. Only what is asked here.
class CResource : public CSingleton<CResource> {
public:
    CResource();                  // 0x1404138a0
    int sub_140414090(int map);   // 0x140414090

    unsigned char m_pad08[0x450];
};
static_assert(sizeof(CResource) == 0x458, "CResource size");

float sub_1403c91e0();         // 0x1403c91e0, a number of CRandom; at least 0 and below 1 by its use
VfxManager* sub_1403bec60();   // 0x1403bec60, makes the manager if there is none

extern int g_141588788;
extern void* g_141568168;
extern void sub_1402c8d60(void* mgr, int idx, int val);
extern void sub_140326340();

namespace {

// The map an area belongs to. GUESS: which kinds share the map 1.
const int kAreaMaps[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 13, 14, 15, 16};

inline Common::RenderPassSubSceneId SubScene(int id) { return static_cast<Common::RenderPassSubSceneId>(id); }

inline Job::QueuePrefix* GetDrawSection() {
    return reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(23));
}

inline int HasEffects() {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    return desc.unk0c > 0;
}

}  // namespace

// Submits a job for one object. The game calls it for the objects that are drawn on their own and
// has it in place in the loops over the sub scenes.
template <class T>
inline Job::HandlePrefix* SubmitJob(Job::QueuePrefix* queue, T* receiver, void (T::*callback)(Job::HandlePrefix*),
                             void* owner) {  // 0x1403f4310
    Job::IFunctor* functor = new (nullptr, -1, nullptr) Job::Functor<T>(receiver, callback);
    return queue->Submit(functor, owner);
}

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
        m_unk3b8->Detach();
        m_unk3b8 = nullptr;
    }
    if (m_unk3c0 != nullptr) {
        m_unk3c0->Detach();
        m_unk3c0 = nullptr;
    }
    if (m_unk3c8 != nullptr) {
        m_unk3c8->Detach();
        m_unk3c8 = nullptr;
    }
    if (m_unk3d0 != nullptr) {
        m_unk3d0->Detach();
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

void CMap::QueueObjects() {
    if (m_step != 6 || !GetMapOf(m_map_id)) {
        return;
    }
    Job::QueuePrefix* queue = GetDrawSection();
    for (std::vector<MapObject*>::iterator it = m_vec1c0.begin(), end = m_vec1c0.end(); it != end; ++it) {
        if (*it && (*it)->m_unknown020) {
            MapObject* object = *it;
            MapObjectModel* model = object->GetShownModel(object->m_shown_model);
            if (model && !model->IsUnknownB9a0() && !object->m_in_draw_list390 && !(object->m_flags & 0x48)) {
                SubmitJob(queue, this, &CMap::DrawObjectJob, object);
            }
        }
    }
    if (Common::GameRenderPass::GetInstancePtr()->GetInitialStateCopy().unk18 && !m_vec158.empty()) {
        Job::QueuePrefix* section = GetDrawSection();
        for (MapObject*& object : m_vec158) {
            SubmitJob(section, this, &CMap::DrawSubScene16Job, object);
        }
    }
    if (!m_vec170.empty()) {
        CameraManager::GetInstance()->GetCamera();  // the result is not used
        Job::QueuePrefix* section = GetDrawSection();
        for (MapObject*& object : m_vec170) {
            SubmitJob(section, this, &CMap::DrawSubScene17Job, object);
        }
    }
    if (m_unk448 < m_vec188.size()) {
        RegisterJob(GetDrawSection(), this, &CMap::DrawObjectJob, m_vec188[m_unk448]);
    }
}

namespace {

// The values of the set "Camera" that the map file has for an object.
inline const MapProperties* GetCameraValues(MapObject* object) {
    return sub_14033e370(static_cast<const MapEventData*>(object->GetUnknown7490()), "Camera", nullptr);
}
inline Eva::EmVector GetCameraVector(MapObject* object, const char* name, const Eva::EmVector& fallback) {
    return GetMapVector(GetCameraValues(object), name, fallback);
}
inline float GetCameraFloat(MapObject* object, const char* name, float fallback) {
    return GetMapFloat(GetCameraValues(object), name, fallback);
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
    if (m_step == 6 && GetMapOf(m_map_id)) {
        sub_1403fa320(job);
    }
}

void CMap::DrawEffectJob(Job::HandlePrefix* job) {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c > 0) {
        Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
        draw->GetContext(job->GetContextId());
        if (m_step == 6 && GetMapOf(m_map_id)) {
            sub_1403fa5c0(job);
        }
    }
}

void CMap::DrawOverlayObjects(Eva::EmDrawContext* context) {
    const int pass = context->GetGDC()->GetPriorityPass();
    int custom;
    if (pass == 1) {
        custom = 1;
    } else if (pass == 3) {
        custom = 0;
    } else {
        return;
    }
    for (MapObject*& object : m_vec1c0) {
        if (object && (object->m_flags & 2)) {
            object->UpdateView(CameraManager::GetInstance()->GetCamera(), 1.0f, -1, 0, 0);
            object->Draw(context, custom, nullptr);
        }
    }
}

// The map event handler of the lobby. 0x1403f6480
int OnMapEvent(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void*, void*, int) {
    int result = 0;
    switch (static_cast<int>(action->m_kind) >> 16) {
    case 207: {  // plays a motion, and another one after a number of times; the count is kept in the action
        MapObjectList* list = nullptr;
        int next = 0;
        if (sub_14033e1c0(action, 0)->IsString()) {
            const char* path = GetMapString(action, 0);
            next = 1;
            if (path && strcmp(path, "@self") != 0) object = MapWorld::FindObjectByPath(path, &world, &list);
        }
        if (object) {
            int motion = -1;
            if (strcmp(sub_14033e1c0(action, next)->GetName(), "Motion Index") == 0) {
                motion = GetMapInt(action, next);
                ++next;
            }
            int clip = GetMapInt(action, next);
            ++next;
            int repeat_num = GetMapInt(action, next);
            ++next;
            int last_clip = GetMapInt(action, next);
            ++next;
            float frame = GetMapFloat(action, next);
            ++next;
            float rate = GetMapFloat(action, next);
            ++next;
            if (strcmp(sub_14033e1c0(action, next)->GetName(), "__Motion Repeat Count") == 0) {
                int count = GetMapInt(action, next) + 1;
                if (repeat_num == count) {
                    clip = last_clip;
                } else if (repeat_num < count) {
                    count = 0;
                }
                const MapProperty* property = sub_14033e1c0(action, next);
                int* value = nullptr;
                if (property) value = static_cast<int*>(const_cast<void*>(property->GetData()));
                *value = count;
            }
            object->sub_140337fd0(motion, clip, frame, rate, -2, 0.0f);
            object->SetAnimationArgs(motion, 0, 0);
            if (list) {
                int num = list->m_count;
                for (int i = 1; i < num; ++i) {
                    MapObject* target = sub_14033a370(list, i, world);
                    target->sub_140337fd0(motion, clip, frame, rate, -2, 0.0f);
                    target->SetAnimationArgs(motion, 0, 0);
                }
            }
        }
        result = 1;
        break;
    }
    case 206: {  // plays a motion with a chance in percent, else clip 0 from its start
        MapObjectList* list = nullptr;
        int next = 0;
        if (sub_14033e1c0(action, 0)->IsString()) {
            const char* path = GetMapString(action, 0);
            next = 1;
            if (path && strcmp(path, "@self") != 0) object = MapWorld::FindObjectByPath(path, &world, &list);
        }
        if (object) {
            int motion = -1;
            if (strcmp(sub_14033e1c0(action, next)->GetName(), "Motion Index") == 0) {
                motion = GetMapInt(action, next);
                ++next;
            }
            int clip = GetMapInt(action, next);
            ++next;
            float frame = GetMapFloat(action, next);
            ++next;
            float rate = GetMapFloat(action, next);
            ++next;
            int next_clip = GetMapInt(action, next);
            ++next;
            float chance = GetMapFloat(action, next);
            float random = sub_1403c91e0() * 100.0f;
            if (chance <= random) {
                frame = 0.0f;
                rate = 1.0f;
            }
            int selected = 0;
            if (random < chance) selected = clip;
            object->sub_140337fd0(motion, selected, frame, rate, next_clip, 0.0f);
            object->SetAnimationArgs(motion, 0, 0);
            if (list) {
                int num = list->m_count;
                for (int i = 1; i < num; ++i) {
                    MapObject* target = sub_14033a370(list, i, world);
                    target->sub_140337fd0(motion, selected, frame, rate, next_clip, 0.0f);
                    target->SetAnimationArgs(motion, 0, 0);
                }
            }
        }
        result = 1;
        break;
    }
    case 104: {  // what the small scene shows; type 2 is a movie
        const int type = GetMapInt(action, "Type", 0);
        if (static_cast<unsigned int>(type) >= 3) return 0;
        Common::Scene::GetInstancePtr()->SetSmallSceneType(static_cast<Common::Scene::SmallSceneType>(type));
        if (type == 2) {
            std::string name(GetMapString(action, "Movie Name", ""));
            const size_t size = name.size();
            if (size != 0) {
                std::string path("data/movie/");
                path.append(name.c_str(), size);
                path.append(".usm", 4);
                Movie::MainSystem::GetInstancePtr()->Finalize();
                Movie::MainSystem::GetInstancePtr()->sub_1402ff920();
                Movie::MainSystem::GetInstancePtr()->Play(path.c_str());
                Movie::MainSystem::GetInstancePtr()->SetLoop(1, -1);
            }
        }
        break;
    }
    case 16: {  // starts an effect at the object
        MobVfxParam param;
        param.m_effectId00 = GetMapInt(action, 0);
        const int type = GetMapInt(action, 1);
        if (GetMapInt(action, 2) < 0) {
            sub_1403bec60()->PlayOnObject(param, object, type, -1);
        }
        break;
    }
    }
    return result;
}

CMap::Values::iterator CMap::GetFirstValue() { return m_values.begin(); }

CMap::Values::iterator CMap::GetEndOfValues() { return m_values.end(); }

CUniValue* CMap::FindValue(const std::string& name) {
    Values::iterator it = m_values.find(name);
    return it != m_values.end() ? &it->second : nullptr;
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

MapWorld* CMap::GetMap() const { return GetMapOf(m_map_id); }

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

MapWorld* CMap::GetLayer(int id) const { return FindLayer(id); }

void* CMap::GetUnk3b0() const { return m_unk3b0; }

namespace {
// The body of GetAreaKind, which the game has in place in HaveSameArea.
inline int FindAreaKind(int map) { return CResource::GetInstance()->sub_140414090(map); }
}  // namespace

int CMap::GetAreaKind(int id) { return FindAreaKind(id); }

int CMap::GetCamera(const int& id, const char* name, Eva::EmVector* position, Eva::EmVector* target, float* fov,
                    int use_id) const {
    MapWorld* world;
    if (use_id) {
        world = FindLayer(id);
        if (!world) {
            return 0;
        }
    } else {
        world = GetMapOf(m_map_id);
        if (!world) {
            return 0;
        }
    }
    MapObject* object = world->FindObject(name);
    if (!object || !object->GetUnknown7490() || !GetCameraValues(object)) {
        return 0;
    }
    const Eva::EmVector direction = GetCameraVector(object, "Direction", Eva::EmMathConst::vZero);
    const float angle = GetCameraFloat(object, "FovY", 0.0f);
    *position = object->m_matrix.Row(3);
    target->v = _mm_add_ps(direction.v, object->m_matrix.r[3]);
    *fov = angle;
    return 1;
}

int CMap::GetPlace(const int& id, const char* name, Eva::EmVector* position, float* angle, int use_id) const {
    MapWorld* world;
    if (use_id) {
        world = FindLayer(id);
        if (!world) {
            return 0;
        }
    } else {
        world = GetMapOf(m_map_id);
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

int CMap::AreLayersLoaded() {
    for (__int64 i = 0; i < 16; ++i) {
        if (m_layers[i + 1] && !m_layers[i + 1]->UpdateLoad()) {
            return 0;
        }
    }
    return 1;
}

int CMap::AreMapsLoaded() {
    if (!m_maps[0] || !m_maps[0]->m_physics || !m_maps[0]->UpdateLoad()) {
        return 0;
    }
    MapWorld* world = GetMapOf(kAreaMaps[GetAreaKind(m_map_id)]);
    if (!world || !world->UpdateLoad()) {
        return 0;
    }
    world = GetMapOf(m_map_id);
    if (!world || !world->UpdateLoad()) {
        return 0;
    }
    for (int i = 0; i < 2; ++i) {
        if (m_extra_maps[i] && !m_extra_maps[i]->UpdateLoad()) {
            return 0;
        }
    }
    return 1;
}

int CMap::IsValueSet(const char* name) {
    if (!name) {
        return 0;
    }
    CUniValue* value = FindValue(name);
    int result = 0;
    if (value) result = value->m_int0c != 0;
    return result;
}

int CMap::IsValueZero(const char* name) {
    if (!name) {
        return 0;
    }
    CUniValue* value = FindValue(name);
    int result = 0;
    if (value) result = value->m_int0c == 0;
    return result;
}

int CMap::HaveSameArea(int id1, int id2) { return kAreaMaps[FindAreaKind(id1)] == kAreaMaps[FindAreaKind(id2)]; }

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
    object->Collect(context, flags | (object->m_world->m_physics ? 0x800 : 0xa00),
                    reinterpret_cast<const MapDrawColor*>(&color));
    device->PopPriority();
    job->Detach();
}

void CMap::DrawObjectListJob(Job::HandlePrefix* job) {
    const CMap* map = this;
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
    const int flags = map->m_draw_flags;
    MapObjectModel* model = object->GetShownModel(object->m_shown_model);
    if (model) {
        int count = *reinterpret_cast<int*>(reinterpret_cast<char*>(model) + 0x208);
        if (object->m_flags & 0x40) {
            // GUESS: the second entry holds the number, not an object.
            count = static_cast<int>(reinterpret_cast<__int64>(list->at(1)));
        }
        object->DrawList(context, flags, reinterpret_cast<const MapDrawColor*>(&color), count);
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

void CMap::DrawModelJob(Job::HandlePrefix* job) {
    if (!HasEffects()) {
        return;
    }
    MapObject* object = static_cast<MapObject*>(job->GetTarget());
    if (!object) {
        sub_1403f5df0(job);
        return;
    }
    MapObjectModel* model = object->GetShownModel(object->m_shown_model);
    if (!model) {
        sub_1403f5df0(job);
        return;
    }
    const unsigned int flag = MapWorld::GetMaterialFlag(1);
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    int kind = (model->m_unknown1b8 & 1) << 1;
    kind |= object->HasMaterialFlag(flag) != 0;
    if (object->m_flags & 0x1000) kind = 4;
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    switch (kind) {
    case 0: pass->CallRenderPassSubSceneProcedure(context, SubScene(6), sub_14026dc00, object); break;
    case 1: pass->CallRenderPassSubSceneProcedure(context, SubScene(4), sub_14026dc20, object); break;
    case 2: pass->CallRenderPassSubSceneProcedure(context, SubScene(7), sub_14026dc00, object); break;
    case 3: pass->CallRenderPassSubSceneProcedure(context, SubScene(5), sub_14026dc20, object); break;
    case 4: pass->CallRenderPassSubSceneProcedure(context, SubScene(8), sub_14026dc20, object); break;
    }
    job->Detach();
}

void CMap::DrawModelListJob(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    std::vector<MapObject*>* list = static_cast<std::vector<MapObject*>*>(job->GetTarget());
    if (!list) {
        job->Detach();
        return;
    }
    MapObject* object = list->at(0);
    if (!object) {
        sub_1403f5df0(job);
        return;
    }
    MapObjectModel* model = object->GetShownModel(object->m_shown_model);
    if (!model) {
        sub_1403f5df0(job);
        return;
    }
    const unsigned int flag = MapWorld::GetMaterialFlag(1);
    int kind = (model->m_unknown1b8 & 1) << 1;
    kind |= object->HasMaterialFlag(flag) != 0;
    if (object->m_flags & 0x1000) kind = 4;
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    switch (kind) {
    case 0: pass->CallRenderPassSubSceneProcedure(context, SubScene(11), Demo::DrawList, list); break;
    case 1: pass->CallRenderPassSubSceneProcedure(context, SubScene(9), Demo::DrawListUnculled, list); break;
    case 2: pass->CallRenderPassSubSceneProcedure(context, SubScene(12), Demo::DrawList, list); break;
    case 3: pass->CallRenderPassSubSceneProcedure(context, SubScene(10), Demo::DrawListUnculled, list); break;
    case 4: pass->CallRenderPassSubSceneProcedure(context, SubScene(13), Demo::DrawListMaterials, list); break;
    }
    job->Detach();
}

void CMap::UpdateObjectJob(Job::HandlePrefix* job) {
    MapObject* object = static_cast<MapObject*>(job->GetTarget());
    Common::MapShadowManager* shadows = Common::MapShadowManager::GetInstancePtr();
    Eva::EmCamera* camera = CameraManager::GetInstance()->GetCamera();
    const float dt = Common::GetFrameDelta();
    MapWorld* world = GetMapOf(m_map_id);
    if (!LobbyPhotoArt::GetInstance() || !LobbyPhotoArt::GetInstance()->sub_1402b53c0()) {
        if (object && object->m_unknown020) {
            MapObjectModel* model = object->GetShownModel(object->m_shown_model);
            if (model && model->HasAnimation()) {
                object->Update(dt, 1);
            }
        }
    }
    if (!object) {
        return;
    }
    if (object->m_unknown020 && object->m_part_num > 0) {
        object->UpdateStep(dt, world->m_timer_flags, world->m_unknown07c, 1);
    }
    if (object->GetShownModel(object->m_shown_model)) {
        object->UpdateView(camera, 1.0f, -1, 1, 1);
        if (HasEffects()) {
            object->TestShadow(shadows->GetShadow(), 1.0f, -1, 1, 1);
        }
    }
}

void CMap::UpdateStepObjectJob(Job::HandlePrefix* job) {
    MapObject* object = static_cast<MapObject*>(job->GetTarget());
    Common::MapShadowManager* shadows = Common::MapShadowManager::GetInstancePtr();
    Eva::EmCamera* camera = CameraManager::GetInstance()->GetCamera();
    const float dt = Common::GetFrameDelta();
    MapWorld* world = GetMapOf(m_map_id);
    if (!LobbyPhotoArt::GetInstance() || !LobbyPhotoArt::GetInstance()->sub_1402b53c0()) {
        MapObjectModel* model = object->GetShownModel(object->m_shown_model);
        if (model && model->HasAnimation()) {
            object->Update(dt, 1);
        }
    }
    if (object->m_part_num > 0 && (object->m_flags & 0x40000)) {
        object->UpdateStep(dt, world->m_timer_flags, world->m_unknown07c, 1);
    }
    object->UpdateView(camera, 1.0f, -1, 0, 0);
    if (HasEffects()) {
        object->TestShadow(shadows->GetShadow(), 1.0f, -1, 1, 1);
    }
}

void CMap::DestroyLayers() {
    for (int i = 1; i < 17; ++i) {
        if (m_layers[i]) {
            MapWorld::Destroy(i + 16, 0);
            m_layers[i] = nullptr;
        }
    }
}

void CMap::ReleaseLayerPhysics() {
    for (int i = 1; i < 17; ++i) {
        if (m_layers[i]) {
            m_layers[i]->ResetMatrix();
            m_layers[i]->ReleasePhysics(0);
        }
    }
}

void CMap::RequestUnk1588788() { g_141588788 = 1; }

void CMap::SetUnk1a0(int value) { m_unk1a0 = value; }

void CMap::SetUnk1d8(void* value) { m_unk1d8 = value; }

MapObject* CMap::FindListObject(const int& id, const char* name, int index) const {
    MapWorld* world = FindLayer(id);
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
    MapWorld* world = GetMapOf(m_map_id);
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
