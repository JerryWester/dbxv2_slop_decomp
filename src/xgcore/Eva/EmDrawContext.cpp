#include "Eva/EmDrawContext.h"

namespace XG {
namespace Eva {

EmShaderContext* EmDrawContext::GetShaderContext() { return &m_shader_context; }
const EmShaderContext* EmDrawContext::GetShaderContext() const { return &m_shader_context; }
EmGeDeviceContext* EmDrawContext::GetGeDeviceContext() { return &m_ge_device_context; }
const EmGeDeviceContext* EmDrawContext::GetGeDeviceContext() const { return &m_ge_device_context; }
const GE::DeviceWin32Dx11* EmDrawContext::GetGeDevice() const {
    return reinterpret_cast<const GE::DeviceWin32Dx11*>(m_ge_device);
}
const GE::CmdUnit* EmDrawContext::GetCommandUnit() const { return reinterpret_cast<const GE::CmdUnit*>(m_cmd_unit); }
unsigned int EmDrawContext::GetContextId() const { return m_context_id; }

void EmDrawContext::SetD3DDevice(ID3D11Device* device, ID3D11DeviceContext* device_context) {
    m_device = device;
    m_device_context = device_context;
}

void EmDrawContext::ResetContext(unsigned int a, unsigned int b) {
    m_shader_context.ResetContext(a, b);
    m_ge_device_context.ResetContextStateCommand();
}

void EmDrawContext::SetCommonMaterial(int index) { m_common_material_index = index; }
int EmDrawContext::GetCommonMaterialIndex() { return m_common_material_index; }

EmTextureContainer* EmDrawContext::GetTextureContainer() { return m_texture_container; }
void EmDrawContext::SetTextureContainer(EmTextureContainer* container) { m_texture_container = container; }
EmMaterialContainer* EmDrawContext::GetMaterialContainer() { return m_material_container; }
void EmDrawContext::SetMaterialContainer(EmMaterialContainer* container) { m_material_container = container; }
unsigned int EmDrawContext::GetMaterialAnimationChannelFlag() const { return m_material_animation_channel; }
void EmDrawContext::SetMaterialAnimationChannelFlag(unsigned int flag) { m_material_animation_channel = flag; }

unsigned int EmDrawContext::GetDrawContextFlag() const { return m_flags; }
void EmDrawContext::SetDrawContextFlag(unsigned int flag) { m_flags = flag; }
void EmDrawContext::SetDrawContextFlagOn(unsigned int flag) { m_flags |= flag; }
void EmDrawContext::SetDrawContextFlagOff(unsigned int flag) { m_flags &= ~flag; }
int EmDrawContext::IsDrawContextFlag(unsigned int flag) const { return (m_flags & flag) == flag; }

#define FLAG_ACCESSORS(Name, FLAG, SHIFT)                                 \
    int EmDrawContext::Get##Name##Enable() const { return (m_flags >> SHIFT) & 1; } \
    void EmDrawContext::Set##Name##Enable(int enable) {                  \
        if (enable)                                                       \
            m_flags |= FLAG;                                              \
        else                                                              \
            m_flags &= ~FLAG;                                             \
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
    int enable = (m_flags >> 3) & 1;
    if (enable) {
        if (frustum) *frustum = m_culling_frustum;
        if (matrix) *matrix = m_culling_matrix;
    }
    return enable;
}

void EmDrawContext::SetFrustumCullingEnable(int enable, const EmFrustum* frustum, const EmMatrix* matrix) {
    if (enable) {
        m_flags |= FLAG_FRUSTUM_CULLING;
        if (frustum) m_culling_frustum = *frustum;
        if (matrix) m_culling_matrix = *matrix;
    } else {
        m_flags &= ~FLAG_FRUSTUM_CULLING;
    }
}

int EmDrawContext::GetShadowMapTextureEnable() const { return (m_flags >> 9) & 1; }

void EmDrawContext::SetShadowMapTextureEnable(int enable, unsigned int slot, unsigned int canvas) {
    if (enable) {
        m_flags |= FLAG_SHADOW_MAP_TEXTURE;
        m_shadow_map_slot = slot;
        m_shadow_map_canvas = canvas;
    } else {
        m_flags &= ~FLAG_SHADOW_MAP_TEXTURE;
        m_shadow_map_slot = 7;
        m_shadow_map_canvas = 0;
    }
}

}  // namespace Eva
}  // namespace XG
