#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmMaterial.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Eva {

EmShaderContext* EmDrawContext::GetShaderContext() { return &m_shader_context; }
const EmShaderContext* EmDrawContext::GetShaderContext() const { return &m_shader_context; }
EmGeDeviceContext* EmDrawContext::GetGeDeviceContext() { return &m_ge_device_context; }
const EmGeDeviceContext* EmDrawContext::GetGeDeviceContext() const { return &m_ge_device_context; }
const GE::DeviceWin32Dx11* EmDrawContext::GetGeDevice() const {
    return &m_ge_device_context.m_device;
}
const GE::CmdUnit* EmDrawContext::GetCommandUnit() const { return reinterpret_cast<const GE::CmdUnit*>(m_ge_device_context.m_cmd_unit); }
unsigned int EmDrawContext::GetContextId() const { return m_context_id; }

void EmDrawContext::SetD3DDevice(ID3D11Device* device, ID3D11DeviceContext* device_context) {
    m_device = device;
    m_device_context = device_context;
}

void EmDrawContext::ResetContext(unsigned int a, unsigned int b) {
    m_shader_context.ResetContext(a, b);
    m_ge_device_context.ResetContextStateCommand();
}

void EmDrawContext::SetCommonMaterial(int index) { m_state.m_common_material_index = index; }
int EmDrawContext::GetCommonMaterialIndex() { return m_state.m_common_material_index; }

EmTextureContainer* EmDrawContext::GetTextureContainer() { return m_state.m_texture_container; }
void EmDrawContext::SetTextureContainer(EmTextureContainer* container) { m_state.m_texture_container = container; }
EmMaterialContainer* EmDrawContext::GetMaterialContainer() { return m_state.m_material_container; }
void EmDrawContext::SetMaterialContainer(EmMaterialContainer* container) { m_state.m_material_container = container; }
unsigned int EmDrawContext::GetMaterialAnimationChannelFlag() const { return m_state.m_material_animation_channel; }
void EmDrawContext::SetMaterialAnimationChannelFlag(unsigned int flag) { m_state.m_material_animation_channel = flag; }

unsigned int EmDrawContext::GetDrawContextFlag() const { return m_state.m_flags; }
void EmDrawContext::SetDrawContextFlag(unsigned int flag) { m_state.m_flags = flag; }
void EmDrawContext::SetDrawContextFlagOn(unsigned int flag) { m_state.m_flags |= flag; }
void EmDrawContext::SetDrawContextFlagOff(unsigned int flag) { m_state.m_flags &= ~flag; }
int EmDrawContext::IsDrawContextFlag(unsigned int flag) const { return (m_state.m_flags & flag) == flag; }

#define FLAG_ACCESSORS(Name, FLAG, SHIFT)                                 \
    int EmDrawContext::Get##Name##Enable() const { return (m_state.m_flags >> SHIFT) & 1; } \
    void EmDrawContext::Set##Name##Enable(int enable) {                  \
        if (enable)                                                       \
            m_state.m_flags |= FLAG;                                              \
        else                                                              \
            m_state.m_flags &= ~FLAG;                                             \
    }

FLAG_ACCESSORS(Texture, FLAG_TEXTURE, 0)
FLAG_ACCESSORS(Material, FLAG_MATERIAL, 1)
FLAG_ACCESSORS(BlendSort, FLAG_BLEND_SORT, 2)
FLAG_ACCESSORS(BlendOnlySubScene, FLAG_BLEND_ONLY_SUB_SCENE, 4)
FLAG_ACCESSORS(PrevPaletteMatrix, FLAG_PREV_PALETTE_MATRIX, 5)
FLAG_ACCESSORS(StencilObjectMode, FLAG_STENCIL_OBJECT_MODE, 6)
FLAG_ACCESSORS(SubSceneChange, FLAG_SUB_SCENE_CHANGE, 7)
FLAG_ACCESSORS(AcaaMode, FLAG_ACAA_MODE, 8)

int EmDrawContext::GetFrustumCullingEnable(EmFrustum* frustum, EmMatrix* matrix) const {
    int enable = (m_state.m_flags >> 3) & 1;
    if (enable) {
        if (frustum) *frustum = m_state.m_culling_frustum;
        if (matrix) *matrix = m_state.m_culling_matrix;
    }
    return enable;
}

void EmDrawContext::SetFrustumCullingEnable(int enable, const EmFrustum* frustum, const EmMatrix* matrix) {
    if (enable) {
        m_state.m_flags |= FLAG_FRUSTUM_CULLING;
        if (frustum) m_state.m_culling_frustum = *frustum;
        if (matrix) m_state.m_culling_matrix = *matrix;
    } else {
        m_state.m_flags &= ~FLAG_FRUSTUM_CULLING;
    }
}

int EmDrawContext::GetShadowMapTextureEnable() const { return (m_state.m_flags >> 9) & 1; }

void EmDrawContext::ApplyShadowMapTexture() {
    const auto handle = m_state.m_shadow_map_canvas;
    if (!handle)
        return;

    EmCanvasPortfolio::GetInstance();
    const auto* canvas = EmCanvasMemoryPool::m_pInstance->m_pool.Find(handle);
    const auto* view = canvas->data.m_srv.Get();
    const auto slot = m_state.m_shadow_map_slot;
    auto* command = m_ge_device_context.m_device.m_command_list->Allocate(4, 8);
    constexpr unsigned int set_texture = 0x4a;
    GE::CommandArg stage;
    stage.stage = static_cast<GE::ShaderStage>(4);
    command[0] = (set_texture << 16) | 4;
    reinterpret_cast<GE::CommandArg*>(command)[1] = stage;
    command[2] = slot;
    command[3] = reinterpret_cast<unsigned long long>(view);
}

void EmDrawContext::SetShadowMapTextureEnable(int enable, unsigned int slot, unsigned int canvas) {
    if (enable) {
        m_state.m_flags |= FLAG_SHADOW_MAP_TEXTURE;
        m_state.m_shadow_map_slot = slot;
        m_state.m_shadow_map_canvas = canvas;
    } else {
        m_state.m_flags &= ~FLAG_SHADOW_MAP_TEXTURE;
        m_state.m_shadow_map_slot = 7;
        m_state.m_shadow_map_canvas = 0;
    }
}

}  // namespace Eva
}  // namespace XG

namespace XG {
namespace Eva {

EmDrawContextState::EmDrawContextState() throw()
    : m_texture_container(nullptr),
      m_material_container(nullptr),
      m_shadow_map_canvas(0),
      m_shadow_map_slot(7) {
    m_culling_frustum.Setup(0.785398185f, 1.77777779f, 0.1f, 1000.0f);
    m_culling_matrix = EmMathConst::mIdentity;
    m_flags = 0x87;
    m_common_material_index = 4;
    m_material_animation_channel = 0;
}

EmDrawContext::EmDrawContext() throw() {
    m_device = nullptr;
    m_ge_device_context.ResetContextState(0x500, 0x2d0);
    m_state.m_culling_frustum.Setup(0.785398185f, 1.77777779f, 0.1f, 1000.0f);
    m_state.m_culling_matrix = EmMathConst::mIdentity;
    m_context_id = 0;
}

EmDrawContext::~EmDrawContext() {}

namespace {

// GE::SharedCmdUnit::m_unit, deleted through its virtual destructor.
struct OwnedCmdUnit {
    virtual ~OwnedCmdUnit();
};

}  // namespace

// The bodies below are EmGeDeviceContext::Create/Release/CopyContext as LTCG
// inlined them into these callers.
void EmDrawContext::Create(unsigned int id) {
    m_context_id = id;
    EmGeDeviceContext* ge = &m_ge_device_context;
    GE::SharedCmdUnit* unit = reinterpret_cast<GE::SharedCmdUnit*>(ge->m_cmd_unit);
    if (unit->Create() == 0) {
        ge->m_device.Create();
        ge->m_device.m_command_list = unit;
    }
    m_shader_context.m_device = &ge->m_device;
    m_shader_context.m_ge_device_context = ge;
}

void EmDrawContext::Release() {
    EmGeDeviceContext* ge = &m_ge_device_context;
    if (ge->m_device.m_priority) {
        delete ge->m_device.m_priority;
        ge->m_device.m_priority = nullptr;
    }
    GE::SharedCmdUnit* unit = reinterpret_cast<GE::SharedCmdUnit*>(ge->m_cmd_unit);
    if (unit->m_unit) {
        delete reinterpret_cast<OwnedCmdUnit*>(unit->m_unit);
        unit->m_unit = nullptr;
    }
}

void EmDrawContext::SetCommonMaterial(const char* name) {
    // EmCommonMaterial::GetInstance, inlined.
    EmMaterialContainer* container = EmCommonMaterial::s_pMC;
    if (!container) container = EmCommonMaterial::s_pMC = XG_NEW_ALIGNED(16) EmMaterialContainer(nullptr);
    m_state.m_common_material_index = container->GetIndex(name);
}

void EmDrawContext::ApplyCommonMaterial(unsigned int flags) {
    EmMaterialContainer* container = EmCommonMaterial::s_pMC;
    if (!container) container = EmCommonMaterial::s_pMC = XG_NEW_ALIGNED(16) EmMaterialContainer(nullptr);
    EmMaterial* material = container->m_impl->m_materials[m_state.m_common_material_index]->m_material;
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    techniques->m_techniques[material->m_tech_index]->ApplyTechnique(this);
    material->m_driver_chain.Apply(this, flags);
}

void EmDrawContext::CopyContext(const EmDrawContext& src) {
    GE::DeviceBase* device = m_shader_context.m_device;
    EmGeDeviceContext* ge_device_context = m_shader_context.m_ge_device_context;
    m_shader_context = src.m_shader_context;
    m_shader_context.m_device = device;
    m_shader_context.m_ge_device_context = ge_device_context;
    memcpy(&m_ge_device_context, &src.m_ge_device_context, 0x1b8);
    m_state = src.m_state;
}

}  // namespace Eva
}  // namespace XG
