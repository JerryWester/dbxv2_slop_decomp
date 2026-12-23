// XG::Game::Common::SceneSSPLManager: screen space point lighting.
#include "Game/Common/SceneSSPLManager.h"
#include <utility>
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmSampler.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmTask.h"
#include "Eva/EmVertexBuffer.h"
#include "Game/Common/GameRenderPass.h"
#include "PostFx/PostFxInterface.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Game {
namespace Common {

using namespace Eva;

const int SceneSSPLManager::SSPLS_ID_NONE;
const int SceneSSPLManager::SSPLS_ID_NUM;

inline int SceneSSPLManager::IsInitialized() const {
    MonitorLock lock(m_monitor);
    return m_initialized;
}
const int SceneSSPLManager::SSPL_SOURCE_RENDER_NUM_MAX;

// A unit cube, drawn once per light in the instanced attenuation mode.
static const float s_cube_vertices[8][3] = {
    {-1.0f, -1.0f, -1.0f}, {-1.0f, 1.0f, -1.0f}, {1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, -1.0f},
    {1.0f, -1.0f, 1.0f},   {1.0f, 1.0f, 1.0f},   {-1.0f, -1.0f, 1.0f}, {-1.0f, 1.0f, 1.0f},
};
static const unsigned short s_cube_indices[36] = {
    0, 1, 2, 2, 1, 3, 2, 3, 4, 4, 3, 5, 4, 5, 6, 6, 5, 7, 5, 3, 7, 7, 3, 1, 6, 7, 0, 0, 7, 1, 0, 2, 6, 6, 2, 4,
};

// The instanced techniques, by the number of lights drawn (1 to 15). GUESS:
// which table goes with which post mode.
static const RenderPass::RenderTechniqueId s_tech_instanced_full[SceneSSPLManager::SSPL_SOURCE_RENDER_NUM_MAX] = {
    (RenderPass::RenderTechniqueId)147, (RenderPass::RenderTechniqueId)148, (RenderPass::RenderTechniqueId)149,
    (RenderPass::RenderTechniqueId)150, (RenderPass::RenderTechniqueId)151, (RenderPass::RenderTechniqueId)152,
    (RenderPass::RenderTechniqueId)153, (RenderPass::RenderTechniqueId)154, (RenderPass::RenderTechniqueId)155,
    (RenderPass::RenderTechniqueId)156, (RenderPass::RenderTechniqueId)157, (RenderPass::RenderTechniqueId)158,
    (RenderPass::RenderTechniqueId)159, (RenderPass::RenderTechniqueId)160, (RenderPass::RenderTechniqueId)161,
};
static const RenderPass::RenderTechniqueId s_tech_instanced_low_rez[SceneSSPLManager::SSPL_SOURCE_RENDER_NUM_MAX] = {
    (RenderPass::RenderTechniqueId)162, (RenderPass::RenderTechniqueId)163, (RenderPass::RenderTechniqueId)164,
    (RenderPass::RenderTechniqueId)165, (RenderPass::RenderTechniqueId)166, (RenderPass::RenderTechniqueId)167,
    (RenderPass::RenderTechniqueId)168, (RenderPass::RenderTechniqueId)169, (RenderPass::RenderTechniqueId)170,
    (RenderPass::RenderTechniqueId)171, (RenderPass::RenderTechniqueId)172, (RenderPass::RenderTechniqueId)173,
    (RenderPass::RenderTechniqueId)174, (RenderPass::RenderTechniqueId)175, (RenderPass::RenderTechniqueId)176,
};

// GUESS: name. s_default is built at run time from this value; a directly
// constructed one is folded into the data segment.
static inline SSPLSource defaultLightSource() {
    SSPLSource source;
    return source;
}

void SSPLSource::Reset() {
    static const SSPLSource s_default = defaultLightSource();
    *this = s_default;
}

SceneSSPLManager::SceneSSPLManager()
    : m_monitor(0),
      m_initialized(0),
      m_vertex_buffer(0xffffffff),
      m_index_buffer(0xffffffff),
      m_culling_mode((SSPLSourceCullingMode)0),
      m_attenuation_mode(SSPLSourceAttenuationMode_Instanced),
      m_render_pass_mode(1),
      m_skip_low_rez_blend(0),
      m_sampler(0xffffffff) {}

inline void SceneSSPLManager::Finalize() {
    RemoveAllLightSource();
    shutdownCandidatesManagement();
    releaseResources();
    m_initialized = 0;
}

SceneSSPLManager::~SceneSSPLManager() { Finalize(); }

void SceneSSPLManager::ChangeAttenuationMode(SSPLSourceAttenuationMode mode) {
    MonitorLock lock(m_monitor);
    m_attenuation_mode = mode;
}

void SceneSSPLManager::ChangeCullingMode(SSPLSourceCullingMode mode) {
    MonitorLock lock(m_monitor);
    m_culling_mode = mode;
}

// GUESS: name. The first free id, now used, or SSPLS_ID_NONE.
template <class Used>
inline int allocLightSourceId(Used& used) {
    int id = SceneSSPLManager::SSPLS_ID_NONE;
    for (int i = 0; i < SceneSSPLManager::SSPLS_ID_NUM; ++i) {
        if (!used.test(i)) {
            used.set(i);
            id = i;
            break;
        }
    }
    return id;
}

int SceneSSPLManager::CreateAddLightSource() {
    MonitorLock lock(m_monitor);
    if (!m_initialized) return SSPLS_ID_NONE;
    int id = allocLightSourceId(m_used);
    if (id != SSPLS_ID_NONE) {
        SSPLSource* source = &m_sources[id];
        source->Reset();
        m_id_map.insert(std::make_pair(id, source));
    }
    return id;
}

SceneSSPLManager::SSPLSourceAttenuationMode SceneSSPLManager::GetAttenuationMode() const {
    MonitorLock lock(m_monitor);
    return m_attenuation_mode;
}

SceneSSPLManager::SSPLSourceCullingMode SceneSSPLManager::GetCullingMode() const {
    MonitorLock lock(m_monitor);
    return m_culling_mode;
}

SSPLSource* SceneSSPLManager::GetLightSource(int id) {
    MonitorLock lock(m_monitor);
    if (m_id_map.find(id) != m_id_map.end()) return m_id_map[id];
    return nullptr;
}

void SceneSSPLManager::Initialize() {
    Finalize();
    createResources();
    setupCandidatesManagement();
    m_initialized = 1;
}

void SceneSSPLManager::MakeSSPLRenderPassTaskState(const SSPLRenderPassDesc& desc) {
    RenderPass::State* state = RenderPass::GetNextTaskState();
    state->m_task.func = updateScreenSpacePointLighting;
    state->m_task.name = "Update SSPL";
    state->m_task.arg = desc.update_arg;

    // Light into the low resolution canvas.
    state = RenderPass::GetNextTaskState();
    state->m_task.func = renderScreenSpacePointLightingLowRez;
    state->m_task.name = !desc.extension ? "SSPL" : "SSPL Extension";
    state->m_task.arg = desc.render_arg;
    state->m_task.priority = desc.priority;
    state->m_task.unk18 = 0;
    {
        RenderPass::TargetDesc target;
        target.color = desc.low_rez_color;
        target.depth = desc.low_rez_depth;
        state->SetTarget(target);
    }
    {
        RenderPass::RenderStateBlock& render = *state;
        {
            RenderPass::RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.SetRaster(raster);
        }
        render.SetBlend(0x6210625);
        {
            RenderPass::DepthStencilDesc depth_stencil;
            depth_stencil.unk00 = 1;
            depth_stencil.unk04 = 1;
            depth_stencil.unk08 = (Eva::EmCmpType)6;
            depth_stencil.unk0c = 1;
            depth_stencil.unk10 = 1;
            depth_stencil.unk14 = (Eva::EmStencilOp)1;
            depth_stencil.unk18 = (Eva::EmStencilOp)1;
            depth_stencil.unk1c = (Eva::EmStencilOp)3;
            render.SetDepthStencil(depth_stencil);
        }
    }
    {
        RenderPass::ClearDesc clear;
        clear.flags = 0x2f;
        clear.color = 0xff000000;
        state->SetClear(clear);
    }
    {
        RenderPass::TextureDesc textures;
        RenderPass::TextureDesc::Entry entry;
        entry.canvas = desc.depth_texture;
        entry.address_u = RenderPass::TextureAddress_Wrap;
        entry.address_v = RenderPass::TextureAddress_Wrap;
        entry.unk04 = 0;
        entry.filter_min = RenderPass::TextureFilter_Linear;
        entry.filter_mag = RenderPass::TextureFilter_Linear;
        entry.filter_mip = RenderPass::TextureFilter_Linear;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 2;
    state->m_unk334 = desc.extension;

    // Light the screen directly.
    state = RenderPass::GetNextTaskState();
    state->m_task.func = renderScreenSpacePointLightingFull;
    state->m_task.name = "SSPL";
    state->m_task.arg = desc.render_arg;
    state->m_task.priority = desc.priority;
    state->m_task.unk18 = 0;
    {
        RenderPass::RenderStateBlock& render = *state;
        {
            RenderPass::RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.SetRaster(raster);
        }
        {
            RenderPass::WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0;
            render.SetWriteMask(mask);
        }
        render.SetBlend(0x1220222);
        {
            RenderPass::DepthStencilDesc depth_stencil;
            depth_stencil.unk00 = 1;
            depth_stencil.unk04 = 0x80;
            depth_stencil.unk08 = (Eva::EmCmpType)6;
            depth_stencil.unk0c = 0x80;
            depth_stencil.unk10 = 0x80;
            depth_stencil.unk14 = (Eva::EmStencilOp)1;
            depth_stencil.unk18 = (Eva::EmStencilOp)1;
            depth_stencil.unk1c = (Eva::EmStencilOp)3;
            render.SetDepthStencil(depth_stencil);
        }
    }
    {
        RenderPass::TextureDesc textures;
        RenderPass::TextureDesc::Entry entry;
        entry.unk04 = 0;
        entry.canvas = desc.depth_texture;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;
    state->m_unk334 = desc.extension;

    // Blend the low resolution light in.
    state = RenderPass::GetNextTaskState();
    state->m_task.func = renderBlendLowRezSSPL;
    state->m_task.name = "SSPL";
    state->m_task.arg = desc.render_arg;
    state->m_task.priority = desc.priority;
    state->m_task.unk18 = 0;
    {
        RenderPass::TargetDesc target;
        target.color = desc.blend_color;
        target.depth = desc.blend_depth;
        state->SetTarget(target);
    }
    {
        RenderPass::RenderStateBlock& render = *state;
        {
            RenderPass::RasterDesc raster;
            raster.unk00 = 0;
            raster.unk04 = 0;
            render.SetRaster(raster);
        }
        {
            RenderPass::WriteMaskDesc mask;
            mask.unk00 = 0xf;
            mask.unk04 = 0;
            render.SetWriteMask(mask);
        }
        render.SetBlend(0x2210222);
        {
            RenderPass::DepthStencilDesc depth_stencil;
            depth_stencil.unk00 = 1;
            depth_stencil.unk04 = 0x80;
            depth_stencil.unk08 = (Eva::EmCmpType)6;
            depth_stencil.unk0c = 0x80;
            depth_stencil.unk10 = 0x80;
            depth_stencil.unk14 = (Eva::EmStencilOp)1;
            depth_stencil.unk18 = (Eva::EmStencilOp)1;
            depth_stencil.unk1c = (Eva::EmStencilOp)1;
            render.SetDepthStencil(depth_stencil);
        }
    }
    {
        RenderPass::TextureDesc textures;
        RenderPass::TextureDesc::Entry entry;
        entry.unk04 = 0;
        entry.canvas = desc.low_rez_texture;
        textures.Add(entry);
        state->SetTextures(textures);
        state->CreateSamplers();
    }
    state->m_post.mode = 1;
}

// GUESS: shared by RemoveAllLightSource and RemoveLightSource.
inline void removeLightSource(SceneSSPLManager& manager, const int& id) {
    if (manager.m_id_map.find(id) != manager.m_id_map.end()) {
        manager.m_id_map[id]->Reset();
        manager.m_id_map.erase(id);
        manager.m_used.reset(id);
    }
}

void SceneSSPLManager::RemoveAllLightSource() {
    for (int i = 0; i < SSPLS_ID_NUM; ++i) {
        int id = i;
        MonitorLock lock(m_monitor);
        if (!m_initialized) continue;
        removeLightSource(*this, id);
    }
}

void SceneSSPLManager::RemoveLightSource(int id) {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        if (m_id_map.find(id) != m_id_map.end()) {
            m_id_map[id]->Reset();
            m_id_map.erase(id);
            m_used.reset(id);
        }
    }
}

void SceneSSPLManager::chooseCandidates(const EmDrawContext* context) {
    clearCandidates();
    const EmShaderContext* shader = context->GetShaderContext();
    float near_clip, far_clip;
    shader->GetNearFar(near_clip, far_clip);
    EmMatrix view, projection;
    shader->GetViewMatrix(view);
    shader->GetProjectionMatrix(projection);
    for (int i = 0, slot = 0; i < SSPLS_ID_NUM; slot = ++i) {
        if (m_used.test(slot)) {
            SSPLSource* source = GetLightSource(i);
            if (source) m_candidates.push_back(Candidate(i, getLightSourceSquareRadius(*source, m_attenuation_mode)));
        }
    }
}

void SceneSSPLManager::createResources() {
    EmVertexBufferMemoryPool* vertex_buffers = EmVertexBufferMemoryPool::GetInstance();
    EmIndexBufferMemoryPool* index_buffers = EmIndexBufferMemoryPool::GetInstance();
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    GE::SamplerCreationDesc desc;
    desc.address_u = 3;
    desc.address_v = 3;
    desc.filter_min = 1;
    desc.filter_mag = 1;
    desc.filter_mip = 0;
    m_vertex_buffer = vertex_buffers->CreateAddVB(s_cube_vertices, 8, sizeof(s_cube_vertices[0]), 0);
    m_index_buffer = index_buffers->CreateAddIB(s_cube_indices, 36, (EmIndexBufferElementType)0, 0);
    if (samplers) m_sampler = samplers->CreateAddSampler(desc);
}

unsigned int SceneSSPLManager::getRenderingLightSourceNum() const {
    MonitorLock lock(m_monitor);
    if (!IsInitialized()) return 0;
    return m_candidates.size() < SSPL_SOURCE_RENDER_NUM_MAX ? (unsigned int)m_candidates.size()
                                                           : SSPL_SOURCE_RENDER_NUM_MAX;
}

int SceneSSPLManager::needsRendering() const {
    MonitorLock lock(m_monitor);
    if (IsInitialized() && hasAnyCandidates()) return 1;
    return 0;
}

void SceneSSPLManager::releaseResources() {
    EmVertexBufferMemoryPool* vertex_buffers = EmVertexBufferMemoryPool::GetInstance();
    EmIndexBufferMemoryPool* index_buffers = EmIndexBufferMemoryPool::GetInstance();
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    samplers->SafeRemove(m_sampler);
    index_buffers->SafeRemove(m_index_buffer);
    vertex_buffers->SafeRemove(m_vertex_buffer);
}

int SceneSSPLManager::renderScreenSpacePointLightingDirect(EmTask& task) {
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    SceneSSPLManager* manager = GetInstancePtr();
    if (!manager || !manager->IsInitialized() || !manager->needsRendering()) return 0;
    GameRenderPassState state = GameRenderPass::GetInstancePtr()->GetCurrentStateCopy();
    PostFx::PostFxInterface* postfx = PostFx::PostFxInterface::GetInstancePtr();
    if (!postfx || !postfx->IsInitialized() || !postfx->UsesOptimizedDepthFactor() || !state.unk00) return 0;

    RenderPass::BeginRender(context, work);
    RenderPass::PostParam* post = &RenderPass::GetTaskState(work->state_index)->m_post;
    float x, y, w, h;
    RenderPass::GetScreenSizeByMode(x, y, w, h, post);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    unsigned int num = manager->getRenderingLightSourceNum();
    int instanced = 0;
    int tech;
    switch (manager->GetAttenuationMode()) {
    case SSPLSourceAttenuationMode_Range:
        tech = RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0x82);
        break;
    case SSPLSourceAttenuationMode_Linear:
        tech = RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0x83);
        break;
    case SSPLSourceAttenuationMode_Instanced: {
        unsigned int index;
        if ((int)(num - 1) < 0) {
            index = 0;
        } else if ((int)(num - 1) > SSPL_SOURCE_RENDER_NUM_MAX - 1) {
            index = SSPL_SOURCE_RENDER_NUM_MAX - 1;
        } else {
            index = num - 1;
        }
        if (post->mode == 1) {
            tech = RenderPass::GetTechIndex(s_tech_instanced_full[index]);
        } else {
            tech = RenderPass::GetTechIndex(s_tech_instanced_low_rez[index]);
        }
        instanced = 1;
        break;
    }
    case SSPLSourceAttenuationMode_Physical:
        tech = RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0xb1);
        break;
    default:
        tech = RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0x82);
        break;
    }
    techniques->ApplyTechnique(context, tech);

    {
        float near_clip, far_clip;
        EmShaderContext* clip_shader = context->GetShaderContext();
        clip_shader->GetNearFar(near_clip, far_clip);
        float screen[4] = {x, y, near_clip, far_clip};
        context->GetGeDeviceContext()->SetVertexShaderConstantF(0x2b, screen, 1);
    }
    manager->setSSPLShaderConstants(context, 1);
    postfx->SetDepthMapDepthFactorShaderConstant(context, (EmPshConst)0x7d);
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    samplers->SetSampler(context, (GE::ShaderStage)4, 0, manager->m_sampler);
    if (instanced) {
        shader->SetWorldMatrix(EmMathConst::mIdentity);
        context->SetCommonMaterial(tech);
        context->ApplyCommonMaterial(3);
        EmVertexBufferMemoryPool::GetInstance()->SetVertexBuffer(context, manager->m_vertex_buffer);
        EmIndexBufferMemoryPool::GetInstance()->SetIndexBuffer(context, manager->m_index_buffer);
        EmVsDeclContainer* declarations = EmVsDeclContainer::GetInstance();
        declarations->ApplyVertexDeclaration(context, 0, -1);
        device->SetCullMode((EmCullMode)0);
        device->DrawIndexedInstancedPrimitive((EmPrimitiveType)4, 36, 12, num, 0, 0);
        device->SetCullMode((EmCullMode)2);
    } else {
        GameRenderPass::DrawRectangleScreenViewPos(context, x, y, w, h, 0.0f, 0.0f);
    }
    RenderPass::EndRender(context, work);
    return 1;
}

void SceneSSPLManager::renderScreenSpacePointLightingLowRez(EmTask& task) {
    SceneSSPLManager* manager = GetInstancePtr();
    if (manager) {
        manager->enableSkipLowRezBlend(0);
        if (manager->m_render_pass_mode == 1 && !renderScreenSpacePointLightingDirect(task)) {
            manager->enableSkipLowRezBlend(1);
        }
    }
}

static inline void addTo(EmVector& a, const EmVector& b) { a.v = _mm_add_ps(a.v, b.v); }
static inline EmVector scaled(const EmVector& v, float f) {
    EmVector r;
    r.v = _mm_mul_ps(v.v, _mm_set_ps1(f));
    return r;
}

void SceneSSPLManager::setSSPLShaderConstants(EmDrawContext* context, int set_vertex_constants) {
    MonitorLock lock(m_monitor);
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmMatrix view;
    shader->GetViewMatrix(view);
    std::vector<Candidate>::iterator it = m_candidates.begin();
    std::vector<Candidate>::iterator end = m_candidates.end();
    for (int i = 0; i < SSPL_SOURCE_RENDER_NUM_MAX; ++i) {
        SSPLSource* source = nullptr;
        if (it != end) {
            source = GetLightSource(it->id);
            ++it;
        }
        if (source && source->enable) {
            float attn0, attn1;
            getShaderConstantsAttn(attn0, attn1, *source, m_attenuation_mode);
            float color[4] = {source->color.a * source->color.r, source->color.a * source->color.g,
                              source->color.a * source->color.b, attn1};
            EmVector pz = scaled(view.Row(2), source->position.z);
            EmVector py = scaled(view.Row(1), source->position.y);
            addTo(py, scaled(view.Row(0), source->position.x));
            addTo(py, pz);
            EmVector p = view.Row(3);
            addTo(p, py);
            float position[4] = {p.x, p.y, p.z, attn0};
            device->SetPixelShaderConstantF(0x5e + i, color, 1);
            device->SetPixelShaderConstantF(0x6e + i, position, 1);
            if (set_vertex_constants) {
                float world[4] = {source->position.x, source->position.y, source->position.z, attn1};
                device->SetVertexShaderConstantF(0x63 + i, world, 1);
            }
        } else {
            float color[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            float position[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            device->SetPixelShaderConstantF(0x5e + i, color, 1);
            device->SetPixelShaderConstantF(0x6e + i, position, 1);
            if (set_vertex_constants) device->SetVertexShaderConstantF(0x63 + i, position, 1);
        }
    }
}

void SceneSSPLManager::setupCandidatesManagement() {
    if (m_candidates.capacity() > SSPLS_ID_NUM) {
        clearCandidates();
        std::vector<Candidate>(m_candidates).swap(m_candidates);
        if (m_candidates.capacity() < SSPLS_ID_NUM) m_candidates.reserve(SSPLS_ID_NUM);
    }
}

void SceneSSPLManager::shutdownCandidatesManagement() {
    clearCandidates();
    std::vector<Candidate>(m_candidates).swap(m_candidates);
}

void SceneSSPLManager::update(const EmDrawContext* context) {
    MonitorLock lock(m_monitor);
    if (IsInitialized()) {
        chooseCandidates(context);
        updateRenderPassMode();
    }
}

void SceneSSPLManager::updateScreenSpacePointLighting(EmTask& task) {
    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    SceneSSPLManager* manager = GetInstancePtr();
    if (manager && manager->IsInitialized()) manager->update(context);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
