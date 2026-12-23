// XG::Game::Common::PortraitManager: character portraits rendered into cells
// of shared canvases.
#include "Game/Common/PortraitManager.h"
#include <math.h>
#include <xmmintrin.h>
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"
#include "Eva/EmShaderContext.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/MatrixUtil.h"
#include "Game/Common/Scene.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Game {
namespace Common {

using namespace Eva;

const unsigned int PortraitManager::PORTRAIT_UNIT_HANDLE_INVALID;

namespace {

// out = a * b (row vectors). The rows of a are read before out is written.
__forceinline void multiplyMatrix(EmMatrix& out, const EmMatrix& a, const EmMatrix& b) {
    EmMatrix m = a;
    __m128 r[4];
    for (int i = 0; i < 4; ++i) {
        r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set_ps1(m.m[i][0]), b.r[0]), _mm_mul_ps(_mm_set_ps1(m.m[i][1]), b.r[1])),
                          _mm_add_ps(_mm_mul_ps(_mm_set_ps1(m.m[i][2]), b.r[2]), _mm_mul_ps(_mm_set_ps1(m.m[i][3]), b.r[3])));
    }
    out.r[0] = r[0];
    out.r[1] = r[1];
    out.r[2] = r[2];
    out.r[3] = r[3];
}

inline void normalize3(EmVector& v) {
    float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) v.v = _mm_mul_ps(_mm_set_ps1(1.0f / length), v.v);
}

// GUESS: w is taken from a.
inline EmVector cross3(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

__forceinline void prepareParam(PortraitRenderingSetupParam& param) {
    if (param.prepare_user) param.prepare(param.prepare_user, param);
}

__forceinline void finishParam(PortraitRenderingSetupParam& param) {
    if (param.finish) param.finish(param.finish_user, param);
}

__forceinline void setLight(PortraitRenderingSetupParam& param, const EmVector& a, const EmVector& b,
                            EmMatrix& matrix) {
    if (param.set_light) param.set_light(param.set_light_user, a, b, matrix);
}

__forceinline void drawNormal(PortraitRenderingSetupParam& param, EmDrawContext* context) {
    if (param.draw_normal) param.draw_normal(param.draw_normal_user, context);
}

// The given canvas, or the unit's own when there is none.
__forceinline unsigned int canvasOrOwn(unsigned int canvas, const PortraitUnit& unit) {
    if (canvas != PortraitManager::PORTRAIT_UNIT_HANDLE_INVALID) return canvas;
    return unit.canvas;
}

__forceinline void swapFloat(float& a, float& b) {
    float t = a;
    a = b;
    b = t;
}

// Limits a side of the cell to a number of pixels and centers it.
__forceinline void fitCell(float& size, float& offset, unsigned int pixels, float limit) {
    float fit = (float)pixels * size;
    fit = fit < limit ? fit : limit;
    fit /= (float)pixels;
    offset = (size - fit) * 0.5f;
    size = fit;
}

// Push a priority with the given sub scene and pass.
__forceinline void pushPriority(EmGeDeviceContext* device, unsigned int sub, int pass) {
    device->PushPriority();
    device->SetPrioritySubScene(sub);
    device->SetPriorityPass((EmPriorityPass)pass);
    device->SetPriorityUser(0);
    device->ApplyPriority();
}

}  // namespace

void LerpMatrix(EmMatrix& out, const EmMatrix& a, const EmMatrix& b, float t) {
    __m128 tt = _mm_set_ps1(t);
    out.r[0] = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.r[0], a.r[0]), tt), a.r[0]);
    out.r[1] = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.r[1], a.r[1]), tt), a.r[1]);
    normalize3(out.Row(0));
    out.Row(2) = cross3(out.Row(0), out.Row(1));
    out.Row(1) = cross3(out.Row(2), out.Row(0));
    normalize3(out.Row(1));
    normalize3(out.Row(2));
    out.r[3] = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.r[3], a.r[3]), tt), a.r[3]);
}

void TranslateMatrix(EmMatrix& m, const EmVector& t) {
    float y = t.y;
    float x = t.x;
    float z = t.z;
    for (int i = 0; i < 4; ++i) {
        float w = m.m[i][3];
        m.m[i][0] += w * x;
        m.m[i][1] += w * y;
        m.m[i][2] += w * z;
    }
}

void RotateMatrixX(EmMatrix& out, const EmMatrix& m, float s, float c) {
    EmMatrix r = EmMathConst::mIdentity;
    r.m[1][1] = c;
    r.m[1][2] = s;
    r.m[2][1] = -s;
    r.m[2][2] = c;
    multiplyMatrix(out, m, r);
}

void RotateMatrixY(EmMatrix& out, const EmMatrix& m, float s, float c) {
    EmMatrix r = EmMathConst::mIdentity;
    r.m[0][0] = c;
    r.m[0][2] = -s;
    r.m[2][0] = s;
    r.m[2][2] = c;
    multiplyMatrix(out, m, r);
}

void RotateMatrixZ(EmMatrix& out, const EmMatrix& m, float s, float c) {
    EmMatrix r = EmMathConst::mIdentity;
    r.m[0][0] = c;
    r.m[0][1] = s;
    r.m[1][0] = -s;
    r.m[1][1] = c;
    multiplyMatrix(out, m, r);
}

PortraitManager::PortraitManager() : m_initialized(0), m_render_lock(0xffffffff), m_sampler(0xffffffff),
                                     m_sampler_union(0xffffffff), m_monitor(0) {}

PortraitRenderingSetupParam::PortraitRenderingSetupParam()
    : unk00(0),
      unk04(0),
      type(0),
      edge_unk(0.0f),
      edge_r(0.0f),
      edge_g(0.0f),
      translate(EmMathConst::vZero),
      lerp(0.0f),
      keep_dfd(0),
      prepare_user(nullptr),
      prepare(nullptr),
      finish_user(nullptr),
      finish(nullptr),
      draw_color_user(nullptr),
      draw_color(nullptr),
      draw_normal_user(nullptr),
      draw_normal(nullptr),
      set_light_user(nullptr),
      set_light(nullptr),
      get_light_user(nullptr),
      get_light(nullptr) {
    unk10.Set(0.0f, 0.0f, 0.0f, 0.0f);
    unk20.Set(0.0f, 0.0f, 0.0f, 0.0f);
    unk30.Set(0.0f, 0.0f, 0.0f, 0.0f);
    // Retail reloads the imported identity for each matrix and copies it by row.
    const EmMatrix& identity = EmMathConst::mIdentity;
    view.Row(0) = identity.Row(0);
    view.Row(1) = identity.Row(1);
    view.Row(2) = identity.Row(2);
    view.Row(3) = identity.Row(3);
    const EmMatrix& identity2 = EmMathConst::mIdentity;
    view_target.Row(0) = identity2.Row(0);
    view_target.Row(1) = identity2.Row(1);
    view_target.Row(2) = identity2.Row(2);
    view_target.Row(3) = identity2.Row(3);
}

// Inline: the vector deleting destructor (0x180067360) expands this body.
inline PortraitManager::~PortraitManager() {}

void PortraitManager::ClearPortraitRendering(unsigned int id) {
    PortraitUnit* unit = findPortraitUnit(*this, id);
    if (!unit || !unit->used) return;
    unit->setup = 0;
    unit->param = PortraitRenderingSetupParam();
    releasePortraitRenderLock(id);
}

unsigned int PortraitManager::CreatePortraitUnit(unsigned int type) { return allocUnit(type); }

void PortraitManager::Finalize() {
    m_initialized = 0;
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    if (portfolio) {
        for (unsigned int i = 0; i < PORTRAIT_UNIT_NUM; ++i) {
            if (m_units[i].canvas == PORTRAIT_UNIT_HANDLE_INVALID) continue;
            EmCanvas* canvas = portfolio->GetCanvas(m_units[i].canvas);
            if (canvas) canvas->SetNoResize(0);
        }
    }
    for (unsigned int i = 0; i < PORTRAIT_UNIT_NUM; ++i) {
        PortraitUnit& unit = m_units[i];
        unit.used = 0;
        unit.rendered = 0;
        unit.canvas = PORTRAIT_UNIT_HANDLE_INVALID;
        unit.type = 0xffffffff;
        unit.setup = 0;
    }
    for (unsigned int i = 0; i < PORTRAIT_TYPE_NUM; ++i) m_types[i] = TypeState();
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) samplers->SafeRemove(m_sampler);
    m_config = PortraitInitConfig();
}

unsigned int PortraitManager::GetPortraitCanvas(unsigned int id) const {
    const PortraitUnit* unit = findPortraitUnit(*this, id);
    if (!unit) return PORTRAIT_UNIT_HANDLE_INVALID;
    return unit->canvas;
}

PortraitData PortraitManager::GetPortraitCanvasUV(unsigned int id) const {
    PortraitData data;
    const PortraitUnit* unit = findPortraitUnit(*this, id);
    if (unit) {
        data.canvas = unit->canvas;
        for (int i = 0; i < 4; ++i) {
            data.uv[i].x = unit->uv[i].x;
            data.uv[i].y = unit->uv[i].y;
        }
    } else {
        data.canvas = PORTRAIT_UNIT_HANDLE_INVALID;
    }
    return data;
}

void PortraitManager::Initialize(const PortraitInitConfig& config) {
    m_config = config;
    for (unsigned int i = 0; i < PORTRAIT_TYPE_NUM; ++i) setupPortraitTypeState(m_config.types[i], i);
    for (unsigned int i = 0; i < PORTRAIT_TYPE_NUM; ++i) {
        PortraitTypeParams& params = m_config.types[i];
        setupPortraitUnitCanvas(params, i);
        setupPortraitUnitUVs(params, i);
        params.canvases = nullptr;
    }
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) {
        samplers->SafeRemove(m_sampler);
        GE::SamplerCreationDesc desc;
        desc.address_u = 3;
        desc.address_v = 3;
        desc.filter_min = 2;
        desc.filter_mag = 2;
        desc.filter_mip = 2;
        m_sampler = samplers->CreateAddSampler(desc);
        desc.address_u = 3;
        desc.address_v = 3;
        desc.filter_min = 1;
        desc.filter_mag = 1;
        desc.filter_mip = 2;
        m_sampler_union = samplers->CreateAddSampler(desc);
    }
    m_initialized = 1;
}

int PortraitManager::IsAllPortraitRendered() const {
    MonitorLock lock(m_monitor);
    for (unsigned int i = 0; i < PORTRAIT_UNIT_NUM; ++i) {
        if (!IsPortraitRendered(i)) return 0;
    }
    return 1;
}

void PortraitManager::MakePortraitCanvasDesc(std::vector<std::pair<int, EmCanvasDesc> >& descs,
                                             const PortraitCanvasDesc& desc) {
    m_canvas_desc = desc;
    int n = 0;
    for (unsigned int i = 0; i < PORTRAIT_TYPE_NUM; ++i) {
        const PortraitCanvasDesc::Entry& entry = desc.entries[i];
        if (entry.num > 0) {
            for (unsigned int j = 0; j < entry.num; ++j) {
                EmCanvasDesc canvas;
                canvas.size_mode = entry.size_mode;
                canvas.width = entry.width;
                canvas.height = entry.height;
                canvas.sample_type = (EmMultiSampleType)0;
                canvas.sample_quality = 0;
                canvas.usage = (EmCanvasUsageId)0;
                canvas.format = (EmCanvasFormatId)0;
                descs.push_back(std::make_pair(desc.base_id + n, canvas));
                ++n;
            }
        }
    }
}

void PortraitManager::ReleasePortraitUnit(unsigned int id) { freeUnit(id); }

int PortraitUnit::Render(EmDrawContext* context) {
    PortraitManager* manager = PortraitManager::GetInstancePtr();
    if (!manager) return 0;
    if (canvas == PortraitManager::PORTRAIT_UNIT_HANDLE_INVALID) return 1;

    Scene* scene = Scene::GetInstancePtr();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    const PortraitTypeParams& params = manager->m_config.types[type];

    DfdAaParam saved_dfd;
    scene->GetDfdAutoAdjustment(saved_dfd);
    DfdAaParam dfd;
    if (params.use_dfd) {
        dfd.enable = 1;
        dfd.v0 = params.dfd_unk0;
        dfd.v1 = params.dfd_unk1;
        dfd.v2 = params.dfd_unk2;
        dfd.v3 = params.dfd_unk3;
    } else {
        dfd.enable = 1;
        dfd.v0 = 0.0f;
        dfd.v1 = 20.0f;
        dfd.v2 = 0.07f;
        dfd.v3 = -0.1f;
    }

    pushPriority(device, 5, 1);
    manager->clearNormalBufferForPortrait(context, *this);
    device->PopPriority();

    pushPriority(device, 5, 3);
    EmMatrix world;
    EmMatrix view;
    EmMatrix projection;
    shader->GetWorldMatrix(world);
    shader->GetViewMatrix(view);
    shader->GetProjectionMatrix(projection);
    EmVector light_a;
    EmVector light_b;
    EmMatrix light_matrix;
    if (param.get_light) param.get_light(param.get_light_user, light_a, light_b, light_matrix);
    setLight(param, EmMathConst::vZero, EmMathConst::vZero, light_matrix);
    param.view = view;
    param.projection = projection;
    param.type = type;
    prepareParam(param);

    PortraitManager* current = PortraitManager::GetInstancePtr();
    if (current) {
        const PortraitTypeParams& current_params = current->m_config.types[type];
        LerpMatrix(param.view, param.view, param.view_target, current_params.lerp + param.lerp);
        TranslateMatrix(param.view, current_params.translate);
        TranslateMatrix(param.view, param.translate);
        float angle = current_params.rotate_angle.x;
        RotateMatrixX(param.view, param.view, sinf(angle), cosf(angle));
        angle = current_params.rotate_angle.y;
        RotateMatrixY(param.view, param.view, sinf(angle), cosf(angle));
        angle = current_params.rotate_angle.z;
        RotateMatrixZ(param.view, param.view, sinf(angle), cosf(angle));
    }
    shader->SetWorldMatrix(EmMathConst::mIdentity);
    shader->SetViewMatrix(param.view);
    shader->SetProjectionMatrix(param.projection);
    if (param.keep_dfd) dfd = saved_dfd;
    manager->renderFigureNormalForPortrait(context, *this);
    device->PopPriority();

    pushPriority(device, 6, 1);
    manager->clearColorBufferForPortrait(context, *this);
    device->PopPriority();

    pushPriority(device, 6, 2);
    scene->OverrideDfdAutoAdjustment(context, dfd);
    scene->ApplyEnvToonTexture(context);
    scene->SetUniqueCameraWorldPositionVS(context, (EmVshConst)0xf5, param.view);
    manager->renderFigureColorForPortrait(context, *this);
    device->PopPriority();

    pushPriority(device, 7, 5);
    manager->renderEdgeFilterForPortrait(context, *this);
    scene->OverrideDfdAutoAdjustment(context, saved_dfd);
    finishParam(param);
    shader->SetWorldMatrix(world);
    shader->SetViewMatrix(view);
    shader->SetProjectionMatrix(projection);
    setLight(param, light_a, light_b, light_matrix);
    device->PopPriority();

    if (canvas != PortraitManager::PORTRAIT_UNIT_HANDLE_INVALID) {
        pushPriority(device, 7, 0xa);
        device->PopPriority();
    }

    pushPriority(device, 7, 0xd);
    manager->renderUnionTextureForPortrait(context, *this);
    device->PopPriority();
    device->ApplyPriority();
    return 1;
}

int PortraitManager::RenderPortrait(EmDrawContext* context, unsigned int id) {
    PortraitUnit* unit = findPortraitUnit(*this, id);
    if (unit && unit->used && unit->setup && isPortraitRenderLockAcquired(id) && unit->Render(context)) {
        unit->rendered = 1;
        return 1;
    }
    return 0;
}

int PortraitManager::SetPortraitTexture(EmDrawContext* context, unsigned int slot, unsigned int id) {
    if (IsPortraitRendered(id)) {
        const PortraitUnit* unit = findPortraitUnit(*this, id);
        if (unit) {
            EmCanvasPortfolio::GetInstance()->SetTexture(context, slot, unit->canvas);
            return 1;
        }
    }
    return 0;
}

int PortraitManager::SetupPortraitRendering(unsigned int id, const PortraitRenderingSetupParam& param) {
    if (id == PORTRAIT_UNIT_HANDLE_INVALID) return 0;
    PortraitUnit* unit = getUnit(id);
    if (!unit || !unit->used) return 0;
    if (!acquirePortraitRenderLock(id)) return 0;
    unit->rendered = 0;
    unit->param = param;
    unit->setup = 0;
    if (!GetInstancePtr()) return 0;
    unit->setup = 1;
    return 1;
}

int PortraitManager::acquirePortraitRenderLock(unsigned int id) {
    MonitorLock lock(m_monitor);
    if (m_render_lock == PORTRAIT_UNIT_HANDLE_INVALID) {
        m_render_lock = id;
        return 1;
    }
    return 0;
}

unsigned int PortraitManager::allocUnit(unsigned int type) {
    if (!m_initialized || type >= PORTRAIT_TYPE_NUM) return PORTRAIT_UNIT_HANDLE_INVALID;
    TypeState& state = m_types[type];
    unsigned int end = state.end;
    for (unsigned int i = state.begin; i < end; ++i) {
        if (state.allocated.test(i)) continue;
        state.allocated.set(i);
        PortraitUnit* unit = findPortraitUnit(*this, i);
        if (!unit) return PORTRAIT_UNIT_HANDLE_INVALID;
        unit->used = 1;
        unit->rendered = 0;
        unit->setup = 0;
        return i;
    }
    return PORTRAIT_UNIT_HANDLE_INVALID;
}

int PortraitManager::clearColorBufferForPortrait(EmDrawContext* context, PortraitUnit& unit) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    const PortraitTypeParams& params = m_config.types[unit.type];
    unsigned int color = params.color_canvas;
    unsigned int depth = params.depth_canvas;
    portfolio->SetRenderTarget(context, 0, color);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, depth);
    device->ApplyRenderTarget();
    unsigned int width;
    unsigned int height;
    EmCanvasPortfolio::GetInstance()->GetCanvas(color)->GetPixelSizeTex(width, height);
    EmViewportRange viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = width;
    viewport.height = height;
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    device->SetViewport(viewport);
    device->ClearBuffer(0x3f, 0, 1.0f, 0);
    return 1;
}

int PortraitManager::clearNormalBufferForPortrait(EmDrawContext* context, PortraitUnit& unit) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    const PortraitTypeParams& params = m_config.types[unit.type];
    unsigned int normal = params.normal_canvas;
    unsigned int depth = params.depth_canvas;
    portfolio->SetRenderTarget(context, 0, normal);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, depth);
    device->ApplyRenderTarget();
    unsigned int width;
    unsigned int height;
    EmCanvasPortfolio::GetInstance()->GetCanvas(normal)->GetPixelSizeTex(width, height);
    EmViewportRange viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = width;
    viewport.height = height;
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    device->SetViewport(viewport);
    device->ClearBuffer(0x3f, 0x808000, 1.0f, 0);
    return 1;
}

void PortraitManager::freeUnit(unsigned int id) {
    if (!m_initialized || id > PORTRAIT_UNIT_NUM - 1) return;
    unsigned int type;
    for (type = 0; type < PORTRAIT_TYPE_NUM; ++type) {
        if (id >= m_types[type].begin && id < m_types[type].end) break;
    }
    if (type == PORTRAIT_TYPE_NUM) return;
    m_types[type].allocated.reset(id);
    PortraitUnit* unit = findPortraitUnit(*this, id);
    if (unit) {
        unit->used = 0;
        unit->rendered = 0;
        unit->setup = 0;
    }
}

int PortraitManager::isPortraitRenderLockAcquired(unsigned int id) const {
    MonitorLock lock(m_monitor);
    if (m_render_lock == id) return 1;
    return 0;
}

void PortraitManager::releasePortraitRenderLock(unsigned int id) {
    MonitorLock lock(m_monitor);
    if (m_render_lock == id) m_render_lock = PORTRAIT_UNIT_HANDLE_INVALID;
}

int PortraitManager::renderEdgeFilterForPortrait(EmDrawContext* context, PortraitUnit& unit) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    GameRenderPassTargetState state = GameRenderPass::GetInstancePtr()->GetCurrentTargetStateCopy();
    const PortraitTypeParams& params = m_config.types[unit.type];
    // GUESS: name. x is the edge width.
    const EmVector& edge = *reinterpret_cast<const EmVector*>(&state);
    GE::Blend blend = {0x6250625};
    device->SetBlendState(0, blend);
    device->SetZBufferState(0, 0);
    device->SetColorBufferMaskMrt(0, 1);
    unsigned int color = params.color_canvas;
    float x;
    float y;
    float w;
    float h;
    RenderPass::PostParam post;
    unsigned int source = canvasOrOwn(color, unit);
    unsigned int target = unit.canvas;
    if (target == PORTRAIT_UNIT_HANDLE_INVALID) return 0;

    post.mode = portfolio->GetCanvas(source)->GetCanvasMode();
    unsigned int width;
    unsigned int height;
    portfolio->GetCanvas(source)->GetPixelSizeTex(width, height);
    post.target_width = (float)width;
    post.width = (float)width;
    post.target_height = (float)height;
    post.height = (float)height;
    RenderPass::GetScreenSizeByMode(x, y, w, h, &post);
    unsigned int target_width;
    unsigned int target_height;
    portfolio->GetCanvas(target)->GetPixelSizeRT(target_width, target_height);
    target_width /= params.division_x;
    target_height /= params.division_y;

    {
        EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = width;
        viewport.height = height;
        viewport.min_z = 0.0f;
        viewport.max_z = 1.0f;
        device->SetViewport(viewport);
    }
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0x50));
    {
    float c[4];
    if (params.use_edge_color) {
        c[0] = params.edge_unk;
        c[1] = unit.param.edge_r + params.edge_r;
        c[2] = unit.param.edge_g + params.edge_g;
        c[3] = params.edge_b;
    } else {
        c[0] = edge.x;
        c[1] = edge.y;
        c[2] = edge.z;
        c[3] = edge.w;
    }
    device->SetPixelShaderConstantF(0x6e, c, 1);
    }
    {
    float c[4];
    if (params.edge_width_in_screen) {
        c[0] = edge.x / w;
        c[1] = edge.x / h;
    } else {
        c[0] = edge.x / (float)target_width;
        c[1] = edge.x / (float)target_height;
    }
    c[2] = 0.0f;
    c[3] = 0.0f;
    device->SetPixelShaderConstantF(0x6f, c, 1);
    }
    portfolio->SetTexture(context, 0, params.edge_source_canvas);
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) samplers->SetSampler(context, (GE::ShaderStage)4, 0, m_sampler);
    RenderPass::DrawRectangleBase(context, x, y, w, h, 0.0f, 0.0f);
    GE::Blend opaque = {0x1220122};
    device->SetBlendState(0, opaque);
    device->SetZBufferState(1, 1);
    device->SetColorBufferMaskMrt(0xf, 1);
    return 1;
}

int PortraitManager::renderFigureColorForPortrait(EmDrawContext* context, PortraitUnit& unit) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    const PortraitTypeParams& params = m_config.types[unit.type];
    unsigned int color = params.color_canvas;
    unsigned int depth = params.depth_canvas;
    if (color == PORTRAIT_UNIT_HANDLE_INVALID) color = unit.canvas;
    portfolio->SetRenderTarget(context, 0, color);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, depth);
    GE::Blend blend = {0x6250625};
    device->SetBlendState(0, blend);
    device->SetZBufferState(1, 1);
    device->SetColorBufferMask(0xf);
    device->SetColorBufferMaskMrt(0, 1);
    device->ApplyRenderTarget();
    unsigned int width;
    unsigned int height;
    EmCanvasPortfolio::GetInstance()->GetCanvas(color)->GetPixelSizeTex(width, height);
    EmViewportRange viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = (unsigned int)((float)width * unit.source[3].x);
    viewport.height = (unsigned int)((float)height * unit.source[3].y);
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    device->SetViewport(viewport);
    if (unit.param.draw_color) unit.param.draw_color(unit.param.draw_color_user, context);
    return 1;
}

int PortraitManager::renderFigureNormalForPortrait(EmDrawContext* context, PortraitUnit& unit) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetShaderContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    const PortraitTypeParams& params = m_config.types[unit.type];
    unsigned int normal = params.normal_canvas;
    unsigned int depth = params.depth_canvas;
    portfolio->SetRenderTarget(context, 0, normal);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, depth);
    GE::Blend opaque = {0x1220122};
    device->SetBlendState(0, opaque);
    device->SetZBufferState(1, 1);
    device->SetColorBufferMask(0xf);
    device->SetColorBufferMaskMrt(0, 1);
    device->ApplyRenderTarget();
    unsigned int width;
    unsigned int height;
    EmCanvasPortfolio::GetInstance()->GetCanvas(normal)->GetPixelSizeTex(width, height);
    EmViewportRange viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = (unsigned int)((float)width * unit.source[3].x);
    viewport.height = (unsigned int)((float)height * unit.source[3].y);
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    device->SetViewport(viewport);
    context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0x3a));
    float axes[8] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};
    context->GetGeDeviceContext()->SetPixelShaderConstantF(0x70, axes, 2);
    drawNormal(unit.param, context);
    return 1;
}

int PortraitManager::renderUnionTextureForPortrait(EmDrawContext* context, PortraitUnit& unit) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    const PortraitTypeParams& params = m_config.types[unit.type];
    unsigned int target = unit.canvas;
    portfolio->SetRenderTarget(context, 0, target);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, 0);
    device->ApplyRenderTarget();
    GE::Blend opaque = {0x1220122};
    device->SetBlendState(0, opaque);
    device->SetZBufferState(0, 0);
    device->SetColorBufferMask(0xf);
    device->SetColorBufferMaskMrt(0, 1);
    unsigned int width;
    unsigned int height;
    EmCanvasPortfolio::GetInstance()->GetCanvas(target)->GetPixelSizeTex(width, height);
    {
        EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = width;
        viewport.height = height;
        viewport.min_z = 0.0f;
        viewport.max_z = 1.0f;
        device->SetViewport(viewport);
    }

    {
        float x;
        float y;
        float w;
        float h;
        RenderPass::PostParam post;
        post.mode = portfolio->GetCanvas(target)->GetCanvasMode();
        post.target_width = (float)width;
        post.width = (float)width;
        post.target_height = (float)height;
        post.height = (float)height;
        RenderPass::GetScreenSizeByMode(x, y, w, h, &post);
        portfolio->SetTexture(context, 0, params.union_source_canvas);
        float blend_param[4] = {0.45f, 1.0f, 0.0f, 0.0f};
        device->SetPixelShaderConstantF(0x6e, blend_param, 1);
        if (params.use_union_technique) {
            techniques->ApplyTechnique(context, RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)params.union_technique));
            float offset[4];
            offset[0] = params.union_offset / w;
            offset[1] = params.union_offset / h;
            offset[2] = params.union_unk;
            offset[3] = 0.0f;
            device->SetPixelShaderConstantF(4, offset, 1);
            EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
            if (samplers) samplers->SetSampler(context, (GE::ShaderStage)4, 0, m_sampler_union);
        } else {
            techniques->ApplyTechnique(context, RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0xb5));
            EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
            if (samplers) samplers->SetSampler(context, (GE::ShaderStage)4, 0, m_sampler);
        }
        RenderPass::DrawRectangleFine(context, x, y, w * unit.screen[0].x, h * unit.screen[0].y, w * unit.screen[1].x,
                                      h * unit.screen[1].y, w * unit.screen[2].x, h * unit.screen[2].y,
                                      w * unit.screen[3].x, h * unit.screen[3].y, unit.source[0].x, unit.source[0].y,
                                      unit.source[1].x, unit.source[1].y, unit.source[2].x, unit.source[2].y,
                                      unit.source[3].x, unit.source[3].y, 0.0f, 0.0f);
    }
    device->SetBlendState(0, opaque);
    device->SetZBufferState(1, 1);
    device->SetColorBufferMaskMrt(0xf, 1);
    return 1;
}

void PortraitManager::setupPortraitUnitCanvas(const PortraitTypeParams& params, unsigned int type) {
    unsigned int num = params.unit_num;
    if (!num) return;
    if (!params.canvases) return;
    const std::vector<unsigned int>* canvases = params.canvases;
    if (num > canvases->size() * params.division_x * params.division_y) return;
    unsigned int per_canvas = params.division_x * params.division_y;
    TypeState state = m_types[type];
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    if (!portfolio) return;
    for (unsigned int i = 0; i < num; ++i) {
        PortraitUnit* unit = &m_units[state.begin + i];
        if (!unit) return;
        unit->canvas = canvases->at(i / per_canvas);
        portfolio->GetCanvas(unit->canvas)->SetNoResize(1);
    }
}

void PortraitManager::setupPortraitUnitUVs(const PortraitTypeParams& params, unsigned int type) {
    unsigned int num = params.unit_num;
    if (!num) return;
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
    if (!portfolio) return;
    EmCanvas* color = portfolio->GetCanvas(params.color_canvas);
    if (!color) return;
    unsigned int color_width;
    unsigned int color_height;
    color->GetPixelSizeTex(color_width, color_height);
    if (!color_width || !color_height) return;

    unsigned int columns;
    unsigned int rows;
    if (params.rotate) {
        columns = params.division_y;
        rows = params.division_x;
    } else {
        columns = params.division_x;
        rows = params.division_y;
    }
    float cell_width = 1.0f / (float)columns;
    float cell_height = 1.0f / (float)rows;
    TypeState state = m_types[type];
    for (unsigned int i = 0; i < num; ++i) {
        unsigned int cell = i % (rows * columns);
        PortraitUnit* unit = &m_units[state.begin + i];
        if (!unit) continue;
        float w = cell_width;
        float h = cell_height;
        float offset_x = 0.0f;
        float offset_y = 0.0f;
        unit->type = type;
        EmCanvas* canvas = portfolio->GetCanvas(unit->canvas);
        if (!canvas) continue;
        unsigned int width;
        unsigned int height;
        canvas->GetPixelSizeTex(width, height);
        if (!width || !height) continue;
        if (params.fit) {
            fitCell(w, offset_x, width, params.fit_width);
            fitCell(h, offset_y, height, params.fit_height);
        }
        float cell_x = (float)(cell % columns) * cell_width;
        float cell_y = (float)(cell / columns) * cell_height;
        float left = cell_x + offset_x;
        float top = cell_y + offset_y;
        float right = left + w;
        float bottom = top + h;
        float x0 = left, y0 = top;
        float x1 = left, y1 = bottom;
        float x2 = right, y2 = top;
        float x3 = right, y3 = bottom;
        PortraitVertex* screen = unit->screen;
        screen[0].x = x0;
        screen[0].y = y0;
        screen[1].x = x1;
        screen[1].y = y1;
        screen[2].x = x2;
        screen[2].y = y2;
        screen[3].x = x3;
        screen[3].y = y3;
        if (params.rotate) {
            swapFloat(x0, y0);
            swapFloat(x1, y1);
            swapFloat(x2, y2);
            swapFloat(x3, y3);
            screen[0].x = x0;
            screen[1].x = x1;
            screen[2].x = x2;
            screen[3].x = x3;
            screen[0].y = y0;
            screen[1].y = y1;
            screen[2].y = y2;
            screen[3].y = y3;
        }
        if (params.flip_y) {
            swapFloat(y0, y2);
            swapFloat(y1, y3);
            screen[0].y = y0;
            screen[1].y = y1;
            screen[2].y = y2;
            screen[3].y = y3;
        }
        if (params.flip_x) {
            swapFloat(x0, x1);
            swapFloat(x2, x3);
            screen[0].x = x0;
            screen[1].x = x1;
            screen[2].x = x2;
            screen[3].x = x3;
        }
        float scale_x;
        float scale_y;
        if (params.full_uv) {
            scale_x = 1.0f;
            scale_y = 1.0f;
        } else {
            scale_x = (float)width * w;
            scale_y = (float)height * h;
            if (params.use_scale) {
                scale_x = scale_x * params.scale / (float)color_width;
                scale_y = scale_y * params.scale / (float)color_height;
                if (scale_x < 1.0f) scale_x = 1.0f;
                if (scale_y < 1.0f) scale_y = 1.0f;
            } else {
                scale_x /= (float)color_width;
                scale_y /= (float)color_height;
                float largest = scale_y > scale_x ? scale_y : scale_x;
                float k = 1.0f / largest;
                scale_x *= k;
                scale_y *= k;
            }
        }
        unit->source[0].x = 0.0f;
        unit->source[0].y = 0.0f;
        unit->source[1].x = 0.0f;
        unit->source[1].y = scale_y;
        unit->source[2].x = scale_x;
        unit->source[2].y = 0.0f;
        unit->source[3].x = scale_x;
        unit->source[3].y = scale_y;
        unit->uv[0].x = x0;
        unit->uv[0].y = y0;
        unit->uv[1].x = x1;
        unit->uv[1].y = y1;
        unit->uv[2].x = x2;
        unit->uv[2].y = y2;
        unit->uv[3].x = x3;
        unit->uv[3].y = y3;
        if (params.use_uv_rect) {
            unit->uv[0].x = w * params.uv_left + cell_x;
            unit->uv[0].y = h * params.uv_top + cell_y;
            unit->uv[1].x = w * params.uv_left + cell_x;
            unit->uv[1].y = h * params.uv_bottom + cell_y;
            unit->uv[2].x = w * params.uv_right + cell_x;
            unit->uv[2].y = h * params.uv_top + cell_y;
            unit->uv[3].x = w * params.uv_right + cell_x;
            unit->uv[3].y = h * params.uv_bottom + cell_y;
        }
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
