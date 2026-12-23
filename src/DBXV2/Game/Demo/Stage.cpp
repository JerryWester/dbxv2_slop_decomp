#include "XG/Heap.h"
#include <math.h>
#include "Game/Demo/Stage.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Eva/Skeleton.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/MapShadowManager.h"
#include "Game/Common/SceneResourceManager.h"
#include "Game/Demo/FileName.h"
#include "Job/Functor.h"
#include "XG/MapEvent.h"
#include "XG/MapObject.h"
#include "XG/MapWorld.h"
#include "render_pass_x64/Game/Common/Scene.h"
#undef GetObject

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern std::vector<IMapEventFunctor*> g_141587868;
extern int g_141587860;                 // number of the next map event functor
extern std::vector<MapWorld*> g_141587a58;
void sub_140338ac0(MapObject* object, const Eva::EmMatrix& matrix, int arg);
void sub_14032e880(MapNode* node, const Eva::EmMatrix* matrix, float delta, int flag);
int sub_140346590(MapWorld* world);     // GUESS: whether its files are ready
void sub_14033b880(const Eva::EmCamera* camera, float arg);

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

namespace Job {
inline Helper::~Helper() { Clear(); }
}

namespace Game { namespace Demo {

// Views of other systems, only what is used here. GUESS: names.
struct StageDemoSystem {
    int IsActive() const;  // 0x140043140 (folded)
    int GetPlace() const;  // 0x1403794b0
};
enum { PLACE_BATTLE = 0, PLACE_LOBBY = 1, PLACE_DEMO_STAGE = 3 };
extern StageDemoSystem* g_1415681e0;

struct StageBattleMap {
    unsigned char unknown000[0x928];
    int m_stage928;
};
extern StageBattleMap* g_1415827e8;

struct StageBattleObjects {
    void sub_140269910(void* links);
};
struct StageBattle {
    unsigned char unknown0000[0x4a68];
    StageBattleObjects* m_objects4a68;
    unsigned char unknown4a70[0x28];
    Common::SceneResourceManager* m_resources4a98;
};
extern StageBattle* g_1415681c0;

struct StageDemoStage {
    int GetStage() const;       // 0x1402a6bb0 (folded)
    MapWorld* GetWorld();       // 0x1402b4d10
};
extern StageDemoStage* g_14157f588;

struct StageLobbyMap {
    MapWorld* sub_1403b2c30();
};
extern StageLobbyMap* g_141585210;
extern void* g_141585268;  // the lobby, null outside of it
extern Common::MapShadowManager* g_141568248;

void sub_1403f53d0(MapWorld* world);

// The map event handlers of the battle, the lobby and the cutscene.
int sub_1402708a0(MapWorld*, const MapProperties*, unsigned int, MapObject*, void*, void*, int);
int sub_1403f6480(MapWorld*, const MapProperties*, unsigned int, MapObject*, void*, void*, int);
int sub_140383b70(MapWorld*, const MapProperties*, unsigned int, MapObject*, void*, void*, int);

namespace {
enum { kStageLobby = 42 };  // "NLBY"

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

inline Stage::Area::Area()
    : m_physics00(nullptr),
      m_world08(nullptr),
      m_file10(nullptr),
      m_file18(nullptr),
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
    for (int i = 0; i < kAreas; ++i) m_areas[i].Release();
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
    SetMapEventCallback(sub_140383b70);
    if (m_main.m_file10) CreateArea(&m_main);
    for (int i = 0; i < kAreas; ++i) {
        Area& area = m_areas[i];
        if (area.m_file10) CreateArea(&area);
    }
    SetupArea(&m_main, GetActiveWorld());
    for (int i = 0; i < kAreas; ++i) {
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
    for (int i = 0; i < kAreas; ++i) {
        if (m_areas[i].m_file10 && !m_areas[i].m_file10->vf10()) return 0;
        if (m_areas[i].m_shader20 && !m_areas[i].m_shader20->IsLoaded()) return 0;
    }
    Common::SceneResourceManager* resources = g_1415681c0 ? g_1415681c0->m_resources4a98 : m_resources;
    if (resources && !resources->IsLoadCompleted()) {
        resources->Update();
        return 0;
    }
    StepArea(&m_main, 27);
    for (int i = 0; i < kAreas; ++i) StepArea(&m_areas[i], i + 28);
    if (m_main.m_world08 && !sub_140346590(m_main.m_world08)) return 0;
    for (int i = 0; i < kAreas; ++i) {
        if (m_areas[i].m_world08 && !sub_140346590(m_areas[i].m_world08)) return 0;
    }
    return 1;
}

void Stage::RunArea(Job::HandlePrefix* job) {
    RunAreaImpl(job->GetTarget());
}

void Stage::UpdateWorld(Job::HandlePrefix*) {
    const float delta = Common::GetFrameDelta();
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    const Eva::EmCamera* camera = scene ? scene->GetMainCamera() : nullptr;
    MapWorld* world = GetWorld();
    if (camera) sub_14033b880(camera, 0.0f);
    if (world) world->Update1f8(delta);
    if (scene) scene->SetBgTransparent(0);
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
    for (int i = 0; i < kAreas; ++i) LoadArea(&m_areas[i], names[i], 1);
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
    if (m_file18) {
        delete m_file18;
        m_file18 = nullptr;
    }
    Common::ReleaseFile(m_shader20);
    m_shader20 = nullptr;
    m_stage28 = -1;
    m_unknown30 = nullptr;
    m_unknown38.clear();
    m_unknown50.clear();
    m_unknown68.clear();
    m_unknown80.clear();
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
}}}
