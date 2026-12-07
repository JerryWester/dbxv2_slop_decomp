#pragma once
// XG::DynToon::DynToonRenderingUnitDytc: the rendering unit that draws the
// toon clusters of a DynToonContainer into canvases. Slots 0 and 1 hold the
// main and the blend cluster; slot 2 is their blend (or the custom colour
// version of the main cluster).
#include <queue>
#include <set>
#include "DynToon/DynToonRUController.h"
#include "DynToon/DynToonRendererInterface.h"

namespace XG {
namespace DynToon {

class RENDERPASS_API DynToonRenderingUnitDytc : public IDynToonRenderingUnit, public TRUColorCustomizer {
public:
    DynToonRenderingUnitDytc();
    virtual ~DynToonRenderingUnitDytc();

    virtual void vf03() {}
    virtual void SetMainCluster(int cluster);
    virtual void SetBlendCluster(int cluster);
    virtual void SetBlendRatio(float ratio) { m_blend_ratio = ratio; }
    virtual int GetClusterNum() const;
    virtual int IsExsistCluster(int cluster) const;
    virtual int GetMainCluster() { return m_tex_slots[m_main_slot].cluster; }
    virtual int GetBlendCluster() { return m_tex_slots[m_blend_slot].cluster; }
    virtual float GetBlendRatio() const { return m_blend_ratio; }
    virtual void SetTexture(Eva::EmDrawContext* context) const { SetTexture(context, 4); }
    virtual void SetTexture(Eva::EmDrawContext* context, unsigned int slot) const;
    virtual unsigned int GetTexture();
    virtual void SetShaderParameter(Eva::EmDrawContext* context, unsigned int slot) const;

    const DynToonContainer* GetToonContainer() const { return m_container; }

    // GUESS: a new virtual of this class (slot 22); folded with every
    // `return 0`.
    virtual int GetBlockNum() const { return 0; }

    // The overrides of the protected interface are public here.
    virtual void initialize();
    virtual void neutralize();
    virtual void draw();
    virtual void invalidateRendered();
    virtual void setUnchangeSamplerStateOption(int option) {}
    virtual void setSamplerHandle(unsigned int a, unsigned int b) {
        m_sampler_handle = a;
        m_src_sampler_handle = b;
    }

protected:
    // GUESS: enumerator names.
    enum TexSlotType {
        TEX_SLOT_TYPE_BASE,    // draws a cluster of the container
        TEX_SLOT_TYPE_BLEND,   // blends the base slots
    };
    enum {
        TEX_SLOT_BLEND = 2,
        NUM_TEX_SLOTS = 3,
        TEX_SLOT_NONE = 4,
    };

    struct TexSlotState {
        TexSlotState() : type(TEX_SLOT_TYPE_BASE), rendered(0), cluster(-1), canvas(0xffffffff) {}

        TexSlotType type;       // 0x00
        int rendered;           // 0x04
        int cluster;            // 0x08
        unsigned int canvas;    // 0x0c
    };


    void registerCanvasToUnit(unsigned int canvas) { m_free_canvases.push(canvas); }
    void unregisterAllCanvasFromUnit(int free_canvas) {
        if (free_canvas) {
            while (m_free_canvases.size() > 0) {
                DynToonRendererInterface::GetInstancePtr()->FreeToonCanvas(m_free_canvases.front());
                m_free_canvases.pop();
            }
        } else {
            std::queue<unsigned int> empty;
            m_free_canvases.swap(empty);
        }
    }
    int assignCanvasToSlot(TexSlotState& slot);
    void resignCanvasFromSlot(TexSlotState& slot);

    void initializeTexSlot(int index, TexSlotType type) {
        TexSlotState& slot = m_tex_slots[index];
        slot = TexSlotState();
        slot.type = type;
        assignCanvasToSlot(slot);
    }
    void finalizeTexSlot(int index) {
        TexSlotState& slot = m_tex_slots[index];
        resignCanvasFromSlot(slot);
        slot = TexSlotState();
    }
    void setBaseTexSlotCluster(int index, int cluster) {
        TexSlotState& slot = m_tex_slots[index];
        slot.rendered = 0;
        slot.cluster = slot.type == TEX_SLOT_TYPE_BASE ? cluster : -1;
    }
    void invalidateTexSlotRendered(int index) { m_tex_slots[index].rendered = 0; }
    int isDrawable(TexSlotState& slot) {
        if (slot.type == TEX_SLOT_TYPE_BASE && slot.cluster < 0) return 0;
        if (slot.canvas == 0xffffffff) return 0;
        return 1;
    }
    int needsRerendering(int index) { return m_tex_slots[index].rendered == 0; }
    int needsColorCustom() const { return GetColorCustomizeEnable() && isColorCustomizeAvailable(); }
    int getRenderedSlot() const {
        if (needsColorCustom()) return TEX_SLOT_BLEND;
        if (m_blend_ratio <= 0.0f) return m_main_slot;
        if (m_blend_ratio >= 1.0f) return m_blend_slot;
        return TEX_SLOT_BLEND;
    }
    int needsBlending() const { return getRenderedSlot() == TEX_SLOT_BLEND; }
    int needsRerenderingBlend(int dst, int src0, int src1);
    int drawTexSlot(int index) {
        TexSlotState& slot = m_tex_slots[index];
        if (!isDrawable(slot)) return 0;
        DrawToonCluster(slot.canvas, m_container->GetToonCluster(slot.cluster));
        slot.rendered = 1;
        return 1;
    }
    int drawTexSlotBlend(int dst, int src0, int src1);

    int m_main_slot;                            // 0x40
    int m_blend_slot;                           // 0x44
    float m_blend_ratio;                        // 0x48
    // What slot 2 was last drawn with.
    int m_rendered_main_slot;                   // 0x4c
    int m_rendered_blend_slot;                  // 0x50
    float m_rendered_blend_ratio;               // 0x54
    int m_rendered_color_custom;                // 0x58
    TRUColorCustomizeMethod m_rendered_method;  // 0x5c
    std::queue<unsigned int> m_free_canvases;    // 0x60 canvases not assigned to a slot
    std::set<unsigned int> m_assigned_canvases; // 0x88
    TexSlotState m_tex_slots[NUM_TEX_SLOTS];    // 0x98
    DynToonContainer* m_container;              // 0xc8

    friend class DynToonRUController;
};

}  // namespace DynToon
}  // namespace XG
