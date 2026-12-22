// XG::MassPtcl::MassiveParticlesInterface and MassiveParticlesClient.
#include "MassPtcl/MassiveParticlesInterface.h"
#include <string.h>
#include <algorithm>
#include "XG/Heap.h"
#include "Afx/IFramework.h"
#include "XG/Timer.h"
#include "Eva/EmCompute.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmGenericBuffer.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmMath.h"
#include "Eva/EmSampler.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmTask.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/EmVertexBuffer.h"
#include "Game/Common/System/RenderSettings.h"

// Retail calls the shared out-of-line string constructor (sub_18005d830) and
// destructor (ICF-folded with _Tidy_deallocate), as in ParticlePreset.cpp.
extern template std::basic_string<char>::basic_string(const char*);
extern template std::basic_string<char>::~basic_string();

namespace XG {
namespace MassPtcl {

using namespace Eva;
using Game::Common::System::RenderSettingDesc;
using Game::Common::System::RenderSettings;

namespace {

// The quad every particle is drawn as: position and texture coordinate.
struct QuadVertex {
    float x, y, z;
    float u, v;
};

// What the emit shader reads for one emitter.
struct EmitterParam {
    float initial_velocity[3];   // 0x00
    unsigned int emission_num;   // 0x0c
    float lifetime;              // 0x10
    float emission_radius;       // 0x14
    float emission_dir_range;    // 0x18
    unsigned int random_seed;    // 0x1c
    float emission_area[4];      // 0x20
    float color[3];              // 0x30
    float glare_color_coeff;     // 0x3c
    float emission_position[3];  // 0x40
    float size;                  // 0x4c
    float base_position[3];      // 0x50
    float resistance;            // 0x5c
};

// What the update shader reads.
struct UpdateParam {
    float gravity[3];                // 0x00
    float elapsed_time;              // 0x0c
    unsigned int free_particle_num;  // 0x10
    float flow_velocity;             // 0x14
    float flow_attenuation_start;    // 0x18
    float flow_attenuation_end;      // 0x1c
    float curl_scale[3];             // 0x20
    unsigned int curl_octaves;       // 0x2c octaves << 16 | wavelength
    float curl_offset[3];            // 0x30
    float curl_persistence;          // 0x3c
    unsigned int unk40[4];           // 0x40
};

QuadVertex s_quad_vertices[4];
unsigned short s_quad_indices[4] = {0, 1, 2, 3};

inline Vector4 makeVector4(float x, float y, float z, float w) {
    Vector4 v = {x, y, z, w};
    return v;
}

// EmVector and Vector4 are both four floats.
inline const Vector4& asVector4(const EmVector& v) {
    return *reinterpret_cast<const Vector4*>(&v);
}

}  // namespace

const unsigned int MassiveParticlesInterface::c_max_particle_num = 0x10000;

MassiveParticlesInterface::MassiveParticlesInterface()
    : m_initialized(0),
      m_texture_ready(0),
      m_vertex_buffer(INVALID_HANDLE),
      m_index_buffer(INVALID_HANDLE),
      m_dispatch_args(INVALID_HANDLE),
      m_draw_args{(unsigned int)INVALID_HANDLE, (unsigned int)INVALID_HANDLE},
      m_file_loader(),
      m_texture(nullptr),
      m_sampler(INVALID_HANDLE),
      m_setup_shader(-1),
      m_update_shader(-1),
      m_buffer_index(0),
      m_has_particles(1),
      m_reset_request(1),
      m_reset(0),
      m_activity(ACTIVITY_NONE),
      m_preset_enabled(0),
      m_preset_index(0),
      m_emission_type_index(0),
      m_unk6c(0),
      m_render_type_index(0),
      m_unk74(0),
      m_render_translation(makeVector4(0.0f, 0.0f, 0.0f, 0.0f)),
      m_update_request(0),
      m_skip_render_request(0),
      m_particle_manager(XG_NEW ParticleManager),
      m_client_handle(INVALID_HANDLE),
      m_released_client_handle(INVALID_HANDLE),
      m_client(XG_NEW MassiveParticlesClient),
      m_monitor(0) {
    for (int i = 0; i < PARTICLE_BUFFER_NUM; ++i) m_particle_buffers[i] = INVALID_HANDLE;
}

MassiveParticlesInterface::~MassiveParticlesInterface() {
    Finalize();
}

unsigned __int64 MassiveParticlesInterface::CreateClient() {
    MonitorLock lock(m_monitor);
    unsigned __int64 handle = allocClientHandle();
    if (MassiveParticlesClient* client = GetClient(handle)) client->Initialize();
    return handle;
}

void MassiveParticlesInterface::Finalize() {
    m_initialized = 0;
    ReleaseAllClients();
    m_activity = ACTIVITY_NONE;
    m_particle_manager->ReleaseAllEmitters();
    m_emission_types.clear();
    m_emission_types.shrink_to_fit();
    m_render_types.clear();
    m_render_types.shrink_to_fit();
    m_presets.clear();
    m_presets.shrink_to_fit();
    for (int i = PARTICLE_BUFFER_NUM - 1; i >= 0; --i) {
        EmGenericBufferMemoryPool::GetInstance()->SafeRemove(m_particle_buffers[i]);
    }
    EmGenericBufferMemoryPool::GetInstance()->SafeRemove(m_draw_args[1]);
    EmGenericBufferMemoryPool::GetInstance()->SafeRemove(m_draw_args[0]);
    EmGenericBufferMemoryPool::GetInstance()->SafeRemove(m_dispatch_args);
    EmIndexBufferMemoryPool::GetInstance()->SafeRemove(m_index_buffer);
    EmVertexBufferMemoryPool::GetInstance()->SafeRemove(m_vertex_buffer);
}

void MassiveParticlesInterface::Initialize() {
    Finalize();

    s_quad_vertices[0].x = -0.5f;
    s_quad_vertices[0].y = 0.5f;
    s_quad_vertices[0].z = 0.0f;
    s_quad_vertices[0].u = 0.0f;
    s_quad_vertices[0].v = 0.0f;
    s_quad_vertices[1].x = -0.5f;
    s_quad_vertices[1].y = -0.5f;
    s_quad_vertices[1].z = 0.0f;
    s_quad_vertices[1].u = 0.0f;
    s_quad_vertices[1].v = 1.0f;
    s_quad_vertices[2].x = 0.5f;
    s_quad_vertices[2].y = 0.5f;
    s_quad_vertices[2].z = 0.0f;
    s_quad_vertices[2].u = 1.0f;
    s_quad_vertices[2].v = 0.0f;
    s_quad_vertices[3].x = 0.5f;
    s_quad_vertices[3].y = -0.5f;
    s_quad_vertices[3].z = 0.0f;
    s_quad_vertices[3].u = 1.0f;
    s_quad_vertices[3].v = 1.0f;
    m_vertex_buffer = EmVertexBufferMemoryPool::GetInstance()->CreateAddVB(
        s_quad_vertices, 4, sizeof(QuadVertex), (EmVertexBufferUsageType)0, 0);
    m_index_buffer =
        EmIndexBufferMemoryPool::GetInstance()->CreateAddIB(s_quad_indices, 4, (EmIndexBufferElementType)0, 0);

    {
        // Thread groups of the update shader, written by the setup shader.
        unsigned int args[3] = {0, 0, 0};
        GE::GenericBufferCreationDesc desc;
        desc.flags = 0x1004200;
        desc.size = sizeof(args);
        desc.data = args;
        m_dispatch_args = EmGenericBufferMemoryPool::GetInstance()->CreateAddGB(desc);
    }
    {
        // Index count per instance, then the instance count the particles fill in.
        unsigned int args[5] = {4, 0, 0, 0, 0};
        GE::GenericBufferCreationDesc desc;
        desc.flags = 0x4200;
        desc.size = sizeof(args);
        desc.data = args;
        m_draw_args[0] = EmGenericBufferMemoryPool::GetInstance()->CreateAddGB(desc);
        m_draw_args[1] = EmGenericBufferMemoryPool::GetInstance()->CreateAddGB(desc);
    }
    {
        GE::GenericBufferCreationDesc desc;
        desc.size = 0x50 * c_max_particle_num;
        desc.flags = 0x1001400;
        desc.stride = 0x50;
        desc.count = c_max_particle_num;
        for (int i = 0; i < PARTICLE_BUFFER_NUM; ++i) {
            m_particle_buffers[i] = EmGenericBufferMemoryPool::GetInstance()->CreateAddGB(desc);
        }
    }

    EmCsContainer* cs = EmCsContainer::GetInstance();
    m_setup_shader = cs->GetIndex("GPUParticleSetupUpdateArg_CS");
    m_update_shader = cs->GetIndex("GPUParticleUpdate_CS");
    m_pre_render = nullptr;
    m_post_render = nullptr;

    m_particle_manager->SetFlowVelocity(5.0f);
    m_particle_manager->SetFlowAttenuation(0.0f, 5.0f);
    m_particle_manager->SetCurlParameter(asVector4(EmVector(1.0f, 1.0f, 1.0f, 0.0f)),
                                         asVector4(EmVector(0.0f, -100.0f, 0.0f, 0.0f)), 4, 0x80, 1.0f);
    m_particle_manager->SetGravity(asVector4(EmVector(0.0f, 0.0f, 0.0f, 0.0f)));

    m_presets.emplace_back(XG_NEW PresetEmberParticles, "EmberParticles");
    m_presets.emplace_back(XG_NEW PresetWelding, "Welding");
    m_presets.emplace_back(XG_NEW PresetFriction, "Friction");
    m_presets.emplace_back(XG_NEW PresetSnowfall, "Snowfall");
    m_presets.emplace_back(XG_NEW PresetConfettiFall, "ConfettiFall");
    m_presets.emplace_back(XG_NEW PresetGrassFlow, "GrassFlow");
    m_presets.emplace_back(XG_NEW PresetExplosion, "Explosion");
    m_presets.emplace_back(XG_NEW PresetEnergyEmission, "EnergyEmission");
    m_presets.emplace_back(XG_NEW PresetFireball, "Fireball");
    for (PresetEntry& preset : m_presets) preset.first->Initialize();

    m_emission_types.emplace_back(cs->GetIndex("GPUParticleEmitSphere_CS"), "Sphere");
    m_emission_types.emplace_back(cs->GetIndex("GPUParticleEmitCylinder_CS"), "Cylinder");

    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    m_render_types.emplace_back(techniques->GetIndex("GPUParticleRenderRect"), "Rect");
    m_render_types.emplace_back(techniques->GetIndex("GPUParticleRenderRound"), "Round");
    m_render_types.emplace_back(techniques->GetIndex("GPUParticleRenderRoundFade"), "RoundFade");
    m_render_types.emplace_back(techniques->GetIndex("GPUParticleRenderLine"), "Line");
    m_render_types.emplace_back(techniques->GetIndex("GPUParticleRenderConfetti"), "Confetti");
    m_render_types.emplace_back(techniques->GetIndex("GPUParticleRenderGrass"), "Grass");

    m_activity = ACTIVITY_LOW;
    m_presets[m_preset_index].first->Start(m_particle_manager.get());
    m_preset_enabled = 0;
    m_reset_request = 1;
    m_initialized = 1;

    if (m_file_loader) {
        m_file_loader->Request(0, "data/vfx/cmn/grass_tile.emb", 1);
        m_file_loader->Execute();
        m_texture_ready = 0;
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
        }
    } else {
        m_texture_ready = 1;
    }
}

int MassiveParticlesInterface::IsPresetDisableOption(const char* name) const {
    if (strcmp(name, "GrassFlow") == 0) {
        RenderSettingDesc desc;
        RenderSettings::GetDesc(desc);
        if (!desc.unk2c) return 1;
    }
    return 0;
}

void MassiveParticlesInterface::MakeMassiveParticleRenderPassTaskState(int update_arg, int render_arg,
                                                                       RenderPass::SubScenePriority update_priority,
                                                                       RenderPass::SubScenePriority render_priority,
                                                                       DrawCallback pre_render,
                                                                       DrawCallback post_render) {
    RenderPass::State* state = RenderPass::GetNextTaskState();
    state->m_task.func = updateMassiveParticles;
    state->m_task.name = "Update Massive Particles";
    state->m_task.arg = update_arg;
    state->m_task.priority = update_priority;
    state->m_task.unk18 = 0;

    state = RenderPass::GetNextTaskState();
    state->m_task.func = renderMassiveParticles;
    state->m_task.name = "Render Massive Particles";
    state->m_task.arg = render_arg;
    state->m_task.priority = render_priority;
    state->m_task.unk18 = 1;
    state->m_render_flags |= 4;
    state->m_blend = 0x1220122;

    m_pre_render = pre_render;
    m_post_render = post_render;
}

void MassiveParticlesInterface::ReleaseClient(unsigned __int64 handle) {
    MonitorLock lock(m_monitor);
    if (MassiveParticlesClient* client = GetClient(handle)) client->Initialize();
    releaseClientHandle(handle);
}

void MassiveParticlesInterface::SetEmissionType(const char* name) {
    std::vector<ShaderEntry>::iterator it = std::find_if(m_emission_types.begin(), m_emission_types.end(), [&](const ShaderEntry& entry) {
        return entry.second.compare(name) == 0;
    });
    m_emission_type_index = (unsigned int)std::distance(m_emission_types.begin(), it);
}

void MassiveParticlesInterface::SetFileLoader(const FileLoaderFactory& factory) {
    if (factory) m_file_loader = factory(1);
}

void MassiveParticlesInterface::SetPreset(int enable, unsigned int index) {
    m_presets[m_preset_index].first->Start(m_particle_manager.get());
    if (enable) {
        m_preset_enabled = 1;
        m_preset_index = index;
        SetEmissionType(m_presets[index].first->GetEmissionTypeName());
        SetRenderType(m_presets[m_preset_index].first->GetRenderTypeName());
    } else {
        m_preset_enabled = 0;
    }
}

void MassiveParticlesInterface::SetRenderType(const char* name) {
    std::vector<RenderEntry>::iterator it = std::find_if(m_render_types.begin(), m_render_types.end(), [&](const RenderEntry& entry) {
        return entry.second.compare(name) == 0;
    });
    m_render_type_index = (unsigned int)std::distance(m_render_types.begin(), it);
}

void MassiveParticlesInterface::dispatchPtclUpdate() {
    if (!m_has_particles && !m_reset) return;

    EmDraw* draw = EmDraw::GetInstance();
    EmDrawContext* context = draw->GetContext(0);
    unsigned int current = m_buffer_index;
    unsigned int previous = (m_buffer_index - 1) % PARTICLE_BUFFER_NUM;
    unsigned int draw_args = m_draw_args[0];
    if (m_reset) draw_args = m_draw_args[1];
    unsigned int previous_count = !m_reset ? ~0u : 0;
    int first = 1;

    EmComputeBatchDispatcher batch;
    std::unique_ptr<EmitterParam[]> params(XG_NEW EmitterParam[m_particle_manager->GetEmitterNum()]);
    unsigned int emitted = 0;
    if (m_activity > ACTIVITY_LOW) {
        EmitterParam* param = params.get();
        std::pair<ParticleManager::EmitterMap::iterator, ParticleManager::EmitterMap::iterator> emitters =
            m_particle_manager->EnumerateEmitters();
        for (ParticleManager::EmitterMap::iterator it = emitters.first; it != emitters.second; ++it) {
            ParticleEmitter* emitter = it->second.get();
            if (emitted + emitter->GetEmissionNum() > c_max_particle_num) continue;
            emitted += emitter->GetEmissionNum();

            EmitterParam* p = param++;
            p->initial_velocity[0] = emitter->GetInitialVelocity().x;
            p->initial_velocity[1] = emitter->GetInitialVelocity().y;
            p->initial_velocity[2] = emitter->GetInitialVelocity().z;
            p->emission_num = emitter->GetEmissionNum();
            p->lifetime = emitter->GetLifetimeSec();
            p->emission_radius = emitter->GetEmissionRadius();
            p->emission_dir_range = emitter->GetEmissionDirRange();
            p->random_seed = emitter->GetEmissionRandomSeed();
            p->emission_area[0] = emitter->GetEmissionArea().x;
            p->emission_area[1] = emitter->GetEmissionArea().y;
            p->emission_area[2] = emitter->GetEmissionArea().z;
            p->emission_area[3] = emitter->GetEmissionArea().w;
            p->color[0] = emitter->GetColor().GetR() * (1.0f / 255.0f);
            p->color[1] = emitter->GetColor().GetG() * (1.0f / 255.0f);
            p->color[2] = emitter->GetColor().GetB() * (1.0f / 255.0f);
            p->glare_color_coeff = emitter->GetGlareColorCoeff();
            p->emission_position[0] = emitter->GetEmissionPosition().x;
            p->emission_position[1] = emitter->GetEmissionPosition().y;
            p->emission_position[2] = emitter->GetEmissionPosition().z;
            p->size = emitter->GetSize();
            p->base_position[0] = emitter->GetBasePosition().x;
            p->base_position[1] = emitter->GetBasePosition().y;
            p->base_position[2] = emitter->GetBasePosition().z;
            p->resistance = emitter->GetResistance();

            unsigned int groups = (p->emission_num + 63) / 64;
            if (groups) {
                batch.AppendDispatcher(std::move(EmComputeDispatcher(m_emission_types[m_emission_type_index].first)
                                                     .AddRWGenericBuffer(0, (GE::GenericBufferType)2,
                                                                         m_particle_buffers[current], first ? 0 : ~0u)
                                                     .AddConstantBufferByCopy(0, p, sizeof(EmitterParam))),
                                       groups, 1, 1);
                first = 0;
            }
        }
    }

    struct SetupParam {
        unsigned int v0;
        unsigned int v1;
        unsigned int v2;
        unsigned int v3;
    };
    const SetupParam args = {4, 0, 0, 0};
    batch.AppendDispatcher(std::move(EmComputeDispatcher(m_setup_shader)
                                         .AddGenericBuffer(0, (GE::GenericBufferType)1, draw_args)
                                         .AddRWGenericBuffer(0, (GE::GenericBufferType)1, m_dispatch_args, ~0u)
                                         .AddConstantBufferByCopy(0, &args, sizeof(args))),
                           1, 1, 1);

    UpdateParam param;

    param.gravity[0] = m_particle_manager->GetGravity().x;
    param.gravity[1] = m_particle_manager->GetGravity().y;
    param.gravity[2] = m_particle_manager->GetGravity().z;
    param.elapsed_time = m_particle_manager->GetElapsedTime();
    param.free_particle_num = c_max_particle_num - emitted;
    param.flow_velocity = m_particle_manager->GetFlowVelocity();
    param.flow_attenuation_start = m_particle_manager->GetFlowAttenuationStart();
    param.flow_attenuation_end = m_particle_manager->GetFlowAttenuationEnd();
    param.curl_scale[0] = m_particle_manager->GetCurlScale().x;
    param.curl_scale[1] = m_particle_manager->GetCurlScale().y;
    param.curl_scale[2] = m_particle_manager->GetCurlScale().z;
    ParticleManager* manager = m_particle_manager.get();
    param.curl_octaves = manager->GetCurlOctaves() << 16 | manager->GetCurlWavelength();
    param.curl_offset[0] = m_particle_manager->GetCurlOffset().x;
    param.curl_offset[1] = m_particle_manager->GetCurlOffset().y;
    param.curl_offset[2] = m_particle_manager->GetCurlOffset().z;
    param.curl_persistence = m_particle_manager->GetCurlPersistence();
    param.unk40[0] = 4;
    param.unk40[1] = 0;
    param.unk40[2] = 0;
    param.unk40[3] = 0;

    batch.AppendIndirectDispatcher(
        std::move(EmComputeDispatcher(m_update_shader)
                      .AddGenericBuffer(0, (GE::GenericBufferType)1, draw_args)
                      .AddRWGenericBuffer(0, (GE::GenericBufferType)2, m_particle_buffers[previous], previous_count)
                      .AddRWGenericBuffer(1, (GE::GenericBufferType)2, m_particle_buffers[current], first ? 0 : ~0u)
                      .AddConstantBufferByCopy(0, &param, sizeof(param))),
        m_dispatch_args, 0);

    batch.DispatchAll(context);
    EmGenericBufferMemoryPool::GetInstance()->CopyStructureCount(context, m_draw_args[0], 4,
                                                                 m_particle_buffers[current]);
}

void MassiveParticlesInterface::preRender() {
    EmShaderContext* shader = EmDraw::GetInstance()->GetContext(0)->GetShaderContext();
    EmMatrix world;
    world.Row(0) = EmMathConst::mIdentity.Row(0);
    world.Row(1) = EmMathConst::mIdentity.Row(1);
    world.Row(2) = EmMathConst::mIdentity.Row(2);
    world.Row(3) = EmMathConst::mIdentity.Row(3);
    world.m[3][0] = m_render_translation.x;
    world.m[3][1] = m_render_translation.y;
    world.m[3][2] = m_render_translation.z;
    shader->SetWorldMatrix(world);
}

void MassiveParticlesInterface::render() {
    if (m_skip_render_request > 0) {
        _InterlockedExchange(reinterpret_cast<volatile long*>(&m_skip_render_request), 0);
        return;
    }
    if (!m_texture_ready) return;

    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    unsigned int current = m_buffer_index;
    preRender();
    GE::Blend blend = {0x6250625};
    device->SetBlendState(0, blend);
    device->ApplyAlphaTestFunc();
    device->SetCullMode((EmCullMode)0);
    device->ApplyCullMode();
    context->SetCommonMaterial(m_render_types[m_render_type_index].first);
    context->SetMaterialEnable(0);
    context->ApplyCommonMaterial(3);
    device->SetVertexShaderConstantF(0xf3, &m_particle_manager->GetRenderParamVS(0).x, 1);
    device->SetVertexShaderConstantF(0xf4, &m_particle_manager->GetRenderParamVS(1).x, 1);
    EmVertexBufferMemoryPool::GetInstance()->SetVertexBuffer(context, m_vertex_buffer);
    EmIndexBufferMemoryPool::GetInstance()->SetIndexBuffer(context, m_index_buffer);
    if (m_texture) {
        context->SetTextureEnable(1);
        m_texture->SetTexture(context, 0, 0);
        EmSamplerMemoryPool::GetInstance()->SetSampler(context, (GE::ShaderStage)4, 0, m_sampler);
    }
    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 2, -1);
    EmGenericBufferMemoryPool::GetInstance()->SetGenericBuffer(context, (GE::ShaderStage)0, 0,
                                                               (GE::GenericBufferType)2, m_particle_buffers[current]);
    GE::GenericBuffer* args =
        EmGenericBufferMemoryPool::GetInstance()->GetGenericBuffer(m_draw_args[0])->GetBufferPointer();
    device->DrawIndexedInstancedIndirectPrimitive((EmPrimitiveType)5, args, 0);
    context->SetMaterialEnable(1);
    context->SetTextureEnable(1);
}

void MassiveParticlesInterface::renderMassiveParticles(EmTask& task) {
    RenderSettingDesc desc;
    RenderSettings::GetDesc(desc);
    if (!desc.unk24) return;
    MassiveParticlesInterface* self = GetInstancePtr();
    if (!self || !self->m_initialized) return;

    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    (void)device;
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    RenderPass::BeginRender(context, work);
    if (self->m_pre_render) self->m_pre_render(context);
    self->render();
    if (self->m_post_render) self->m_post_render(context);
    RenderPass::EndRender(context, work);
}

void MassiveParticlesInterface::update() {
    RenderSettingDesc desc;
    RenderSettings::GetDesc(desc);
    if (!desc.unk24) return;

    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    if (m_file_loader && m_file_loader->IsCompleted() && !m_texture_ready) {
        m_texture_ready = 1;
        m_texture = EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_texture->Create(m_file_loader->GetData(0), 3, 0);
        m_file_loader->ReleaseData(0);
        m_file_loader->Request(0, nullptr, 0);
    }

    int reset;
    if (m_reset_request) {
        m_reset_request = 0;
        reset = 1;
    } else {
        reset = 0;
    }
    m_reset = reset;
    if (reset) m_particle_manager->ResetState();

    float elapsed = 1.0f / 60.0f;
    if (!(framework->DoGetTimer()->GetElapsedTime() > 0.0f)) elapsed = 0.0f;
    if (m_update_request == 0) elapsed = 0.0f;
    _InterlockedExchange(reinterpret_cast<volatile long*>(&m_update_request), 0);

    if (IsPresetUpdateActive()) m_presets[m_preset_index].first->Update(m_particle_manager.get(), elapsed);
    m_particle_manager->Update(elapsed);
    m_has_particles = m_particle_manager->GetElapsedTime() > 0.0f;
    if (m_activity == ACTIVITY_NONE) {
        m_has_particles = 0;
    } else if (m_has_particles) {
        m_buffer_index = (m_buffer_index - 1) % PARTICLE_BUFFER_NUM;
    }
}

void MassiveParticlesInterface::updateMassiveParticles(EmTask& task) {
    MassiveParticlesInterface* self = GetInstancePtr();
    if (!self || !self->m_initialized) return;

    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    (void)device;
    self->update();
    RenderPass::BeginRender(context, work);
    self->dispatchPtclUpdate();
    RenderPass::EndRender(context, work);
}

// MassiveParticlesClient: forwards to the interface while it exists.

ParticleManager* MassiveParticlesClient::GetParticleManager() {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return nullptr;
    return p->GetParticleManager();
}

void MassiveParticlesClient::ResetParticles() {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->ResetParticles();
}

void MassiveParticlesClient::SetActivity(MassiveParticlesInterface::ParticleActivityLevel level) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->SetActivity(level);
}

MassiveParticlesInterface::ParticleActivityLevel MassiveParticlesClient::GetParticleActivity() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return MassiveParticlesInterface::ACTIVITY_NONE;
    return p->GetParticleActivity();
}

void MassiveParticlesClient::SetPreset(int enable, unsigned int index) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->SetPreset(enable, index);
}

unsigned int MassiveParticlesClient::GetPresetIndex() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->GetPresetIndex();
}

int MassiveParticlesClient::IsPresetEnabled() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->IsPresetEnabled();
}

int MassiveParticlesClient::IsPresetUpdateActive() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->IsPresetUpdateActive();
}

int MassiveParticlesClient::IsPresetEnd(unsigned int index) const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->IsPresetEnd(index);
}

int MassiveParticlesClient::IsPresetRepeat(unsigned int index) const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->IsPresetRepeat(index);
}

void MassiveParticlesClient::RestartPreset() {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->RestartPreset();
}

const PresetControlParam& MassiveParticlesClient::GetPresetControlParam() {
    return MassiveParticlesInterface::GetInstancePtr()->GetPresetControlParam();
}

void MassiveParticlesClient::SetPresetControlParam(const PresetControlParam& param) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->SetPresetControlParam(param);
}

void MassiveParticlesClient::SetEmissionType(unsigned int index) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->SetEmissionType(index);
}

void MassiveParticlesClient::SetEmissionType(const char* name) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->SetEmissionType(name);
}

unsigned int MassiveParticlesClient::GetEmissionTypeIndex() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->GetEmissionTypeIndex();
}

const char* MassiveParticlesClient::GetEmissionTypeName(unsigned int index) const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return nullptr;
    return p->GetEmissionTypeName(index);
}

unsigned __int64 MassiveParticlesClient::GetEmissionTypeNum() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->GetEmissionTypeNum();
}

void MassiveParticlesClient::SetRenderType(unsigned int index) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->SetRenderType(index);
}

void MassiveParticlesClient::SetRenderType(const char* name) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) p->SetRenderType(name);
}

unsigned int MassiveParticlesClient::GetRenderTypeIndex() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->GetRenderTypeIndex();
}

const char* MassiveParticlesClient::GetRenderTypeName(unsigned int index) const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return nullptr;
    return p->GetRenderTypeName(index);
}

unsigned __int64 MassiveParticlesClient::GetRenderTypeNum() const {
    MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr();
    if (!p) return 0;
    return p->GetRenderTypeNum();
}

void MassiveParticlesClient::SetRenderTranslation(const Vector4& translation) {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) {
        p->m_render_translation = translation;
    }
}

const Vector4& MassiveParticlesClient::GetRenderTranslation() const {
    return MassiveParticlesInterface::GetInstancePtr()->m_render_translation;
}

}  // namespace MassPtcl
}  // namespace XG
