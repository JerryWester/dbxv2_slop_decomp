// XG::DynToon::DynToonRenderingUnitEmtc
#include "DynToon/DynToonRenderingUnitEmtc.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"

namespace XG {
namespace DynToon {

using Eva::EmCanvasPortfolio;
using Eva::EmDrawContext;
using Eva::EmSamplerMemoryPool;
using Eva::EmTextureContainer;

// GUESS: name. Binds a texture of the container as a source texture of the
// blend.
class EmtcTexSetter : public IDynToonSrcTexSetter {
public:
    EmtcTexSetter(const EmTextureContainer* container, int id, unsigned int sampler)
        : m_container(container), m_id(id), m_sampler(sampler) {}

    virtual void SetTexture(EmDrawContext* context, unsigned int slot) const {
        m_container->SetTexture(context, slot, m_id);
        EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
        unsigned int sampler = m_sampler;
        samplers->SetSampler(context, (GE::ShaderStage)4, slot, sampler);
    }

private:
    const EmTextureContainer* m_container;  // 0x08
    int m_id;                               // 0x10
    unsigned int m_sampler;                 // 0x14
};

DynToonRenderingUnitEmtc::DynToonRenderingUnitEmtc()
    : IDynToonRenderingUnit(TRU_TYPE_EMTC),
      m_main_cluster(-1),
      m_blend_cluster(-1),
      m_blend_ratio(0.0f),
      m_rendered_main_id(-1),
      m_rendered_blend_id(-1),
      m_rendered_blend_ratio(0.0f),
      m_rendered_color_custom(0),
      m_rendered_method(TRU_COLOR_CUSTOMIZE_METHOD_NONE),
      m_blend_canvas(0xffffffff),
      m_rendered(0),
      m_container(nullptr) {}

// NOTE: checks the main cluster, not `cluster` (as the original does).
int DynToonRenderingUnitEmtc::IsExsistCluster(int cluster) const {
    if (m_container && cluster < GetClusterNum() && getTextureId(m_main_cluster) >= 0) return 1;
    return 0;
}

void DynToonRenderingUnitEmtc::SetTexture(EmDrawContext* context, unsigned int slot) const {
    TexSourceType type = getTexSourceType();
    if (type == TEX_SOURCE_BLENDED) {
        unsigned int canvas = m_blend_canvas;
        if (canvas == 0xffffffff) return;
        EmCanvasPortfolio::GetInstance()->SetTexture(context, slot, canvas);
    } else {
        int id = getTextureId(type == TEX_SOURCE_MAIN ? m_main_cluster : m_blend_cluster);
        if (!m_container || id < 0) return;
        m_container->SetTexture(context, slot, id);
    }
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) samplers->SetSampler(context, (GE::ShaderStage)4, slot, m_sampler_handle);
}

void DynToonRenderingUnitEmtc::SetShaderParameter(EmDrawContext* context, unsigned int slot) const {
    float params[5][4] = {
        {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
    };
    context->GetGDC()->SetPixelShaderConstantF(0x65, params[0], 5);
}

void DynToonRenderingUnitEmtc::initialize() {
    m_blend_ratio = 0.0f;
    setupBlendCanvas();
    setupColorCustomize();
    m_prepared = 1;
}

void DynToonRenderingUnitEmtc::draw() {
    if (needsBlending() && needsRerenderingBlend()) drawTexBlend();
}

int DynToonRenderingUnitEmtc::isBlendDrawable() {
    if (getTextureId(m_main_cluster) < 0) return 0;
    if (getTextureId(m_blend_cluster) < 0 && m_blend_ratio > 0.0f) return 0;
    if (m_blend_canvas == 0xffffffff) return 0;
    return 1;
}

int DynToonRenderingUnitEmtc::needsRerenderingBlend() {
    if (m_rendered_blend_ratio != m_blend_ratio || m_rendered_main_id != getTextureId(m_main_cluster) ||
        m_rendered_blend_id != getTextureId(m_blend_cluster))
        return 1;
    if (m_rendered_color_custom != needsColorCustom()) return 1;
    if (m_rendered_method != GetColorCustomizeMethod()) return 1;
    if (needsColorCustom() && !isCustomColorUpToDate()) return 1;
    if (!m_rendered) return 1;
    return 0;
}

int DynToonRenderingUnitEmtc::drawTexBlend() {
    int color_custom = needsColorCustom();
    if (!isBlendDrawable()) return 0;
    TRUColorCustomizeMethod method = GetColorCustomizeMethod();
    EmtcTexSetter src0_setter(m_container, getTextureId(m_main_cluster), m_src_sampler_handle);
    EmtcTexSetter src1_setter(m_container, getTextureId(m_blend_cluster), m_src_sampler_handle);
    if (color_custom) {
        if (m_blend_ratio > 0.0f) {
            DrawToonClusterCustomColor(m_blend_canvas, &getCustomColorDynToonCluster(), getBlockCustomColorEnableList(),
                                       method, src0_setter, src1_setter, m_blend_ratio);
        } else {
            DrawToonClusterCustomColor(m_blend_canvas, &getCustomColorDynToonCluster(), getBlockCustomColorEnableList(),
                                       GetColorCustomizeMethod(), src0_setter);
        }
        markCustomColorUpToDate();
    } else {
        DrawToonTextureBlend(m_blend_canvas, src0_setter, src1_setter, m_blend_ratio);
    }
    m_rendered_main_id = getTextureId(m_main_cluster);
    m_rendered_blend_id = getTextureId(m_blend_cluster);
    m_rendered_blend_ratio = m_blend_ratio;
    m_rendered_color_custom = color_custom;
    m_rendered_method = method;
    m_rendered = 1;
    return 1;
}

}  // namespace DynToon
}  // namespace XG
