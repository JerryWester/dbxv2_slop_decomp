// The game marks its operator new noexcept here (#1626).
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/Heap.h"
#include <algorithm>
#include <math.h>
#include <string.h>
#include <string>
#include "Game/Demo/Stage.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/Skeleton.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/MapShadowManager.h"
#include "Game/Common/SceneResourceManager.h"
#include "Game/Common/SceneShaderParam.h"
#include "Game/Demo/FileName.h"
#include "Game/Vfx/Manager.h"
#include "Job/Functor.h"
#undef GetObject
#include "XG/MapEvent.h"
#include "XG/MapLight.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "render_pass_x64/Game/Common/GameRenderPass.h"
#include "render_pass_x64/Game/Common/LightingInterface.h"
#include "render_pass_x64/Game/Common/Scene.h"
#undef GetObject

// The material of the physics library, as in Battle/Core/MainSystem.cpp.
struct hkBaseObject {
    virtual ~hkBaseObject();  // 0x140ab7dd0
};
struct hkReferencedObject : hkBaseObject {
    virtual ~hkReferencedObject() {}
    unsigned __int64 m_memSizeAndFlags08;
};
struct hkStringPtr {
    ~hkStringPtr();  // 0x140ab94f0
    const char* m_text;
};
struct hknpMaterial : hkReferencedObject {
    hknpMaterial();  // 0x140ca6ec0
    hkStringPtr m_name10;
    unsigned __int64 m_flags18;
    unsigned char m_type20;
    unsigned char unk21;
    unsigned short m_dynamicFriction22;  // half of a float
    unsigned short m_staticFriction24;
    unsigned short m_restitution26;
    unsigned __int64 unk28[7];
};

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern std::vector<IMapEventFunctor*> g_141587868;
extern int g_141587860;                 // number of the next map event functor
extern std::vector<MapWorld*> g_141587a58;
void sub_140338ac0(MapObject* object, const Eva::EmMatrix& matrix, int arg);
void sub_14032e880(MapNode* node, const Eva::EmMatrix* matrix, float delta, int flag);
int sub_140346590(MapWorld* world);     // GUESS: whether its files are ready
int sub_14033b880(const Eva::EmCamera* camera, float arg);
void sub_140339090(MapObject* object, const Eva::EmCamera* camera, float rate, int arg3, int arg4, int arg5);
void sub_140339550(MapObject* object, MapShadow* shadow, float rate, int arg3, int arg4, int arg5);
void sub_14020ef00(MapPhysicsWorld* world, float delta);
void sub_14034a750(MapWorld* world, Job::QueuePrefix* queue, float delta, int arg3, int arg4, int arg5);
int sub_140342b10(int kind);  // the bit of a material flag

// What the draw functions take as a MapDrawColor: retail sets it up as five bytes.
struct MapDrawFlags {
    unsigned char m_unknown0;
    unsigned char m_unknown1;
    unsigned char m_unknown2;
    unsigned char m_unknown3;
    unsigned char m_unknown4;
};
void sub_140333db0(MapObject* object, Eva::EmDrawContext* context, int flags, const MapDrawColor* color, int count);
void sub_140334e10(MapObject* object, Eva::EmDrawContext* context, int custom, const MapDrawColor* color, int arg);

// Draws through a member function (RTTI name). GUESS: the names of the slots.
struct IMapDrawCallbackFunctor {
    virtual ~IMapDrawCallbackFunctor() {}
    virtual IMapDrawCallbackFunctor* Clone() const = 0;
    virtual void Invoke(void* arg) = 0;
};
template <class T>
class MapDrawCallbackFunctor : public IMapDrawCallbackFunctor {
public:
    typedef void (T::*Callback)(void* arg);
    MapDrawCallbackFunctor(T* receiver, Callback callback) : m_receiver(receiver), m_callback(callback) {}
    virtual IMapDrawCallbackFunctor* Clone() const { return new MapDrawCallbackFunctor(m_receiver, m_callback); }
    virtual void Invoke(void* arg);

private:
    T* m_receiver;
    Callback m_callback;
};

// An event action of the game (RTTI name). The body of Invoke is not written.
template <class T>
class MapEventFunctor : public IMapEventFunctor {
public:
    typedef int (*Callback)(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object,
                            void* node, void* other, int index);
    MapEventFunctor(int id, Callback callback) : m_callback(callback) { m_id = id; }
    virtual int Invoke(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object, void* node,
                       void* other, int index);

private:
    int m_id;
    Callback m_callback;
};

int sub_140337480(const MapObject* object);  // the index of an object in its map
MapWorld* sub_140343dd0(const void* data, const char* directory, int index, MapFile* file);  // makes a map
void sub_140342ea0(MapWorld* world, HavokWorld* physics);
void sub_140342fc0(MapWorld* world, HavokWorld* physics);

// Only what the physics library is asked for here; GUESS: names.
struct StageWorldInfo {
    StageWorldInfo();   // 0x140ca9150
    ~StageWorldInfo();  // 0x140ca93a0

    unsigned char unknown00[0xb8];
    float m_unknownb8;
    unsigned char unknownbc[0x44];
};
HavokWorld* sub_140303820(StageWorldInfo* info, float size, int arg3, int arg4, int arg5, int arg6);
struct StagePhysics {
    HavokMaterialId AddMaterial(const char* name, const hknpMaterial& material);  // 0x140302c80
};
void DefaultPhantomCallback(MapObject* object, int arg2, void* arg3, int arg4);

namespace Job {
inline Helper::~Helper() { Clear(); }
}

namespace Game { namespace Demo {

// Views of other systems, only what is used here. GUESS: names.
// The player of the cutscene at +0x18 of the system, as far as it is used here.
struct StageDemoPlayer {
    Stage* GetStage() const { return m_stage90; }

    unsigned char unknown00[0x90];
    Stage* m_stage90;
};
struct StageDemoSystem {
    int IsActive() const;  // 0x140043140 (folded)
    int GetPlace() const;  // 0x1403794b0

    Stage* GetStage() const {
        return m_player18 ? m_player18->GetStage() : nullptr;
    }

    unsigned char unknown00[0x18];
    StageDemoPlayer* m_player18;
    unsigned char unknown20[8];
    int m_unknown28;
};
enum { PLACE_BATTLE = 0, PLACE_LOBBY = 1, PLACE_DEMO_STAGE = 3 };
extern StageDemoSystem* g_1415681e0;

struct StageBattleMapPart {
    void sub_140276cd0();
};
struct StageBattleMap {
    void sub_140267020();
    void sub_14026ad00();

    unsigned char unknown000[0x928];
    int m_stage928;
    unsigned char unknown92c[0x224];
    StageBattleMapPart m_partb50;
};
extern StageBattleMap* g_1415827e8;

struct StageBattleObjects {
    void sub_140269910(void* links);
};
struct StageBattle {
    unsigned char unknown0000[0x37d8];
    unsigned char m_unknown37d8[0x1290];
    StageBattleObjects* m_objects4a68;
    unsigned char unknown4a70[0x28];
    Common::SceneResourceManager* m_resources4a98;
};
extern StageBattle* g_1415681c0;

struct StageDemoStage {
    int GetStage() const;       // 0x1402a6bb0 (folded)
    MapWorld* GetWorld();       // 0x1402b4d10
    void* sub_140251ed0();      // folded
};
extern StageDemoStage* g_14157f588;

struct StageLobbyMap {
    MapWorld* sub_1403b2c30();
};
extern StageLobbyMap* g_141585210;
extern void* g_141585268;  // the lobby, null outside of it
extern Common::MapShadowManager* g_141568248;

void sub_1403f53d0(MapWorld* world);
int sub_1403f7800();  // called only, its body is not read
int sub_14026fc70(int arg);

// Changes the lights of a map; the class of the battle's stage. GUESS: name.
struct StageLightUpdate : public MapLightUpdate {
    StageLightUpdate();  // 0x140273710
    virtual void Invoke(MapLight* owner, MapLightEntry* entry, float dt);

    void* m_unknown08;
    void* m_unknown10;
};
void sub_14001f580(void*, void*, void*, void*, int);  // empty (folded)
void sub_14001f580(void*, float);

// The map event handlers of the battle, the lobby and the cutscene.
int sub_1402708a0(MapWorld*, const MapProperties*, unsigned int, MapObject*, void*, void*, int);
int sub_1403f6480(MapWorld*, const MapProperties*, unsigned int, MapObject*, void*, void*, int);
// Two more draw procedures and those of the battle's stage, called only.
void sub_140387100(Eva::EmDrawContext* context, void* object);
void sub_1403873f0(Eva::EmDrawContext* context, void* object);
void sub_14026dc00(Eva::EmDrawContext* context, void* object);
void sub_14026dc20(Eva::EmDrawContext* context, void* object);
int OnMapEvent(MapWorld*, const MapProperties*, unsigned int, MapObject*, void*, void*, int);

namespace {
enum { kStageLobby = 42 };  // "NLBY"

inline Job::QueuePrefix* GetSection(int section) {
    return reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(section));
}
inline Common::RenderPassSubSceneId SubScene(int id) { return static_cast<Common::RenderPassSubSceneId>(id); }

// Members that the headers of the map do not name yet.
struct WorldIndexView {
    unsigned char unknown00[0x18];
    int m_index18;
};
struct NodeDataView {
    const unsigned short* GetBody() const {
        return m_offset08 ? reinterpret_cast<const unsigned short*>(reinterpret_cast<const char*>(this) + m_offset08)
                          : nullptr;
    }
    unsigned char unknown00[8];
    unsigned int m_offset08;  // from the start of the record
};

// Battle::NormalizeFpfAxis with a plain square root and a test against zero.
template <bool yFirst>
__forceinline float NormalizeAxis(Eva::EmVector& result, const float* axis) {
    const __m128 row = _mm_loadu_ps(axis);
    const float x = _mm_cvtss_f32(row);
    const float y = _mm_cvtss_f32(_mm_shuffle_ps(row, row, _MM_SHUFFLE(1, 1, 1, 1)));
    const float z = _mm_cvtss_f32(_mm_shuffle_ps(row, row, _MM_SHUFFLE(2, 2, 2, 2)));
    const float length = sqrtf((yFirst ? y * y + x * x : x * x + y * y) + z * z);
    result.v = row;
    if (length != 0.0f) result.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), row);
    return length;
}

// Also a function at 0x1403311b0.
inline int IsEqual(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    return a.m[0][0] == b.m[0][0] && a.m[0][1] == b.m[0][1] && a.m[0][2] == b.m[0][2] && a.m[0][3] == b.m[0][3] &&
           a.m[1][0] == b.m[1][0] && a.m[1][1] == b.m[1][1] && a.m[1][2] == b.m[1][2] && a.m[1][3] == b.m[1][3] &&
           a.m[2][0] == b.m[2][0] && a.m[2][1] == b.m[2][1] && a.m[2][2] == b.m[2][2] && a.m[2][3] == b.m[2][3] &&
           a.m[3][0] == b.m[3][0] && a.m[3][1] == b.m[3][1] && a.m[3][2] == b.m[3][2] && a.m[3][3] == b.m[3][3];
}
}

// Makes a function the only map event action of the game; returns its number.
int SetMapEventCallback(MapEventFunctor<void>::Callback callback) {
    ClearMapEventFunctors();
    g_141587868.push_back(new (nullptr, -1, nullptr) MapEventFunctor<void>(g_141587860, callback));
    return g_141587860++;
}

static Job::HandlePrefix* SubmitJob(Job::QueuePrefix* queue, Stage* receiver, Stage::JobCallback callback,
                                    void* owner) {
    return queue->Submit(new (nullptr, -1, nullptr) Job::Functor<Stage>(receiver, callback), owner);
}

Job::HandlePrefix* Stage::RegisterJob(Job::QueuePrefix* queue, Stage* receiver, JobCallback callback, void* owner) {
    Job::HandlePrefix* job = SubmitJob(queue, receiver, callback, owner);
    if (job) m_jobs.push_back(job);
    return job;
}

// The same with SubmitJob expanded, too, as in the loops that queue the objects.
__forceinline Job::HandlePrefix* Stage::RegisterJobImpl(Job::QueuePrefix* queue, Stage* receiver,
                                                        JobCallback callback, void* owner) {
    Job::HandlePrefix* job =
        queue->Submit(new (nullptr, -1, nullptr) Job::Functor<Stage>(receiver, callback), owner);
    if (job) m_jobs.push_back(job);
    return job;
}

inline Stage::Area::Area()
    : m_physics00(nullptr),
      m_world08(nullptr),
      m_file10(nullptr),
      m_light18(nullptr),
      m_shader20(nullptr),
      m_stage28(-1),
      m_unknown30(nullptr),
      m_lighting98(-1) {}

Stage::Stage()
    : m_ready18(0),
      m_unknown1c(0),
      m_unknown20(1),
      m_unknown24(1),
      m_unknown28(1),
      m_area2c(-1),
      m_resources(nullptr) {
    m_links.reserve(16);
    Common::Scene::GetInstancePtr()->GetEnvToonTextureId(m_env_texture);
    if (g_1415681c0 == nullptr) m_resources = new (nullptr, -1, nullptr) Common::SceneResourceManager;
}

__forceinline void Stage::ReleaseImpl() {
    Clear();
    m_main.Release();
    for (int i = 0; i < sizeof(m_areas) / sizeof(m_areas[0]); ++i) m_areas[i].Release();
    m_ready18 = 0;
    m_unknown1c = 0;
    m_unknown20 = 1;
    m_unknown24 = 1;
    m_unknown28 = 1;
    m_area2c = -1;
    m_links.clear();
    if (g_1415827e8) {
        SetMapEventCallback(sub_1402708a0);
    } else if (g_141585268) {
        SetMapEventCallback(sub_1403f6480);
    }
}

Stage::~Stage() {
    ReleaseImpl();
    Common::Scene::GetInstancePtr()->SetEnvToonTextureId(m_env_texture);
    if (m_resources != nullptr) {
        delete m_resources;
        m_resources = nullptr;
    }
}

void Stage::SetupShadow() {
    if (m_unknown20) {
        MapWorld* world = GetWorld();
        if (m_unknown1c && world && g_141568248) g_141568248->SetupWorld(world);
    }
}

void Stage::CollectShadow(void* arg) {
    if (m_unknown20) {
        MapWorld* world = GetWorld();
        if (m_unknown1c && world) world->ForwardToObjects3b40(arg, 0x8031, nullptr);
    }
}

__forceinline int Stage::GetStageImpl() {
    if (g_1415681e0->GetPlace() == PLACE_DEMO_STAGE && g_14157f588) return g_14157f588->GetStage();
    int stage = -1;
    if (m_area2c < 0 && g_1415827e8) stage = g_1415827e8->m_stage928;
    if (static_cast<unsigned int>(m_area2c) < kAreas) stage = m_areas[m_area2c].m_stage28;
    return stage;
}

int Stage::GetStage() {
    return GetStageImpl();
}

void* Stage::GetUnknown4030() {
    if (m_area2c < 0) return m_main.m_unknown30;
    if (static_cast<unsigned int>(m_area2c) < kAreas) return m_areas[m_area2c].m_unknown30;
    return nullptr;
}

MapWorld* Stage::GetActiveWorld() {
    StageDemoSystem* system = g_1415681e0;
    if (!system->IsActive()) return nullptr;
    MapWorld* world = nullptr;
    switch (system->GetPlace()) {
    case PLACE_BATTLE:
        if (g_1415827e8 && static_cast<int>(g_141587a58.size()) > 0) world = g_141587a58[0];
        break;
    case PLACE_LOBBY:
        if (g_141585210) world = g_141585210->sub_1403b2c30();
        break;
    case PLACE_DEMO_STAGE:
        if (g_14157f588) world = g_14157f588->GetWorld();
        break;
    }
    return world;
}

MapPhysicsWorld* Stage::GetPhysics() {
    MapWorld* world = GetActiveWorld();
    return world ? world->m_physics : nullptr;
}

void Stage::Setup() {
    m_unknown1c = 1;
    if (m_ready18) return;
    SetMapEventCallback(OnMapEvent);
    if (m_main.m_file10) CreateArea(&m_main);
    for (int i = 0; i < sizeof(m_areas) / sizeof(m_areas[0]); ++i) {
        Area& area = m_areas[i];
        if (area.m_file10) CreateArea(&area);
    }
    MapWorld* active_world = GetActiveWorld();
    SetupArea(&m_main, active_world);
    for (int i = 0; i < sizeof(m_areas) / sizeof(m_areas[0]); ++i) {
        Area& area = m_areas[i];
        SetupArea(&area, area.m_world08);
    }
    if (g_1415681c0 && g_1415681c0->m_objects4a68) g_1415681c0->m_objects4a68->sub_140269910(&m_links);
    if (MapWorld* world = GetWorld()) {
        if (GetStageImpl() == kStageLobby) sub_1403f53d0(world);
    }
    m_ready18 = 1;
}

int Stage::IsReady() {
    if (m_main.m_file10 && !m_main.m_file10->vf10()) return 0;
    if (m_main.m_shader20 && !m_main.m_shader20->IsLoaded()) return 0;
    for (int i = 0; i < sizeof(m_areas) / sizeof(m_areas[0]); ++i) {
        if (m_areas[i].m_file10 && !m_areas[i].m_file10->vf10()) return 0;
        if (m_areas[i].m_shader20 && !m_areas[i].m_shader20->IsLoaded()) return 0;
    }
    Common::SceneResourceManager* resources = g_1415681c0 ? g_1415681c0->m_resources4a98 : m_resources;
    if (resources && !resources->IsLoadCompleted()) {
        resources->Update();
        return 0;
    }
    PrepareArea(&m_main, 27);
    for (int i = 0; i < sizeof(m_areas) / sizeof(m_areas[0]); ++i) PrepareArea(&m_areas[i], i + 28);
    if (m_main.m_world08 && !sub_140346590(m_main.m_world08)) return 0;
    for (int i = 0; i < sizeof(m_areas) / sizeof(m_areas[0]); ++i) {
        if (m_areas[i].m_world08 && !sub_140346590(m_areas[i].m_world08)) return 0;
    }
    return 1;
}

void Stage::RunArea(Job::HandlePrefix* job) {
    AnimateObject(static_cast<MapObject*>(job->GetTarget()));
}

__forceinline void Stage::UpdateWorldImpl(float delta) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    const Eva::EmCamera* camera = scene ? scene->GetMainCamera() : nullptr;
    MapWorld* world = GetWorld();
    if (camera) sub_14033b880(camera, 0.0f);
    if (world) world->Update1f8(delta);
    if (scene) scene->SetBgTransparent(0);
}

void Stage::UpdateWorld(Job::HandlePrefix*) {
    UpdateWorldImpl(Common::GetFrameDelta());
}

void Stage::UpdateLinks(Job::HandlePrefix* job) {
    MoveLinks(Common::GetFrameDelta());
    MonitorLock lock(m_monitor);
    Remove(job);
}

void Stage::Load(const FileHeader* file) {
    if (file == nullptr) return;
    const char* names[kAreas];
    const FileRecord* record = static_cast<const FileRecord*>(file->GetSection30());
    if (record) {
        const char* texts = reinterpret_cast<const char*>(file);
        names[0] = GetName48(record, texts, 0);
        names[1] = GetName48(record, texts, 1);
        names[2] = GetName48(record, texts, 2);
        names[3] = GetName48(record, texts, 3);
        GetName08(record, texts);  // the result is not used
    } else {
        for (int i = 0; i < kAreas; ++i) names[i] = nullptr;
    }
    for (int i = 0; i < sizeof(m_areas) / sizeof(m_areas[0]); ++i) LoadArea(&m_areas[i], names[i], 1);
}

void Stage::Area::Release() {
    if (m_physics00) m_physics00->ProcessCommands();
    if (m_world08) {
        MapWorld::Destroy(reinterpret_cast<WorldIndexView*>(m_world08)->m_index18, 0);
        m_world08 = nullptr;
    }
    if (m_physics00) {
        m_physics00->ProcessCommands();
        m_physics00->RemoveReference();
        m_physics00 = nullptr;
    }
    if (m_file10) {
        delete m_file10;
        m_file10 = nullptr;
    }
    if (m_light18) {
        delete m_light18;
        m_light18 = nullptr;
    }
    Common::ReleaseFile(m_shader20);
    m_shader20 = nullptr;
    m_stage28 = -1;
    m_unknown30 = nullptr;
    m_objects38.clear();
    m_objects50.clear();
    m_objects68.clear();
    m_objects80.clear();
    m_lighting98 = -1;
}

void Stage::Release() {
    ReleaseImpl();
}

void Stage::SetupLobby(MapWorld* world) {
    if (world && GetStage() == kStageLobby) sub_1403f53d0(world);
}

void Stage::SortAll() {
    if (GetWorld()) {
        MapWorld::SortAll(0);
        MapWorld::SortAll(1);
    }
}

void Stage::MoveLinks(float delta) {
    if (m_area2c >= 0) return;
    MapWorld* world = GetActiveWorld();
    if (!world) return;
    for (unsigned int i = 0; i < m_links.size(); ++i) {
        const Link& link = m_links[i];
        MapObject* source = world->GetObject(link.m_source);
        MapObject* target = world->GetObject(link.m_target);
        if (!source || !target) continue;

        int physical = 0;
        if (MapNode* node = target->sub_140337380(0)) {
            const MapBodyId break_body = node->m_break_body;
            const MapBodyId body = node->m_body;
            if (break_body.IsValid()) {
                if (!node->m_breakable) continue;
                const unsigned short* data = static_cast<const unsigned short*>(node->m_data->GetBreakData());
                const unsigned short kind = data[3];
                if (kind != 0) physical = 1;
            } else if (body.IsValid()) {
                const unsigned short* data = reinterpret_cast<const NodeDataView*>(node->m_data)->GetBody();
                const unsigned short kind = data[3];
                if (kind != 0) physical = 1;
            }
        }

        MapObjectModel* source_model = source->GetShownModel(source->m_shown_model);
        const Eva::Skeleton* skeleton = source_model ? source_model->m_skeletons[0] : nullptr;
        MapObjectModel* model = target->GetShownModel(target->m_shown_model);
        if (!model || !skeleton) continue;
        const Eva::EmMatrix& matrix = skeleton->GetNodeGlobalMatrix(link.m_node);
        model->SetMatrix(matrix);
        if (physical) {
            for (int j = 0; j < target->m_part_num; ++j) {
                if (MapNode* node = target->sub_140337380(j)) sub_14032e880(node, &matrix, delta, 1);
            }
            continue;
        }
        if (!IsEqual(target->m_matrix, source->m_matrix)) sub_140338ac0(target, source->m_matrix, 1);
        Eva::Skeleton* moved = model->m_skeletons[0];
        // Battle::SetTransformFromMatrix, expanded.
        Eva::Transform& transform = moved->GetNodeLocalTransform(0);
        Eva::EmMatrix basis;
        const float z = NormalizeAxis<true>(basis.Row(2), matrix.m[2]);
        const float y = NormalizeAxis<true>(basis.Row(1), matrix.m[1]);
        const float x = NormalizeAxis<false>(basis.Row(0), matrix.m[0]);
        transform.scale.Set(x, y, z, 1.0f);
        Battle::SetRotationFromBasis(&transform.rotate, &basis);
        transform.translate = *reinterpret_cast<const Eva::EmVector*>(matrix.m[3]);
        moved->CalcNodeGlobalTransforms();
        moved->SolveNodeGlobalTransforms();
        moved->CalcNodeGlobalMatrices();
        moved->CalcNodeSkinMatrices(0);
    }
}

// Switches to one of the maps; `force` restarts the cutscene's view of it even without a change.
void Stage::SelectArea(int index, int force) {
    if (index < -1 || index > 3) return;
    StageDemoSystem* system = g_1415681e0;
    Common::SceneShaderParam* param = Common::SceneShaderParam::GetInstancePtr();
    const int bank = index >= 0;
    const int map = index < 0 ? 0 : index + 28;
    const int changed = force ? 1 : m_area2c != index;
    m_area2c = index;
    if (bank) {
        const int area = index < 0 ? 0 : static_cast<unsigned int>(index) >= kAreas ? 3 : index;
        if (Battle::CharacterFileHandle* file = m_areas[area].m_shader20) {
            if (const void* data = file->GetData()) {
                param->ClearBank(bank);
                param->Load(static_cast<const Common::SceneShaderParamFile*>(data), bank);
            }
        }
    }
    param->ApplyToAll(0, ~Common::SceneShaderParam::PART_MOTION_BLUR, bank);
    if (GetWorld()) {
        Singleton<Vfx::Manager>::GetInstancePtr()->Func39D0(0x802);
        if (StageBattleMap* battle = g_1415827e8) {
            StageBattleMapPart* part = &battle->m_partb50;
            if (part) part->sub_140276cd0();
            battle->sub_140267020();
            battle->sub_14026ad00();
        }
        MapWorld::RestartAt(map);
        if (changed) system->m_unknown28 = 1;
    }
    UpdateGlareImpl();

    Common::SceneResourceManager* resources = g_1415681c0 ? g_1415681c0->m_resources4a98 : m_resources;
    int texture = -1;
    if (m_area2c < 0) {
        texture = m_env_texture;
    } else if (static_cast<unsigned int>(m_area2c) < kAreas && resources) {
        Common::SceneResourceManager::TextureIds ids;
        resources->GetTextureIds(ids, m_areas[m_area2c].m_lighting98);
        texture = ids.env_toon;
    }
    if (texture != -1) Common::Scene::GetInstancePtr()->SetEnvToonTextureId(texture);
    Clear();
    {
        MonitorLock lock(m_monitor);
        RegisterJob(GetSection(19), this, &Stage::UpdateWorld, nullptr);
    }
    QueueAreaJobs(20);
}

// Tells the render pass whether the map has something in sub scene 18.
__forceinline void Stage::UpdateGlareImpl() {
    Common::GameRenderPassStateMgr* manager = Common::GameRenderPass::GetInstancePtr()->GetGRPStateMgr();
    if (!manager) return;
    int used = 0;
    if (m_area2c < 0) used = m_main.m_objects68.size() ? 1 : 0;
    if (static_cast<unsigned int>(m_area2c) < kAreas) used = m_areas[m_area2c].m_objects68.size() ? 1 : 0;
    Common::GameRenderPassState state;
    manager->GetCurrentState(state);
    state.unk18 = used;
    manager->UpdateState(state);
}

void Stage::UpdateGlare() {
    UpdateGlareImpl();
}

void Stage::QueueUpdateWorld(int section) {
    MonitorLock lock(m_monitor);
    RegisterJob(GetSection(section), this, &Stage::UpdateWorld, nullptr);
}

void Stage::QueueAreaJobs(int section) {
    Area& area = GetCurrentArea();
    std::vector<void*>& objects80 = area.m_objects80;
    std::vector<void*>& objects50 = area.m_objects50;
    std::vector<void*>& objects68 = area.m_objects68;
    std::vector<void*>& objects38 = area.m_objects38;
    for (int i = 0; i < static_cast<int>(objects38.size()); ++i) {
        void* object = objects38.at(i);
        MonitorLock lock(m_monitor);
        RegisterJobImpl(GetSection(section), this, &Stage::RunArea, object);
    }
    for (int i = 0; i < static_cast<int>(objects68.size()); ++i) {
        void* object = objects68.at(i);
        MonitorLock lock(m_monitor);
        RegisterJobImpl(GetSection(section), this, &Stage::RunArea, object);
    }
    for (int i = 0; i < static_cast<int>(objects50.size()); ++i) {
        void* object = objects50.at(i);
        MonitorLock lock(m_monitor);
        RegisterJobImpl(GetSection(section), this, &Stage::RunArea, object);
    }
    for (int i = 0; i < static_cast<int>(objects80.size()); ++i) {
        void* object = objects80.at(i);
        MonitorLock lock(m_monitor);
        RegisterJobImpl(GetSection(section), this, &Stage::RunArea, object);
    }
}

void Stage::UpdateAreaObjects() {
    Area& area = GetCurrentArea();
    std::vector<void*>& objects80 = area.m_objects80;
    std::vector<void*>& objects50 = area.m_objects50;
    std::vector<void*>& objects68 = area.m_objects68;
    std::vector<void*>& objects38 = area.m_objects38;
    for (int i = 0; i < static_cast<int>(objects38.size()); ++i) AnimateObject(static_cast<MapObject*>(objects38.at(i)));
    for (int i = 0; i < static_cast<int>(objects68.size()); ++i) AnimateObject(static_cast<MapObject*>(objects68.at(i)));
    for (int i = 0; i < static_cast<int>(objects50.size()); ++i) AnimateObject(static_cast<MapObject*>(objects50.at(i)));
    for (int i = 0; i < static_cast<int>(objects80.size()); ++i) AnimateObject(static_cast<MapObject*>(objects80.at(i)));
}

void Stage::AnimateObject(MapObject* object) {
    if (!object) return;
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    const Eva::EmCamera* camera = scene ? scene->GetMainCamera() : nullptr;
    Common::MapShadowManager* shadows = g_141568248;
    if (camera) sub_140339090(object, camera, 1.0f, -1, 1, 1);
    if (shadows) sub_140339550(object, shadows->GetShadow(), 1.0f, -1, 1, 1);
}

void Stage::EnableObject(const char* name, int enable) {
    if (!name) return;
    MapWorld* world = GetWorld();
    if (!world) return;
    MapObjectList* list = nullptr;
    MapObject* object = world->FindObjectOrList(name, &list);
    MapPhysicsWorld* physics = world->m_physics;
    physics->m_monitor.Lock();
    if (object) {
        if (enable) {
            object->Wake(1, 1);
            object->ClearFlag10000(1);
        } else {
            object->sub_140337650(0, 0, 1);
            object->SetFlag10000(0);
        }
    }
    physics->m_monitor.Unlock();
}

void Stage::EnableShip(int enable) {
    MapWorld* world = GetWorld();
    if (!world) return;
    MapObjectList* list = nullptr;
    MapObject* object = world->FindObjectOrList("NLBY20_FreezaShip", &list);
    MapPhysicsWorld* physics = world->m_physics;
    physics->m_monitor.Lock();
    if (object) {
        if (enable) {
            object->Wake(1, 1);
        } else {
            object->sub_140337650(0, 1, 0);
        }
    }
    physics->m_monitor.Unlock();
}

void Stage::UpdateWorld(float delta) {
    UpdateWorldImpl(delta);
}

void Stage::UpdatePhysics(float delta) {
    if (delta > 0.0f) {
        MapPhysicsWorld* physics = GetCurrentPhysics();
        if (physics) sub_14020ef00(physics, delta);
    }
}

void Stage::StepWorld(float delta) {
    if (MapWorld* world = GetWorld()) sub_14034a750(world, GetSection(16), delta, 0, 0, 0);
}

void Stage::QueueUpdate(float delta) {
    MapWorld* world = GetWorld();
    if (!world) return;
    world->SetObjectsEnabled(0);
    world->QueueUpdate(reinterpret_cast<MapJobQueue*>(GetSection(8)), delta, 0);
    MonitorLock lock(m_monitor);
    RegisterJob(GetSection(8), this, &Stage::UpdateLinks, nullptr);
}

void Stage::QueueDraw() {
    if (!m_unknown20 || !m_unknown1c) return;
    MapWorld* world = GetWorld();
    if (!world) return;
    if (world->m_draw_num390) {
        const MapWorld::DrawLists::iterator end = world->m_draw_lists390.end();
        for (MapWorld::DrawLists::iterator it = world->m_draw_lists390.begin(); it != end; ++it) {
            std::vector<MapObject*>& list = it->second;
            if (list.size()) {
                MonitorLock lock(m_monitor);
                RegisterJob(GetSection(23), this, &Stage::DrawListJob, &list);
            }
        }
    }
    std::vector<void*>& objects = GetCurrentArea().m_objects38;
    for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
        if (!m_unknown24) {
            std::string name(static_cast<MapObject*>(objects.at(i))->m_name.c_str());
            if (name.find("_meteo") != std::string::npos) continue;
        }
        MapObject* object = static_cast<MapObject*>(objects.at(i));
        if (!object || object->m_world != world || !object->m_unknown020) continue;
        MapObjectModel* model = object->GetShownModel(object->m_shown_model);
        if (model && model->IsUnknownB9a0()) continue;
        if (object->m_in_draw_list390 || (object->m_flags & 0x48)) continue;
        MonitorLock lock(m_monitor);
        RegisterJob(GetSection(23), this, &Stage::DrawObjectJob, object);
    }
}

void Stage::QueueDrawModels() {
    Job::QueuePrefix* queue = GetSection(22);
    MapWorld* world = GetWorld();
    if (!world) return;
    if (world->m_draw_num3a0) {
        const MapWorld::DrawLists::iterator end = world->m_draw_lists3a0.end();
        for (MapWorld::DrawLists::iterator it = world->m_draw_lists3a0.begin(); it != end; ++it) {
            queue->Submit(new (nullptr, -1, nullptr) Job::Functor<Stage>(this, &Stage::DrawModelListJob), &it->second);
        }
    }
    std::vector<void*>& objects = GetCurrentArea().m_objects38;
    for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
        if (!m_unknown24) {
            std::string name(static_cast<MapObject*>(objects.at(i))->m_name.c_str());
            if (name.find("_meteo") != std::string::npos) continue;
        }
        MapObject* object = static_cast<MapObject*>(objects.at(i));
        if (!object || object->m_world != world || !object->m_unknown020) continue;
        MapObjectModel* model = object->GetShownModel(object->m_shown_model);
        if (model && model->IsUnknownB9b0()) continue;
        if (object->m_in_draw_list390) continue;
        const unsigned int flags = object->m_flags;
        if ((flags & 0x48) || !(flags & 2)) continue;
        SubmitJob(queue, this, &Stage::DrawModelJob, object);
    }
}

void Stage::QueueDraw16() {
    if (!m_unknown20 || !m_unknown1c) return;
    if (m_area2c < 0) {
        for (std::vector<void*>::iterator it = m_main.m_objects50.begin(); it != m_main.m_objects50.end();) {
            MonitorLock lock(m_monitor);
            void* object = *it;
            RegisterJobImpl(GetSection(23), this, &Stage::DrawSubScene16Job, object);
            ++it;
        }
    }
    if (static_cast<unsigned int>(m_area2c) < kAreas) {
        for (std::vector<void*>::iterator it = m_areas[m_area2c].m_objects50.begin();
             it != m_areas[m_area2c].m_objects50.end();) {
            MonitorLock lock(m_monitor);
            void* object = *it;
            RegisterJobImpl(GetSection(23), this, &Stage::DrawSubScene16Job, object);
            ++it;
        }
    }
}

void Stage::QueueDraw18() {
    if (!m_unknown20 || !m_unknown1c) return;
    if (m_area2c < 0) {
        for (std::vector<void*>::iterator it = m_main.m_objects68.begin(); it != m_main.m_objects68.end();) {
            MonitorLock lock(m_monitor);
            void* object = *it;
            RegisterJobImpl(GetSection(23), this, &Stage::DrawSubScene18Job, object);
            ++it;
        }
    }
    if (static_cast<unsigned int>(m_area2c) < kAreas) {
        for (std::vector<void*>::iterator it = m_areas[m_area2c].m_objects68.begin();
             it != m_areas[m_area2c].m_objects68.end();) {
            MonitorLock lock(m_monitor);
            void* object = *it;
            RegisterJobImpl(GetSection(23), this, &Stage::DrawSubScene18Job, object);
            ++it;
        }
    }
}

void Stage::DrawListJob(Job::HandlePrefix* job) {
    if (GetWorld()) {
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
        MapObjectModel* model = object->GetShownModel(object->m_shown_model);
        if (model) {
            int node = model->m_node_index;
            if (object->m_flags & 0x40) {
                // GUESS: the second entry holds the number, not an object.
                node = static_cast<int>(reinterpret_cast<__int64>(list->at(1)));
            }
            sub_140333db0(object, context, 0x71, reinterpret_cast<const MapDrawColor*>(&color), node);
        }
        device->PopPriority();
    }
    m_monitor.Lock();
    Remove(job);
    m_monitor.Unlock();
}

// Draws the entry of a draw list; both sides of its faces.
void DrawListUnculled(Eva::EmDrawContext* context, void* arg) {
    std::vector<MapObject*>* list = static_cast<std::vector<MapObject*>*>(arg);
    MapObject* object = list->at(0);
    if (object->m_flags & 0x40) list->at(1);
    MapDrawFlags color = {0, 0};
    Eva::EmCullMode mode;
    context->GetGeDeviceContext()->GetCullMode(mode);
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(0));
    sub_140334e10(object, context, 1, reinterpret_cast<const MapDrawColor*>(&color), 0);
    context->GetGeDeviceContext()->SetCullMode(mode);
}

// The same after setting two parameters of the materials as a vertex shader constant.
void DrawListMaterials(Eva::EmDrawContext* context, void* arg) {
    std::vector<MapObject*>* list = static_cast<std::vector<MapObject*>*>(arg);
    MapObject* object = list->at(0);
    if (object->m_flags & 0x40) list->at(1);
    MapObjectModel* model = object->GetShownModel(0);
    MapMaterialResource* resource = model->m_materials.size() > 0 ? model->m_materials[0] : nullptr;
    Eva::EmMaterialContainer* materials = resource->m_materials;
    const int num = materials->GetSize();
    for (int i = 0; i < num; ++i) {
        Eva::EmMaterial* material = materials->GetMaterial(i);
        float values[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        material->GetParameter(static_cast<Eva::EmShaderParamId>(27), &values[0], 1);
        material->GetParameter(static_cast<Eva::EmShaderParamId>(28), &values[1], 1);
        context->GetGDC()->SetVertexShaderConstantF(245, values, 1);
    }
    MapDrawFlags color = {0, 0};
    Eva::EmCullMode mode;
    context->GetGeDeviceContext()->GetCullMode(mode);
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(0));
    sub_140334e10(object, context, 1, reinterpret_cast<const MapDrawColor*>(&color), 0);
    context->GetGeDeviceContext()->SetCullMode(mode);
}

void DrawList(Eva::EmDrawContext* context, void* arg) {
    std::vector<MapObject*>* list = static_cast<std::vector<MapObject*>*>(arg);
    MapObject* object = list->at(0);
    if (object->m_flags & 0x40) list->at(1);
    MapDrawFlags color = {0, 0};
    sub_140334e10(object, context, 0, reinterpret_cast<const MapDrawColor*>(&color), 0);
}

void Stage::DrawModelListJob(Job::HandlePrefix* job) {
    if (GetWorld()) {
        Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
        Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
        std::vector<MapObject*>* list = static_cast<std::vector<MapObject*>*>(job->GetTarget());
        if (!list) {
            job->Detach();
            return;
        }
        MapObject* object = list->at(0);
        if (!object) {
            MonitorLock lock(m_monitor);
            Remove(job);
            return;
        }
        MapObjectModel* model = object->GetShownModel(object->m_shown_model);
        if (!model) {
            MonitorLock lock(m_monitor);
            Remove(job);
            return;
        }
        const unsigned int flag = sub_140342b10(1);
        int kind = (model->m_unknown1b8 & 1) << 1;
        kind |= object->HasMaterialFlag(flag) != 0;
        if (object->m_flags & 0x1000) kind = 4;
        Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
        switch (kind) {
        case 0: pass->CallRenderPassSubSceneProcedure(context, SubScene(11), DrawList, list); break;
        case 1: pass->CallRenderPassSubSceneProcedure(context, SubScene(9), DrawListUnculled, list); break;
        case 2: pass->CallRenderPassSubSceneProcedure(context, SubScene(12), DrawList, list); break;
        case 3: pass->CallRenderPassSubSceneProcedure(context, SubScene(10), DrawListUnculled, list); break;
        case 4: pass->CallRenderPassSubSceneProcedure(context, SubScene(13), DrawListMaterials, list); break;
        }
    }
    m_monitor.Lock();
    Remove(job);
    m_monitor.Unlock();
}

void Stage::DrawObjectJob(Job::HandlePrefix* job) {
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
    if (MapObject* object = static_cast<MapObject*>(job->GetTarget())) {
        object->Collect(context, object->m_world->m_physics ? 0x871 : 0xa71,
                        reinterpret_cast<const MapDrawColor*>(&color));
    }
    device->PopPriority();
    m_monitor.Lock();
    Remove(job);
    m_monitor.Unlock();
}

void Stage::DrawSubScene16Job(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (void* object = job->GetTarget()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(16), sub_140387100, object);
    }
    m_monitor.Lock();
    Remove(job);
    m_monitor.Unlock();
}

void Stage::DrawModelJob(Job::HandlePrefix* job) {
    GetWorld();  // the result is not used
    MapObject* object = static_cast<MapObject*>(job->GetTarget());
    if (!object) {
        MonitorLock lock(m_monitor);
        Remove(job);
        return;
    }
    MapObjectModel* model = object->GetShownModel(object->m_shown_model);
    if (!model) {
        MonitorLock lock(m_monitor);
        Remove(job);
        return;
    }
    const unsigned int flag = sub_140342b10(1);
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
    m_monitor.Lock();
    Remove(job);
    m_monitor.Unlock();
}

void Stage::DrawSubScene18Job(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (void* object = job->GetTarget()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(18), sub_1403873f0, object);
    }
    m_monitor.Lock();
    Remove(job);
    m_monitor.Unlock();
}

void Stage::PlayEffect(int type, int id, const Eva::EmVector* position, const Eva::EmVector* direction,
                       MapObject* object, int arg) {
    Vfx::Manager* manager = Singleton<Vfx::Manager>::GetInstancePtr();
    type = static_cast<unsigned int>(type) > 12 ? 11 : type;
    MobVfxParam param;
    param.m_effectId00 = id;
    if (object) {
        if (Slot* slot = FindFreeSlot()) {
            slot->SetObject(object);
            param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(slot);
        }
    }
    if (position) param.m_pos10 = *position;
    if (direction) param.m_dir20 = *direction;
    int bank = -1;
    if (arg != -1) {
        param.m_value58 |= 2;
        bank = sub_14026fc70(arg);
    }
    const int stage = GetStageImpl();
    if (sub_1403f7800()) {
        // Vfx::Manager keeps its current stage at +0x58.
        int current = stage;
        if (current < 0) current = *reinterpret_cast<const int*>(reinterpret_cast<const char*>(manager) + 0x58);
        if (current == kStageLobby && type == 0) bank = 5;
    }
    manager->Play(&param, type, bank, 0, -1, stage);
}

// Kind 4: puts the light shafts at the place of an object.
int OnLightShaftEvent(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void*, void*,
                      int) {  // 0x140383f20
    const char* object_name = GetMapString(action, 0);
    if (!object_name) return 0;
    // "@self" is the object of the event.
    MapObject* target = strcmp(object_name, "@self") == 0 ? object : world->FindObject(object_name);
    if (!target) return 0;
    Common::Scene::GetInstancePtr()->SetLightShaftSourcePosition(
        *reinterpret_cast<const Eva::EmVector*>(target->m_matrix.m[3]));
    return 1;
}

// Kind 16: starts an effect.
int OnEffectEvent(MapWorld*, const MapProperties* action, unsigned int event, MapObject* object, void*, void* other,
                  int) {  // 0x140383ba0
    if (!g_1415681e0) return 0;
    Stage* stage = g_1415681e0->GetStage();
    if (!stage || event == 8 || event == 32) return 0;
    Eva::EmMatrix matrix;
    if (other) {
        // The game sets only the place; the direction below comes from rows that were never set.
        matrix.Row(3).v = _mm_loadu_ps(reinterpret_cast<const float*>(static_cast<const char*>(other) + 0x180));
    } else {
        matrix = object->m_matrix;
    }
    const Eva::EmVector position = matrix.Row(3);
    const __m128 axis = _mm_loadu_ps(&Eva::EmMathConst::vZ.x);
    Eva::EmVector direction;
    direction.v = _mm_add_ps(
        _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(axis, axis, 0), matrix.Row(0).v),
                              _mm_mul_ps(_mm_shuffle_ps(axis, axis, 0x55), matrix.Row(1).v)),
                   _mm_mul_ps(_mm_shuffle_ps(axis, axis, 0xaa), matrix.Row(2).v)),
        Eva::EmMathConst::vW.v);
    const int id = GetMapInt(action, 0);
    const int type = GetMapInt(action, 1);
    const int follow = GetMapInt(action, 4);
    stage->PlayEffect(type, id, &position, &direction, follow ? object : nullptr, -1);
    return 1;
}

// Kind 102: lets an object follow a node of another one.
int OnLinkEvent(MapWorld* world, const MapProperties* action, unsigned int, MapObject* object, void*, void*,
                int) {  // 0x140383d60
    if (!g_1415681e0) return 0;
    Stage* stage = g_1415681e0->GetStage();
    if (!stage) return 0;
    const char* object_name = GetMapString(action, 0);
    if (!object_name) return 0;
    // "@self" is the object of the event.
    MapObject* source = strcmp(object_name, "@self") == 0 ? object : world->FindObject(object_name);
    if (!source) return 0;
    const int source_index = sub_140337480(source);
    const int node = GetMapInt(action, 1);
    const char* name = GetMapString(action, 2);
    if (!name) return 0;
    MapObject* target = world->FindObject(name);
    if (!target) return 0;
    stage->AddLink(source_index, node, sub_140337480(target));
    return 1;
}

int OnMapEvent(MapWorld* world, const MapProperties* action, unsigned int event, MapObject* object, void* node,
               void* other, int index) {  // 0x140383b70
    const int kind = static_cast<int>(action->m_kind) >> 16;
    switch (kind) {
    case 4: return OnLightShaftEvent(world, action, event, object, node, other, index);
    case 16: return OnEffectEvent(world, action, event, object, node, other, index);
    case 102: return OnLinkEvent(world, action, event, object, node, other, index);
    }
    return 1;
}

// Makes the map of an area once its file is there.
void Stage::PrepareArea(Area* area, int map) {
    if (!area->m_file10 || area->m_world08) return;
    std::string directory;
    std::string path(area->m_file10->vf07());
    directory = path;
    directory = directory.substr(0, directory.rfind('\\') + 1);
    if (map < 0 || map >= static_cast<int>(g_141587a58.size()) || !g_141587a58[map]) {
        const char* text = directory.c_str();
        const void* data = area->m_file10->vf05();
        area->m_world08 = sub_140343dd0(data, text, map, area->m_file10);
    }
    if (area->m_world08) area->m_world08->SetName("stage");
}

// Sorts the objects of a map into the lists of its area, by their names.
void Stage::SetupArea(Area* area, MapWorld* world) {
    if (!world) return;
    const int num = static_cast<int>(world->m_objects.size());
    for (int i = 0; i < num; ++i) {
        MapObject* object = world->GetObject(i);
        if (!object) continue;
        if (strncmp(object->m_name.c_str(), "ENVTEX", 6) == 0) {
            area->m_unknown30 = object->GetTextures(0);
        } else if (strncmp(object->m_name.c_str(), "REF", 3) == 0) {
            area->m_objects50.push_back(reinterpret_cast<void*&>(object));
        } else if (strncmp(object->m_name.c_str(), "WATER", 5) == 0) {
            area->m_objects68.push_back(reinterpret_cast<void*&>(object));
        } else {
            std::string name(object->m_name.c_str());
            if (name.find("GATE_") != std::string::npos) continue;
            if (name.find("hRISAN_Worm_Hole_") != std::string::npos) continue;
            if (name.find("NLBYpointMini_") != std::string::npos) continue;
            area->m_objects38.push_back(reinterpret_cast<void*&>(object));
        }
    }
}

namespace {
inline void SetUnknown58(MapWorld* world, void* value) {
    if (value) world->m_unknown058 = static_cast<const char*>(value);
}
}

// Gives a loaded map its callbacks, its lights and its physics.
void Stage::CreateArea(Area* area) {
    if (area->m_world08) {
        auto end = area->m_world08->m_objects.end();
        auto begin = area->m_world08->m_objects.begin();
        std::for_each(begin, end, [this](MapObject* object) {
            if (!object) return;
            // The member itself is the pointer to the callback.
            IMapDrawCallbackFunctor*& callback =
                reinterpret_cast<IMapDrawCallbackFunctor*&>(object->m_unknown218);
            if (callback) {
                delete callback;
                callback = nullptr;
            }
            callback = new (nullptr, -1, nullptr)
                MapDrawCallbackFunctor<Stage>(this, &Stage::DrawObjectCallback);
        });
    }
    if (area->m_world08) {
        area->m_world08->m_light->Reset();  // the game passes 0x100, which is not used
        if (area->m_light18) {
            delete area->m_light18;
            area->m_light18 = nullptr;
        }
        area->m_light18 = new (nullptr, -1, nullptr) StageLightUpdate;
        area->m_world08->m_light->SetUpdate(area->m_light18);
    }
    if (area->m_world08) {
        if (g_14157f588) SetUnknown58(area->m_world08, g_14157f588->sub_140251ed0());
        if (g_1415681c0) SetUnknown58(area->m_world08, g_1415681c0->m_unknown37d8);
    }
    if (area->m_world08) {
        if (!area->m_physics00) {
            StageWorldInfo info;
            info.m_unknownb8 = 0.1f;
            area->m_physics00 = sub_140303820(&info, 10000.0f, 1, 1, 1, 0);
            if (area->m_physics00) {
                hknpMaterial material;
                material.m_flags18 = 1;
                material.m_type20 = 0;
                material.m_dynamicFriction22 = 0x3f00;
                material.m_staticFriction24 = 0x3f00;
                material.m_restitution26 = 0;
                reinterpret_cast<StagePhysics*>(area->m_physics00)->AddMaterial("CommonChara", material);
            }
        }
        if (area->m_physics00) {
            reinterpret_cast<MapPhysicsWorld*>(area->m_physics00)->m_monitor.Lock();
            sub_140342fc0(area->m_world08, area->m_physics00);
            sub_140342ea0(area->m_world08, area->m_physics00);
            reinterpret_cast<MapPhysicsWorld*>(area->m_physics00)->m_monitor.Unlock();
        }
    }
    if (area->m_world08 && !area->m_world08->m_physics) {
        area->m_world08->AttachPhysics(reinterpret_cast<MapPhysicsWorld*>(area->m_physics00), 1, 1, 0u, 0);
    }
    if (area->m_world08) {
        area->m_world08->m_physics->m_monitor.Lock();
        for (int i = 0; i < static_cast<int>(area->m_world08->m_objects.size()); ++i) {
            MapObject* object = area->m_world08->GetObject(i);
            if (!object) continue;
            if (object->m_name.c_str()[0] == 'H' || strncmp(object->m_name.c_str(), "BFsinh", 6) == 0) {
                object->SetContactPointCallback(sub_14001f580);
                object->SetUpdateCallback(sub_14001f580);
            }
        }
        area->m_world08->m_physics->m_monitor.Unlock();
    }
    if (area->m_world08) {
        const char* name = "Initialize";
        MapObject* object = area->m_world08->FindObject(name);
        const int mode = strcmp(name, "Initialize") != 0 ? 1 : 5;
        if (object) DefaultPhantomCallback(object, mode, this, -1);
    }
    if (Common::SceneResourceManager* resources = g_1415681c0 ? g_1415681c0->m_resources4a98 : m_resources) {
        resources->SetUp(Common::Scene::GetInstancePtr());
        resources->ReleaseFiles();
    }
}
}}
template class MapDrawCallbackFunctor<Game::Demo::Stage>;
}
