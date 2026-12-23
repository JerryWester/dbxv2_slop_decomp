// XG::Game::Common::GrassActionManager (render_pass_x64.dll).
#include "Game/Common/GrassActionManager.h"
#include "Afx/IFramework.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTextureContainer.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/GrassActionResource.h"
#include "Game/Common/MatrixUtil.h"
#include "Game/Common/System/RenderSettings.h"
#include "RenderPass/RenderPass.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

using namespace Eva;

namespace {

// A colour given byte by byte (stored blue first). GUESS: the original type.
struct ColorB8 {
    ColorB8(unsigned char r_, unsigned char g_, unsigned char b_, unsigned char a_) {
        r = r_;
        g = g_;
        b = b_;
        a = a_;
    }
    unsigned int Get() const { return *reinterpret_cast<const unsigned int*>(this); }
    unsigned char b, g, r, a;
};

inline void CopyRows(EmMatrix& out, const EmMatrix& in) {
    out.Row(0) = in.Row(0);
    out.Row(1) = in.Row(1);
    out.Row(2) = in.Row(2);
    out.Row(3) = in.Row(3);
}

// An orthographic projection, left-handed, z from 0 to 1.
inline void SetOrthoLH(EmMatrix& out, float width, float height, float near_z, float far_z) {
    CopyRows(out, EmMathConst::mIdentity);
    out.m[0][0] = 1.0f / width * 2.0f;
    out.m[1][1] = 1.0f / height * 2.0f;
    out.m[2][2] = 1.0f / (far_z - near_z);
    out.m[3][2] = -out.m[2][2] * near_z;
}

const float WIND_OFFSET_WRAP = 10.0f;

}  // namespace

GrassActionManager::GrassActionManager()
    : m_enable(1),
      m_action_map(EmMathConst::mIdentity),
      m_view(EmMathConst::mIdentity),
      m_projection(EmMathConst::mIdentity),
      m_center(0.0f, 0.0f, 0.0f, 0.0f),
      m_width(40.0f, 0.0f, 40.0f, 0.0f),
      m_origin(m_center - m_width * EmVector(0.5f, 0.5f, 0.5f, 0.5f)),
      m_resource(nullptr),
      m_height(30.0f),
      m_sampler_noise(0xffffffff),
      m_sampler_map(0xffffffff) {
    m_wind_offset[0] = 0.0f;
    m_wind_offset[1] = 0.0f;
    for (int i = 0; i < RADIAL_DIVISION * 3; ++i) {
        m_radial_vertices[i].x = 0.0f;
        m_radial_vertices[i].y = 0.0f;
        m_radial_vertices[i].z = 0.0f;
        m_radial_vertices[i].u = 0.0f;
        m_radial_vertices[i].v = 1.0f;
    }
}

GrassActionManager::~GrassActionManager() { Finalize(); }

void GrassActionManager::Finalize() {
    if (m_resource) {
        delete m_resource;
        m_resource = nullptr;
    }
    destroySampler();
}

void GrassActionManager::GetActionMapMatrix(EmMatrix& m) const { m = m_action_map; }

void GrassActionManager::GetProjectionMatrix(EmMatrix& m) const { m = m_projection; }

void GrassActionManager::GetViewMatrix(EmMatrix& m) const { m = m_view; }

void GrassActionManager::Initialize() {
    if (!m_resource) m_resource = XG_NEW GrassActionResource;
    createRadialBuffer();
    createSampler();
}

void GrassActionManager::PreRenderMain(EmDrawContext* context) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    System::RenderSettingDesc desc;
    System::RenderSettings::GetDesc(desc);
    if (!desc.grass_action) return;
    if (!m_performance.disable) {
        if (!m_performance.use_combined_map) SetStageWindNoiseTexture(context, 0);
        unsigned int handle = GameRenderPass::GetInstancePtr()->GetTextureHandle((CanvasId)3);
        if (handle != 0xffffffff) {
            EmCanvasPortfolio::GetInstance()->SetVertexTexture(context, 1, handle);
            EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
            if (samplers) samplers->SetSampler(context, (GE::ShaderStage)0, 1, m_sampler_map);
        }
    }
    setShaderConstantGrassAndWindParam(device);
    setShaderConstantActionAreaParam(device);
    setShaderConstantPerformanceParam(device);
}

void GrassActionManager::PreRenderShadowGrass(EmDrawContext* context) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    if (!m_performance.disable) {
        if (!m_performance.use_combined_map) SetStageWindNoiseTexture(context, 0);
        unsigned int handle = GameRenderPass::GetInstancePtr()->GetTextureHandle((CanvasId)3);
        if (handle != 0xffffffff) {
            EmCanvasPortfolio::GetInstance()->SetVertexTexture(context, 1, handle);
            EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
            if (samplers) samplers->SetSampler(context, (GE::ShaderStage)0, 1, m_sampler_map);
        }
    }
    setShaderConstantActionAreaParam(device);
    setShaderConstantGrassAndWindParam(device);
    setShaderConstantPerformanceParam(device);
}

void GrassActionManager::ReleaseResource() {
    if (m_resource) m_resource->Release();
}

void GrassActionManager::RenderGrassActionMap(EmDrawContext* context) {
    if (m_performance.disable) return;
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityPass((EmPriorityPass)1);
    device->ApplyPriority();
    GE::Blend blend = {0x6250625};
    device->SetBlendState(0, blend);
    device->ApplyBlendState(0);
    device->SetZBufferState(0, 0);
    device->ApplyZBufferState();
    device->SetZTestFunc((EmCmpType)8);
    device->ApplyZTestFunc();
    device->SetVertexTexture(1, nullptr);
    if (m_enable) {
        if (m_performance.use_combined_map) {
            drawCombinedGrassActionMap(context);
        } else {
            fadeGrassActionForce(context);
            drawGrassActionChara(context);
        }
    } else {
        device->ClearBuffer(0xf, ColorB8(0x80, 0x80, 0x00, 0xff).Get(), 1.0f, 0);
    }
    device->PushPriority();
    GE::Blend opaque = {0x1220122};
    device->SetBlendState(0, opaque);
    device->ApplyBlendState(0);
    device->SetPriorityPass((EmPriorityPass)0xb);
    device->ApplyPriority();
    device->SetZBufferState(1, 1);
    device->ApplyZBufferState();
    device->SetZTestFunc((EmCmpType)4);
    device->ApplyZTestFunc();
    device->PopPriority();
    device->PopPriority();
}

void GrassActionManager::SetActionMapAreaCenter(const EmVector& center) {
    m_center = center;
    m_origin = m_center - EmVector(0.5f, 0.5f, 0.5f, 0.5f) * m_width;
    UpdateMapProjectionMatrix(nullptr);
}

void GrassActionManager::SetActionMapAreaWidth(const EmVector& width) {
    m_width = width;
    m_origin = m_center - EmVector(0.5f, 0.5f, 0.5f, 0.5f) * width;
    UpdateMapProjectionMatrix(nullptr);
}

void GrassActionManager::SetGrassActionCharaParam(const GrassActionCharaParam& param, const unsigned int& index) {
    if (index < CHARA_NUM) m_chara[index] = param;
}

int GrassActionManager::SetResource(const void** resources, unsigned int num) {
    if (m_resource) return m_resource->SetResource(resources, num);
    return 0;
}

void GrassActionManager::SetStageWindNoiseTexture(EmDrawContext* context, unsigned int slot) {
    if (!context) return;
    if (!IsInitCompleted()) return;
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) samplers->SetSampler(context, (GE::ShaderStage)0, slot, m_sampler_noise);
    int enable = m_enable;
    EmTextureContainer* textures = m_resource->GetTextureContainer();
    if (enable) {
        textures->SetVertexTexture(context, slot, 1);
    } else {
        textures->SetVertexTexture(context, slot, 0);
    }
}

void GrassActionManager::Update() { updateWindParameter(); }

void GrassActionManager::UpdateMapProjectionMatrix(const EmCamera* camera) {
    CopyRows(m_view, EmMathConst::mIdentity);
    CopyRows(m_projection, EmMathConst::mIdentity);
    EmVector eye = m_center;
    float eye_height = eye.y + m_height;
    eye.y = eye_height;
    EmVector at(m_center.x, 0.0f, m_center.z, 1.0f);
    matrixLookAtLH(m_view, eye, at, EmMathConst::vZ);
    SetOrthoLH(m_projection, m_width.x, m_width.z, 1.0f, eye_height);
    EmMatrix view = m_view;
    m_action_map = MultiplyMatrix(view, m_projection);
}

void GrassActionManager::createRadialBuffer() {
    float zs[RADIAL_DIVISION] = {0.0f,           0.5f,        0.866025388f, 1.0f,
                                 0.866025388f,   0.5f,        2.43359288e-08f, -0.49999997f,
                                 -0.866025388f,  -1.0f,       -0.866025448f, -0.50000006f};
    float xs[RADIAL_DIVISION] = {1.0f,        0.866025388f, 0.5f,         1.21679644e-08f,
                                 -0.5f,       -0.866025388f, -1.0f,        -0.866025388f,
                                 -0.5f,       -3.6503895e-08f, 0.49999997f, 0.866025388f};
    for (unsigned int i = 0; i < RADIAL_DIVISION; ++i) {
        unsigned int j = (i + 1) % RADIAL_DIVISION;
        RadialVertex* v = &m_radial_vertices[i * 3];
        v[0].x = 0.0f;
        v[0].y = 0.0f;
        v[0].z = 0.0f;
        v[0].u = (xs[j] + xs[i]) * 0.25f;
        v[0].v = (zs[j] + zs[i]) * 0.25f;
        v[1].x = xs[j];
        v[1].y = 0.0f;
        v[1].z = zs[j];
        v[1].u = 0.5f;
        v[1].v = 0.5f;
        v[2].x = xs[i];
        v[2].y = 0.0f;
        v[2].z = zs[i];
        v[2].u = 0.5f;
        v[2].v = 0.5f;
    }
}

void GrassActionManager::createSampler() {
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (!samplers) return;
    destroySampler();
    GE::SamplerCreationDesc desc;
    desc.address_u = 1;
    desc.address_v = 1;
    desc.filter_min = 2;
    desc.filter_mag = 2;
    desc.filter_mip = 0;
    m_sampler_noise = samplers->CreateAddSampler(desc);
    desc.address_u = 3;
    desc.address_v = 3;
    desc.filter_min = 2;
    desc.filter_mag = 2;
    desc.filter_mip = 0;
    m_sampler_map = samplers->CreateAddSampler(desc);
}

inline void GrassActionManager::destroySampler() {
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) {
        samplers->SafeRemove(m_sampler_noise);
        samplers->SafeRemove(m_sampler_map);
    }
}

void GrassActionManager::drawCombinedGrassActionMap(EmDrawContext* context) {
    if (!IsInitCompleted()) return;
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityPass((EmPriorityPass)2);
    device->PushPriority();
    GE::Blend opaque = {0x1220122};
    device->SetBlendState(0, opaque);
    device->SetColorBufferMask(0xf);
    device->ApplyColorBufferMaskMrt(0);
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->ApplyTechnique(context, RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0xc1));
    setShaderConstantGrassAndWindParam(device);
    setShaderConstantActionAreaParam(device);
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) samplers->SetSampler(context, (GE::ShaderStage)4, 0, m_sampler_noise);
    m_resource->GetTextureContainer()->SetTexture(context, 0, 1);
    RenderPass::DrawRectangleBase(context, 256.0f, 256.0f, 256.0f, 256.0f, 0.0f, 0.0f);
    device->PopPriority();
}

void GrassActionManager::drawGrassActionChara(EmDrawContext* context) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityPass((EmPriorityPass)3);
    device->ApplyPriority();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    context->SetCommonMaterial(RenderPass::GetTechIndex((RenderPass::RenderTechniqueId)0xc0));
    context->ApplyCommonMaterial(3);
    device->SetColorBufferMask(7);
    device->ApplyColorBufferMaskMrt(0);
    for (int c = 0; c < CHARA_NUM; ++c) {
        const GrassActionCharaParam& chara = m_chara[c];
        if (chara.power <= 0.0f) continue;
        RadialVertex* vertices =
            static_cast<RadialVertex*>(device->AllocCommandBuffer(sizeof(m_radial_vertices), 16));
        for (unsigned int i = 0; i < RADIAL_DIVISION; ++i) {
            for (unsigned int k = 0; k < 3; ++k) {
                unsigned int index = i * 3 + k;
                RadialVertex& v = vertices[index];
                const RadialVertex& r = m_radial_vertices[index];
                float scale = m_radial.scale;
                v.x = scale * r.x + chara.pos.x;
                v.z = scale * r.z + chara.pos.z;
                v.y = chara.pos.y;
                v.u = 0.5f;
                v.v = 0.5f;
                if (k == 0) {
                    v.u += r.u * m_radial.uv_scale;
                    v.v += r.v * m_radial.uv_scale;
                }
            }
        }
        EmMatrix wvp = EmMathConst::mIdentity;
        EmMatrix world = wvp;
        wvp = MultiplyMatrix(world, m_action_map);
        _MM_TRANSPOSE4_PS(wvp.r[0], wvp.r[1], wvp.r[2], wvp.r[3]);
        device->SetVertexShaderConstantF(0, &wvp.m[0][0], 4);
        float height[4] = {m_height, m_height, m_height, m_height};
        device->SetVertexShaderConstantF(0xf3, height, 1);
        EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 2, -1);
        device->DrawPrimitiveDirect((EmPrimitiveType)4, RADIAL_DIVISION, vertices, sizeof(RadialVertex));
    }
    device->SetColorBufferMask(0xf);
    device->ApplyColorBufferMaskMrt(0);
    device->PopPriority();
}

void GrassActionManager::fadeGrassActionForce(EmDrawContext* context) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityPass((EmPriorityPass)2);
    device->PushPriority();
    device->SetColorBufferMask(0xf);
    device->ApplyColorBufferMaskMrt(0);
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    float width = (float)framework->GetClientWidth();
    float height = (float)framework->GetClientHeight();
    unsigned int color = ColorB8(0x80, 0x80, 0x00, m_grass.fade_alpha).Get();
    {
        EmRectColor rect_color;
        EmRectFloat rect;
        rect.left = 0.0f;
        rect.top = 0.0f;
        rect.right = width;
        rect.bottom = height;
        rect_color.left_top = color;
        rect_color.right_top = color;
        rect_color.right_bottom = color;
        rect_color.left_bottom = color;
        EmDrawUtil::DrawFillRect2D(context, rect, rect_color, 0.0f);
    }
    device->PopPriority();
}

void GrassActionManager::setShaderConstantActionAreaParam(EmGeDeviceContext* device) {
    float c[4] = {m_origin.x, m_origin.z, 1.0f / m_width.x, 1.0f / m_width.z};
    device->SetVertexShaderConstantF(0xf4, c, 1);
}

void GrassActionManager::setShaderConstantGrassAndWindParam(EmGeDeviceContext* device) {
    float c[4] = {m_height, 1.0f / m_wind.wave_length, m_wind_offset[0], m_wind_offset[1]};
    device->SetVertexShaderConstantF(0xf3, c, 1);
}

void GrassActionManager::setShaderConstantPerformanceParam(EmGeDeviceContext* device) {
    float c[4] = {m_performance.use_combined_map ? 1.0f : 0.0f, m_performance.disable ? 1.0f : 0.0f,
                  m_performance.unk08, m_performance.unk0c};
    device->SetVertexShaderConstantF(0xf6, c, 1);
    device->SetPixelShaderConstantF(0x6f, c, 1);
}

void GrassActionManager::updateWindParameter() {
    float frames = Afx::IFramework::GetInstance()->DoGetTimer()->GetElapsedTime() * 60.0f;
    float dx = m_wind.dir_x, dz = m_wind.dir_z;
    m_wind_offset[0] += dx * m_wind.speed * frames;
    m_wind_offset[1] += dz * m_wind.speed * frames;
    if (m_wind_offset[0] < 0.0f) m_wind_offset[0] += WIND_OFFSET_WRAP;
    if (m_wind_offset[0] > WIND_OFFSET_WRAP) m_wind_offset[0] -= WIND_OFFSET_WRAP;
    if (m_wind_offset[1] < 0.0f) m_wind_offset[1] += WIND_OFFSET_WRAP;
    if (m_wind_offset[1] > WIND_OFFSET_WRAP) m_wind_offset[1] -= WIND_OFFSET_WRAP;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
