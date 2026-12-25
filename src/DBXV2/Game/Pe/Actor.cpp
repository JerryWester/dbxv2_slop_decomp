#include "Game/Pe/Actor.h"

#include <math.h>
#include <string.h>

#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmVertexDeclaration.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Pe/Resource.h"
#include "Game/Pe/Shape.h"
#include "Game/Vfx/IVfxOwner.h"
#include "Job/Functor.h"
#include "PostFx/PostFxInterface.h"
#include "RenderPass/RenderPass.h"
#include "XG/Heap.h"

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<PostFx::PostFxInterface>;

namespace Job {

inline Helper::~Helper() { Clear(); }

}  // namespace Job

namespace Game {
namespace Pe {

// Partial views of the battle and the pause state; names are GUESSES.
struct PauseState {
    int IsStopped();  // 0x1403795a0
};
struct BattleSystem {
    int sub_140156120(void* mob);  // the battle stands still
    int IsPaused();                // 0x140156310
    int GetFlagC0();               // 0x140156190
};
extern PauseState* dat_1415681e0;
extern BattleSystem* g_1415681c0;

namespace {

struct Vertex {
    float x, y, z;
    unsigned int color;
    float u, v;
};
static_assert(sizeof(Vertex) == 0x18, "Pe::Vertex size");

enum { RING_DIVISIONS = 32, WAVE_ROWS = 11, WAVE_COLUMNS = 12 };

const float kSin[RING_DIVISIONS + 1] = {
    0.0f, 0.19509032f, 0.38268343f, 0.55557024f, 0.70710677f, 0.8314696f,
    0.9238795f, 0.98078525f, 1.0f, 0.9807853f, 0.92387956f, 0.8314696f,
    0.70710677f, 0.55557024f, 0.38268346f, 0.19509034f, 2.4335929e-08f, -0.1950903f,
    -0.3826834f, -0.5555702f, -0.70710677f, -0.8314696f, -0.9238795f, -0.98078525f,
    -1.0f, -0.9807853f, -0.92387956f, -0.83146966f, -0.7071068f, -0.55557024f,
    -0.3826835f, -0.19509037f, 0.0f,
};
const float kCos[RING_DIVISIONS + 1] = {
    1.0f, 0.9807853f, 0.9238795f, 0.8314696f, 0.70710677f, 0.55557024f,
    0.38268343f, 0.19509034f, 1.2167964e-08f, -0.19509031f, -0.38268343f, -0.55557024f,
    -0.70710677f, -0.8314696f, -0.9238795f, -0.98078525f, -1.0f, -0.9807853f,
    -0.92387956f, -0.83146966f, -0.7071068f, -0.55557024f, -0.38268346f, -0.19509035f,
    -3.6503895e-08f, 0.19509028f, 0.3826834f, 0.5555702f, 0.70710677f, 0.8314696f,
    0.9238795f, 0.98078525f, 1.0f,
};

template <class T>
inline T Min(T a, T b) {
    return a < b ? a : b;
}

template <class T>
inline T Max(T a, T b) {
    return a > b ? a : b;
}

inline unsigned int ToChannel(float value) {
    const unsigned int channel = static_cast<unsigned int>(Max(value * 255.0f, 0.0f));
    return Min(channel, 0xffu);
}

inline unsigned int ToArgb(const Eva::EmColor& color) {
    unsigned int rgb = ToChannel(color.r);
    rgb = rgb << 8 | ToChannel(color.g);
    rgb = rgb << 8 | ToChannel(color.b);
    return (rgb & 0xffffff) | ToChannel(color.a) << 24;
}

inline Eva::EmVector Scale(const Eva::EmVector& v, float s) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(v.v, _mm_set1_ps(s));
    return r;
}

// The positions of the particles are read and written without regard to
// alignment, unlike the other vectors.
inline Eva::EmVector LoadUnaligned(const Eva::EmVector& v) {
    Eva::EmVector r;
    r.v = _mm_loadu_ps(&v.x);
    return r;
}

inline void StoreUnaligned(Eva::EmVector& v, const Eva::EmVector& value) {
    _mm_storeu_ps(&v.x, value.v);
}

inline Eva::EmVector TransformPoint(const Eva::EmVector& p, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(p.y), m.r[1])),
                                _mm_mul_ps(_mm_set1_ps(p.z), m.r[2])), m.r[3]);
    return r;
}

struct TexCoord {
    float u, v;
};

// The point of the screen texture behind a position. The size of the viewport
// is asked for but has no effect on the result.
inline TexCoord Project(const Eva::EmVector& position, const Eva::EmMatrix& wvp) {
    const Afx::IFramework* framework = Afx::IFramework::GetInstance();
    framework->GetViewportWidth();
    framework->GetViewportHeight();
    const Eva::EmVector p = TransformPoint(position, wvp);
    const float w = 1.0f / p.w;
    TexCoord result;
    result.u = (p.x * w + 1.0f) * 0.5f;
    result.v = (1.0f - p.y * w) * 0.5f;
    return result;
}

inline void SetVertex(Vertex& vertex, const Eva::EmVector& position, unsigned int color, const TexCoord& texcoord) {
    vertex.x = position.x;
    vertex.y = position.y;
    vertex.z = position.z;
    vertex.color = color;
    vertex.u = texcoord.u;
    vertex.v = texcoord.v;
}

// Finds the two keys around a time and the weight of the second.
inline float FindKeys(const KeyFrame*& a, const KeyFrame*& b, const KeyFrame* keys, unsigned short count,
                      const FrameTime& time) {
    unsigned short index = 0;
    for (unsigned short i = 0; i < count; ++i) {
        if (static_cast<short>(time.value >> 16) < keys[i].frame) {
            break;
        }
        index = i;
    }
    const int last = count - 1;
    a = &keys[index];
    b = &keys[index + 1 < last ? index + 1 : last];
    if (a->frame < b->frame) {
        return static_cast<float>(static_cast<short>(time.value >> 16) - a->frame) /
               static_cast<float>(b->frame - a->frame);
    }
    return 0.0f;
}

}  // namespace

Actor::Actor()
    : m_resource(nullptr), m_flags(0), m_time(0), m_last_time(0), m_length(0), m_owner(nullptr), m_node(-1),
      m_position(Eva::EmMathConst::vW), m_offset(Eva::EmMathConst::vW), m_screen(0), m_edge(-1), m_playing(0),
      m_update_queue(nullptr), m_draw_queue(nullptr), m_active(1), m_unk164(0) {
    m_player.SetActor(this);
}

__forceinline void Actor::Release() {
    m_player.Reset();
    m_playing = 0;
    m_owner = nullptr;
    Clear();
}

Actor::~Actor() {
    Release();
}

void Actor::Start(const ActorParam& param) {
    if (m_resource == nullptr) {
        return;
    }
    const EffectFile* file = param.file;
    if (file == nullptr) {
        file = m_resource->GetData();
        if (file == nullptr) {
            return;
        }
    }
    const EffectData* data = file->GetEffect(param.id);
    if (data == nullptr) {
        return;
    }
    m_time = FrameTime(0);
    m_last_time = FrameTime(static_cast<int>(-Common::GetFrameDelta() * (60.0f * 65536.0f)));
    m_length = FrameTime(data->length << 16);
    m_owner = param.owner;
    m_node = -1;
    if (param.owner != nullptr && param.bone >= 0) {
        m_node = param.owner->vf06(reinterpret_cast<void*>(static_cast<size_t>(static_cast<unsigned int>(param.bone))));
    }
    m_position = param.position;
    m_offset = param.position;
    m_screen = param.screen;
    m_edge = param.value3c;
    m_flags = 0;
    if (data->flags & EffectData::FLAG_LOOP) {
        m_flags |= FLAG_LOOP;
    }
    if (data->flags & EffectData::FLAG_FOLLOW) {
        m_flags |= FLAG_FOLLOW;
    }
    m_flags |= FLAG_FIRST;
    m_player.Start(data, m_resource->GetSampler(), m_screen);
    m_playing = 1;
    RegisterJob(m_update_queue, this, &Actor::UpdateJob, nullptr);
    RegisterJob(m_draw_queue, this, &Actor::DrawJob, nullptr);
}

void Actor::Apply() {
    m_player.Update(static_cast<unsigned short>(m_time.value >> 16), 0x79f);
}

void Actor::Stop(Vfx::IVfxOwner* owner) {
    if (m_owner == owner) {
        m_flags = (m_flags & ~(FLAG_LOOP | FLAG_FOLLOW)) | FLAG_STOP;
    }
}

unsigned short Actor::GetPriority() {
    return m_player.GetPriority();
}

int Actor::GetScreens() {
    return m_player.GetScreens();
}

void Actor::sub_14079a220(Vfx::IVfxOwner* owner) {
    if (m_owner == owner) {
        m_flags = (m_flags & ~(FLAG_LOOP | FLAG_FOLLOW)) | FLAG_STOP | FLAG_RESET;
    }
}

void Actor::Detach(Vfx::IVfxOwner* owner) {
    if (owner == m_owner) {
        Release();
    }
}

void Actor::Reset() {
    Release();
}

void Actor::vf01() {
    m_player.Apply();
}

void Actor::Draw(Eva::EmDrawContext* context) {
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    shader->SetWorldMatrix(Eva::EmMathConst::mIdentity);
    device->SetZBufferState(1, 1);
    m_player.Draw(context);
}

void Actor::SetTime(const FrameTime& time) {
    m_time = time;
}

void Actor::RegisterJobs(Job::QueuePrefix* update_queue, Job::QueuePrefix* draw_queue) {
    Clear();
    m_update_queue = update_queue;
    m_draw_queue = draw_queue;
    if (IsPlaying()) {
        RegisterJob(update_queue, this, &Actor::UpdateJob, nullptr);
        RegisterJob(draw_queue, this, &Actor::DrawJob, nullptr);
    }
}

void Actor::Update() {
    if (!(m_flags & FLAG_FIRST)) {
        m_last_time = m_time;
        FrameTime step(static_cast<int>(Common::GetFrameDelta() * (60.0f * 65536.0f)));
        if (g_1415681c0 != nullptr && g_1415681c0->sub_140156120(nullptr)) {
            step = FrameTime(0);
        }
        if (dat_1415681e0->IsStopped()) {
            step = FrameTime(0);
        }
        if (g_1415681c0 != nullptr && g_1415681c0->IsPaused()) {
            step = FrameTime(0);
        }
        if (m_owner != nullptr && !m_owner->vf04()) {
            step = m_owner->GetMotionStep();
        }
        if (m_flags & FLAG_RESET) {
            m_flags &= ~FLAG_RESET;
            Release();
            return;
        }
        m_time += step;
        if (m_time.value > m_length.value) {
            if (!(m_flags & FLAG_LOOP)) {
                Release();
                return;
            }
            m_time = FrameTime(0);
        }
    }
    if (m_owner != nullptr && m_node >= 0 && (m_flags & (FLAG_FIRST | FLAG_FOLLOW))) {
        m_owner->vf03(&m_position, m_node);
        m_position = m_offset + m_position;
    }
    m_player.Update(static_cast<unsigned short>(m_time.value >> 16), 0x60);
    m_flags &= ~FLAG_FIRST;
}

void Actor::DrawJob(Job::HandlePrefix* job) {
    if (!m_active) {
        return;
    }
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmShaderContext* shader = context->GetShaderContext();
    int unk48 = 0;
    const Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass->HasInitialGameRenderPassState()) {
        Common::GameRenderPassState state;
        pass->GetInitialGameRenderPassState(state);
        unk48 = state.unk48;
    }
    device->PushPriority();
    if (unk48 != 0) {
        device->SetPrioritySubScene(0x39);
    } else {
        device->SetPrioritySubScene(0x3a);
    }
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(2));
    BattleSystem* battle = g_1415681c0;
    if (battle != nullptr && battle->IsPaused() && battle->GetFlagC0()) {
        Eva::EmMatrix view;
        float near_z, far_z;
        shader->GetViewMatrix(view);
        shader->GetNearFar(near_z, far_z);
        device->SetPriorityUserDepth(TransformPoint(m_position, view).z, near_z, far_z);
    }
    device->ApplyPriority();
    Draw(context);
    device->PopPriority();
    device->ApplyPriority();
}

void Actor::UpdateJob(Job::HandlePrefix*) {
    Update();
}

Shape::Shape()
    : m_data(nullptr), m_sampler(0xffffffff), m_actor(nullptr), m_time(0), m_radius(0.0f),
      m_color(Eva::EmMathConst::cOne) {
    memset(m_params, 0, sizeof(m_params));
}

void Shape::Start(const ShapeData* data, unsigned int sampler) {
    if (data != nullptr) {
        m_data = data;
        m_sampler = sampler;
        m_time = FrameTime(0);
    }
}

void Shape::Draw(Eva::EmDrawContext* context) {
    if (m_data != nullptr) {
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        switch (m_data->type) {
        case ShapeData::TYPE_RING:
            DrawRing(context, m_radius * m_params[0], m_radius * m_params[1], m_radius * m_params[3], 0.0f);
            DrawRing(context, m_radius * m_params[2], m_radius, 0.0f, m_radius * m_params[4]);
            break;
        case ShapeData::TYPE_WAVE:
            DrawWave(context);
            break;
        }
        device->SetZBufferState(1, 1);
    }
}

void Shape::Update(const FrameTime& step) {
    if (m_data != nullptr) {
        m_time += step;
        if (m_time.value > m_data->length << 16) {
            m_data = nullptr;
            return;
        }
        switch (m_data->type) {
        case ShapeData::TYPE_RING:
            InterpolateRing(FrameTime(m_time));
            break;
        case ShapeData::TYPE_WAVE:
            InterpolateWave(FrameTime(m_time));
            break;
        }
    }
}

// How far the wave moves a point. It fades out from half of the radius on.
inline Eva::EmVector Shape::GetWave(const Eva::EmVector& position, const Eva::EmVector& center,
                                    const Eva::EmVector& front) const {
    const Eva::EmVector offset = position - center;
    const float distance = sqrtf(offset.y * offset.y + offset.x * offset.x + offset.z * offset.z);
    float weight;
    if (distance >= m_radius) {
        weight = 0.0f;
    } else if (distance >= m_radius * 0.5f) {
        weight = m_radius / (distance + 0.1f);
    } else {
        weight = 1.0f;
    }
    const float time = static_cast<float>(m_time.value & 0xffff) / 65536.0f + static_cast<float>(m_time.value >> 16);
    const float phase = time * (0.5f / m_params[0]) - distance / m_params[2];
    return Scale(Scale(Scale(Scale(Scale(front, 2.0f), weight), m_params[1]), sinf(phase)), cosf(phase));
}

// A grid that moves towards the camera and back in waves around the actor.
void Shape::DrawWave(Eva::EmDrawContext* context) {
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    enum { VERTEX_COUNT = WAVE_ROWS * (WAVE_COLUMNS * 2 + 2) };
    Vertex* vertices = static_cast<Vertex*>(device->AllocCommandBuffer(VERTEX_COUNT * sizeof(Vertex), 16));
    Eva::EmMatrix view;
    shader->GetViewMatrix(view);
    const Eva::EmVector right(view.m[0][0], view.m[1][0], view.m[2][0], 0.0f);
    const Eva::EmVector up(view.m[0][1], view.m[1][1], view.m[2][1], 0.0f);
    const Eva::EmVector front(view.m[0][2], view.m[1][2], view.m[2][2], 0.0f);
    Eva::EmMatrix wvp;
    shader->GetWVP(wvp);
    const Eva::EmVector center = m_actor->GetPosition() - Scale(front, m_data->depth);
    const unsigned int color = ToArgb(m_color);
    const float size = m_radius * 2.0f / WAVE_ROWS;
    Eva::EmVector position = center - Scale(right, m_radius) + Scale(up, m_radius);
    const Eva::EmVector step_right = Scale(right, size);
    const Eva::EmVector step_up = Scale(up, size);
    Vertex* vertex = vertices;
    for (int row = 0; row < WAVE_ROWS; ++row) {
        for (int column = 0; column < WAVE_COLUMNS; ++column) {
            if (row == 0) {
                SetVertex(*vertex, position, color, Project(position + GetWave(position, center, front), wvp));
            } else {
                *vertex = vertex[-(WAVE_COLUMNS * 2 + 1)];
                position = Eva::EmVector(vertex->x, vertex->y, vertex->z, 1.0f);
            }
            ++vertex;
            position = position - step_up;
            SetVertex(*vertex, position, color, Project(position + GetWave(position, center, front), wvp));
            ++vertex;
            position = position + (step_right + step_up);
        }
        // Two extra points connect the rows.
        vertex[0] = vertex[-1];
        vertex[1] = vertex[-(WAVE_COLUMNS * 2 - 1)];
        position = Eva::EmVector(vertex[1].x, vertex[1].y, vertex[1].z, 1.0f);
        vertex += 2;
    }
    ApplyStates(context);
    device->DrawPrimitiveDirect(static_cast<Eva::EmPrimitiveType>(5), VERTEX_COUNT - 2, vertices, sizeof(Vertex));
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

void Shape::DrawRing(Eva::EmDrawContext* context, float inner, float outer, float inner_shift, float outer_shift) {
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    enum { VERTEX_COUNT = (RING_DIVISIONS + 1) * 2 };
    Vertex* vertices = static_cast<Vertex*>(device->AllocCommandBuffer(VERTEX_COUNT * sizeof(Vertex), 16));
    Eva::EmMatrix view;
    shader->GetViewMatrix(view);
    const Eva::EmVector right(view.m[0][0], view.m[1][0], view.m[2][0], 0.0f);
    const Eva::EmVector up(view.m[0][1], view.m[1][1], view.m[2][1], 0.0f);
    const Eva::EmVector front(view.m[0][2], view.m[1][2], view.m[2][2], 0.0f);
    Eva::EmMatrix wvp;
    shader->GetWVP(wvp);
    const Eva::EmVector center = m_actor->GetPosition() - Scale(front, m_data->depth);
    const unsigned int color = ToArgb(m_color);
    Vertex* vertex = vertices;
    for (unsigned int i = 0; i <= RING_DIVISIONS; ++i) {
        const float c = kCos[RING_DIVISIONS - i];
        const float s = kSin[RING_DIVISIONS - i];
        Eva::EmVector position = center + Scale(Scale(right, outer), c) + Scale(Scale(up, outer), s);
        Eva::EmVector source =
            center + Scale(Scale(right, outer + outer_shift), c) + Scale(Scale(up, outer + outer_shift), s);
        SetVertex(*vertex, position, color, Project(source, wvp));
        ++vertex;
        position = center + Scale(Scale(right, inner), c) + Scale(Scale(up, inner), s);
        source = center + Scale(Scale(right, inner + inner_shift), c) + Scale(Scale(up, inner + inner_shift), s);
        SetVertex(*vertex, position, color, Project(source, wvp));
        ++vertex;
    }
    ApplyStates(context);
    device->DrawPrimitiveDirect(static_cast<Eva::EmPrimitiveType>(5), VERTEX_COUNT - 2, vertices, sizeof(Vertex));
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

void Shape::ApplyStates(Eva::EmDrawContext* context) {
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmTechniqueContainer* techniques = Eva::EmTechniqueContainer::GetInstance();
    Eva::EmVsDeclContainer* declarations = Eva::EmVsDeclContainer::GetInstance();
    switch (m_data->blend) {
    case 0:
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(6));
        break;
    case 1:
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(7));
        break;
    case 2:
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(8));
        break;
    default:
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
        break;
    }
    device->ApplyPriority();
    context->SetBlendSortEnable(1);
    device->SetZBufferState(0, 0);
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
    if (samplers != nullptr) {
        samplers->SetSampler(context, static_cast<GE::ShaderStage>(4), 11, m_sampler);
    }
    shader->ApplyMatrixWVP();
    techniques->ApplyTechnique(context, RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0xbf)));
    declarations->ApplyVertexDeclaration(context, 4, -1);
}

#define PE_KEY(i) (a->values[i] * (1.0f - t) + b->values[i] * t)

void Shape::InterpolateWave(const FrameTime& time) {
    const KeyFrame* a;
    const KeyFrame* b;
    const float t = FindKeys(a, b, m_data->GetKeys(), m_data->key_count, time);
    m_radius = PE_KEY(0);
    m_color.r = PE_KEY(1);
    m_color.g = PE_KEY(2);
    m_color.b = PE_KEY(3);
    m_color.a = PE_KEY(4);
    m_params[0] = PE_KEY(5);
    m_params[1] = PE_KEY(6);
    m_params[2] = PE_KEY(7);
}

void Shape::InterpolateRing(const FrameTime& time) {
    const KeyFrame* a;
    const KeyFrame* b;
    const float t = FindKeys(a, b, m_data->GetKeys(), m_data->key_count, time);
    m_radius = PE_KEY(0);
    m_color.r = PE_KEY(1);
    m_color.g = PE_KEY(2);
    m_color.b = PE_KEY(3);
    m_color.a = PE_KEY(4);
    m_params[0] = PE_KEY(5);
    m_params[1] = PE_KEY(6);
    m_params[2] = PE_KEY(7);
    m_params[3] = PE_KEY(8);
    m_params[4] = PE_KEY(9);
}

Emitter::Emitter()
    : m_data(nullptr), m_actor(nullptr), m_particles(nullptr), m_capacity(0), m_next(0), m_count(0), m_new_count(0) {}

// Reset frees the particles; the actor calls it through Player::Reset.
Emitter::~Emitter() {}

void Emitter::Emit() {
    if (m_data == nullptr) {
        return;
    }
    for (unsigned short i = 0; i < m_data->rate; ++i) {
        Particle* particle = Allocate();
        if (particle == nullptr) {
            return;
        }
        float height = m_random.GetFlt() * m_data->height_range;
        height += m_data->height;
        float speed = m_random.GetFlt() * m_data->speed_range;
        speed += m_data->speed;
        const float radius = m_data->radius;
        const float angle = m_random.GetFlt() * 6.2831855f;
        particle->position.Set(cosf(angle) * radius, height, sinf(angle) * radius, 0.0f);
        const Eva::EmVector velocity = Scale(Eva::EmMathConst::vY, speed);
        particle->time = FrameTime(0);
        particle->velocity = velocity;
    }
    m_new_count += m_data->rate;
}

void Emitter::Reset() {
    m_data = nullptr;
    if (m_particles != nullptr) {
        delete[] m_particles;
    }
    m_particles = nullptr;
    m_capacity = 0;
    m_next = 0;
    m_count = 0;
    m_new_count = 0;
}

void Emitter::Start(const EmitterData* data) {
    if (data != nullptr) {
        m_data = data;
        const unsigned short length = data->length;
        const unsigned short frames = (data->end - data->start < length ? data->end - data->start : length) + 2;
        m_capacity = frames * data->rate;
        m_particles = XG_NEW Particle[m_capacity];
    }
}

void Emitter::Draw(Eva::EmDrawContext* context) {
    if (m_data == nullptr) {
        return;
    }
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    if (states == nullptr) {
        return;
    }
    PostFx::IPostFxDataCtrlr_Yebis* lights = states->m_ctrlr;
    if (lights == nullptr) {
        return;
    }
    Eva::EmMatrix view;
    context->GetShaderContext()->GetViewMatrix(view);
    const Eva::EmVector front(view.m[0][2], view.m[1][2], view.m[2][2], 0.0f);
    for (unsigned short i = 0; i < m_count; ++i) {
        Particle* particle = GetParticle(i);
        if (particle != nullptr) {
            const Eva::EmVector offset = Scale(front, m_data->depth);
            const Eva::EmVector position = LoadUnaligned(particle->position) + m_actor->GetPosition() - offset;
            PostFx::PostFxData_Yebis& data = particle->data;
            data.x = position.x;
            data.y = position.y;
            data.z = position.z;
            lights->Add(data);
        }
    }
}

void Emitter::Update(const FrameTime& step) {
    if (m_data == nullptr) {
        return;
    }
    const FrameTime length(m_data->length << 16);
    const unsigned short count = m_count;
    const float seconds =
        (static_cast<float>(step.value >> 16) + static_cast<float>(step.value & 0xffff) / 65536.0f) / 60.0f;
    for (unsigned short i = 0; i < count; ++i) {
        Particle* particle = GetParticle(i);
        if (particle == nullptr) {
            continue;
        }
        if (i >= m_new_count) {
            particle->time += step;
            if (particle->time.value > length.value) {
                if (m_count != 0) {
                    --m_count;
                }
                continue;
            }
        }
        StoreUnaligned(particle->position, LoadUnaligned(particle->position) + Scale(particle->velocity, seconds));
        const FrameTime time = particle->time;
        Interpolate(particle->data, time);
    }
    m_new_count = 0;
}

void Emitter::Interpolate(PostFx::PostFxData_Yebis& data, const FrameTime& time) {
    const KeyFrame* a;
    const KeyFrame* b;
    const float t = FindKeys(a, b, m_data->GetKeys(), m_data->key_count, time);
    data.unk0c = PE_KEY(0);
    data.unk10.v[0] = PE_KEY(1);
    data.unk10.v[1] = PE_KEY(2);
    data.unk10.v[2] = PE_KEY(3);
    data.unk10.v[3] = PE_KEY(4);
    data.unk20 = PE_KEY(5);
    data.unk24 = PE_KEY(6);
    data.unk28 = PE_KEY(7);
    data.unk2c = PE_KEY(8);
    data.unk30 = PE_KEY(9);
    data.unk34 = PE_KEY(10);
}

#undef PE_KEY

}  // namespace Pe
}  // namespace Game
}  // namespace XG
