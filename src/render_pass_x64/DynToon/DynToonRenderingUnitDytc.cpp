// XG::DynToon::DynToonRenderingUnitDytc
#include "DynToon/DynToonRenderingUnitDytc.h"
#include "DynToon/DynToonContainer.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"

namespace XG {
namespace DynToon {

using Eva::EmCanvasPortfolio;
using Eva::EmDrawContext;
using Eva::EmGeDeviceContext;
using Eva::EmSamplerMemoryPool;

// GUESS: name. Binds a canvas of the unit as a source texture of the blend.
class CanvasHandleTexSetter : public IDynToonSrcTexSetter {
public:
    CanvasHandleTexSetter(unsigned int canvas, unsigned int sampler) : m_canvas(canvas), m_sampler(sampler) {}

    virtual void SetTexture(EmDrawContext* context, unsigned int slot) const {
        EmCanvasPortfolio::GetInstance()->SetTexture(context, slot, m_canvas);
        EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
        unsigned int sampler = m_sampler;
        samplers->SetSampler(context, (GE::ShaderStage)4, slot, sampler);
    }

private:
    unsigned int m_canvas;    // 0x08
    unsigned int m_sampler;   // 0x0c
};

DynToonRenderingUnitDytc::DynToonRenderingUnitDytc()
    : IDynToonRenderingUnit(TRU_TYPE_DYTC),
      m_main_slot(TEX_SLOT_NONE),
      m_blend_slot(TEX_SLOT_NONE),
      m_blend_ratio(0.0f),
      m_rendered_main_slot(TEX_SLOT_NONE),
      m_rendered_blend_slot(TEX_SLOT_NONE),
      m_rendered_blend_ratio(0.0f),
      m_rendered_color_custom(0),
      m_rendered_method(TRU_COLOR_CUSTOMIZE_METHOD_NONE),
      m_container(nullptr) {}

DynToonRenderingUnitDytc::~DynToonRenderingUnitDytc() { neutralize(); }

void DynToonRenderingUnitDytc::SetMainCluster(int cluster) {
    if (cluster == m_tex_slots[0].cluster) {
        m_main_slot = 0;
    } else if (cluster == m_tex_slots[1].cluster) {
        m_main_slot = 1;
    } else {
        m_main_slot = m_blend_slot == 0;
        setBaseTexSlotCluster(m_main_slot, cluster);
    }
    SetBlendRatio(0.0f);
}

void DynToonRenderingUnitDytc::SetBlendCluster(int cluster) {
    if (cluster == m_tex_slots[0].cluster) {
        m_blend_slot = 0;
    } else if (cluster == m_tex_slots[1].cluster) {
        m_blend_slot = 1;
    } else {
        m_blend_slot = m_main_slot == 0;
        setBaseTexSlotCluster(m_blend_slot, cluster);
    }
}

int DynToonRenderingUnitDytc::GetClusterNum() const {
    if (m_container) return m_container->GetDynToonClusterNum();
    return 0;
}

int DynToonRenderingUnitDytc::IsExsistCluster(int cluster) const {
    if (m_container && cluster < GetClusterNum() && m_container->GetToonCluster(cluster)) return 1;
    return 0;
}

void DynToonRenderingUnitDytc::SetTexture(EmDrawContext* context, unsigned int slot) const {
    unsigned int canvas = m_tex_slots[getRenderedSlot()].canvas;
    if (canvas == 0xffffffff) return;
    EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (samplers) samplers->SetSampler(context, (GE::ShaderStage)4, slot, m_sampler_handle);
    EmCanvasPortfolio::GetInstance()->SetTexture(context, slot, canvas);
}

unsigned int DynToonRenderingUnitDytc::GetTexture() { return m_tex_slots[getRenderedSlot()].canvas; }

void DynToonRenderingUnitDytc::SetShaderParameter(EmDrawContext* context, unsigned int slot) const {
    float params[5][4] = {
        {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
    };
    context->GetGDC()->SetPixelShaderConstantF(0x65, params[0], 5);
}

void DynToonRenderingUnitDytc::initialize() {
    m_main_slot = TEX_SLOT_NONE;
    m_blend_ratio = 0.0f;
    for (int i = 0; i < NUM_TEX_SLOTS; ++i) {
        registerCanvasToUnit(DynToonRendererInterface::GetInstancePtr()->AllocToonCanvas());
    }
    setupColorCustomize();
    static const TexSlotType kTexSlotTypes[NUM_TEX_SLOTS] = {
        TEX_SLOT_TYPE_BASE, TEX_SLOT_TYPE_BASE, TEX_SLOT_TYPE_BLEND,
    };
    for (int i = 0; i < NUM_TEX_SLOTS; ++i) {
        initializeTexSlot(i, kTexSlotTypes[i]);
    }
    setBaseTexSlotCluster(0, 0);
    setBaseTexSlotCluster(1, 0);
    m_prepared = 1;
}

void DynToonRenderingUnitDytc::neutralize() {
    m_prepared = 0;
    m_container = nullptr;
    for (int i = 0; i < NUM_TEX_SLOTS; ++i) {
        finalizeTexSlot(i);
    }
    shutdownColorCustomize();
    unregisterAllCanvasFromUnit(1);
}

void DynToonRenderingUnitDytc::draw() {
    for (int i = 0; i < NUM_TEX_SLOTS; ++i) {
        if (needsRerendering(i) && m_tex_slots[i].type == TEX_SLOT_TYPE_BASE && drawTexSlot(i)) {
            invalidateTexSlotRendered(TEX_SLOT_BLEND);
        }
    }
    // getRenderedSlot() spelled out: the original inlines it here while every
    // other caller (and needsBlending) calls it.
    int rendered_slot;
    if (needsColorCustom()) {
        rendered_slot = TEX_SLOT_BLEND;
    } else if (m_blend_ratio <= 0.0f) {
        rendered_slot = m_main_slot;
    } else if (m_blend_ratio >= 1.0f) {
        rendered_slot = m_blend_slot;
    } else {
        rendered_slot = TEX_SLOT_BLEND;
    }
    if (rendered_slot == TEX_SLOT_BLEND) {
        if (needsRerenderingBlend(TEX_SLOT_BLEND, m_main_slot, m_blend_slot)) {
            drawTexSlotBlend(TEX_SLOT_BLEND, m_main_slot, m_blend_slot);
        }
    }
}

void DynToonRenderingUnitDytc::invalidateRendered() {
    for (int i = 0; i < NUM_TEX_SLOTS; ++i) {
        invalidateTexSlotRendered(i);
    }
}

int DynToonRenderingUnitDytc::assignCanvasToSlot(TexSlotState& slot) {
    if (slot.canvas != 0xffffffff) return 0;
    unsigned int canvas = m_free_canvases.front();
    m_assigned_canvases.insert(canvas);
    m_free_canvases.pop();
    slot.canvas = canvas;
    return 1;
}

void DynToonRenderingUnitDytc::resignCanvasFromSlot(TexSlotState& slot) {
    if (slot.canvas == 0xffffffff) return;
    if (m_assigned_canvases.find(slot.canvas) != m_assigned_canvases.end()) {
        m_free_canvases.push(slot.canvas);
        m_assigned_canvases.erase(slot.canvas);
    }
    slot.canvas = 0xffffffff;
}

int DynToonRenderingUnitDytc::needsRerenderingBlend(int dst, int src0, int src1) {
    if (m_rendered_blend_ratio != m_blend_ratio || m_rendered_main_slot != src0 || m_rendered_blend_slot != src1) return 1;
    if (m_rendered_color_custom != needsColorCustom()) return 1;
    if (m_rendered_method != GetColorCustomizeMethod()) return 1;
    if (needsColorCustom() && !isCustomColorUpToDate()) return 1;
    return needsRerendering(dst);
}

int DynToonRenderingUnitDytc::drawTexSlotBlend(int dst, int src0, int src1) {
    TexSlotState& slot = m_tex_slots[dst];
    TexSlotState& src0_slot = m_tex_slots[src0];
    TexSlotState& src1_slot = m_tex_slots[src1];
    int color_custom = needsColorCustom();
    if (!isDrawable(slot)) return 0;
    TRUColorCustomizeMethod method = GetColorCustomizeMethod();
    CanvasHandleTexSetter src0_setter(src0_slot.canvas, m_src_sampler_handle);
    CanvasHandleTexSetter src1_setter(src1_slot.canvas, m_src_sampler_handle);
    if (color_custom) {
        if (m_blend_ratio > 0.0f) {
            DrawToonClusterCustomColor(slot.canvas, &getCustomColorDynToonCluster(), getBlockCustomColorEnableList(),
                                       method, src0_setter, src1_setter, m_blend_ratio);
        } else {
            DrawToonClusterCustomColor(slot.canvas, &getCustomColorDynToonCluster(), getBlockCustomColorEnableList(),
                                       GetColorCustomizeMethod(), src0_setter);
        }
        markCustomColorUpToDate();
    } else {
        DrawToonTextureBlend(slot.canvas, src0_setter, src1_setter, m_blend_ratio);
    }
    m_rendered_main_slot = src0;
    m_rendered_blend_slot = src1;
    m_rendered_blend_ratio = m_blend_ratio;
    m_rendered_color_custom = color_custom;
    m_rendered_method = method;
    slot.rendered = 1;
    return 1;
}

}  // namespace DynToon
}  // namespace XG
