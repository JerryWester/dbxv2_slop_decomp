#pragma once
// XG::DynToon::DynToonRendererInterface: owns the pools of toon rendering
// units (one per TRU type), custom colours, toon canvases and the two
// samplers the units draw with, and runs the units in the "DynToon Render"
// task of the render pass.
#include <bitset>
#include <queue>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>
#include "XG/Api.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "DynToon/DynToonCustomColor.h"
#include "DynToon/DynToonRUController.h"
#include "DynToon/DynToonRenderingUnitDytc.h"
#include "DynToon/DynToonRenderingUnitEmtc.h"
#include "DynToon/DynToonRenderingUnitEmtcSimplified.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmSampler.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Eva { class EmTask; }
namespace DynToon {

class RENDERPASS_API DynToonRendererInterface : public Singleton<DynToonRendererInterface> {
public:
    static const int TRU_POOL_SIZE = 0x400;
    static const int CUSTOM_COLOR_POOL_SIZE = 0x800;
    static const int DYN_TOON_SAMPLER_POOL_SIZE = 8;

    // GUESS: field names. Copied whole by Initialize.
    struct InitConfig {
        InitConfig() : unk00(0), unchange_sampler_state_option(0) {}
        int unk00;
        int unchange_sampler_state_option;  // 0x04 passed to every rendering unit
    };

    DynToonRendererInterface();
    virtual ~DynToonRendererInterface();

    void Initialize(const InitConfig& config);
    void Finalize();
    int IsInitialized() const { return m_initialized; }
    void OnLostDevice();
    void OnResetDevice();

    void MakeDynToonCanvasDesc(int first, int last, std::vector<std::pair<int, Eva::EmCanvasDesc> >& descs);
    void MakeDynToonRenderPassTaskState(int update_arg, int render_arg, int unused,
                                        RenderPass::SubScenePriority priority,
                                        RenderPass::SubScenePriority unused_priority);
    void ExecuteDirectDynToonRenderPassUpdate();
    void ExecuteDirectDynToonRenderPassRender();
    void RequestRerenderDynToon();

    void RegisterCanvas(unsigned int canvas);
    void UnregisterAllCanvas();
    unsigned int AllocToonCanvas();
    void FreeToonCanvas(unsigned int canvas);
    void FreeUsedCanvases();

    IDynToonRenderingUnit* AllocTRU(TRUType type);
    void FreeTRU(IDynToonRenderingUnit* tru);
    void FreeAllTRU();
    int PrepareToonRenderingUnit(DynToonRUController* controller, DynToonContainer* container);
    int PrepareToonRenderingUnit(DynToonRUController* controller, Eva::EmTextureContainer* container, int simplified);

    DynToonCustomColor* AllocCustomColor();
    void FreeCustomColor(DynToonCustomColor* custom_color);
    void FreeAllCustomColor();

protected:
    static void taskProcRender(Eva::EmTask& task);
    void render();
    void setForceRerender();

    IDynToonRenderingUnit* getTRU(TRUType type, int index) {
        IDynToonRenderingUnit* tru = nullptr;
        switch (type) {
        case TRU_TYPE_DYTC:
            tru = &m_tru_dytc[index];
            break;
        case TRU_TYPE_EMTC:
            tru = &m_tru_emtc[index];
            break;
        case TRU_TYPE_EMTC_SIMPLIFIED:
            tru = &m_tru_emtc_simplified[index];
            break;
        }
        return tru;
    }

    void setupCustomColorManagement() {
        m_custom_color_used.reset();
        for (int i = 0; i < CUSTOM_COLOR_POOL_SIZE; ++i) m_custom_colors[i].setup();
    }
    void shutdownCustomColorManagement() {
        m_custom_color_used.reset();
        for (int i = 0; i < CUSTOM_COLOR_POOL_SIZE; ++i) m_custom_colors[i].clear();
    }

    void initializeSampler();
    void finalizeSampler() {
        Eva::EmSamplerMemoryPool* samplers = Eva::EmSamplerMemoryPool::GetInstance();
        if (samplers) {
            for (int i = 0; i < DYN_TOON_SAMPLER_POOL_SIZE; ++i) samplers->SafeRemove(m_samplers[i]);
        }
    }

    Monitor m_monitor;                                                          // 0x08
    int m_initialized;                                                          // 0x30
    InitConfig m_config;                                                        // 0x34
    int m_rerender_request;                                                     // 0x3c
    std::queue<unsigned int> m_free_canvases;                                   // 0x40
    std::set<unsigned int> m_used_canvases;                                     // 0x68
    std::bitset<CUSTOM_COLOR_POOL_SIZE> m_custom_color_used;                    // 0x78
    DynToonCustomColor m_custom_colors[CUSTOM_COLOR_POOL_SIZE];                 // 0x178
    std::bitset<TRU_POOL_SIZE> m_tru_used[3];                                   // 0x188178 one per TRU type
    std::unordered_map<IDynToonRenderingUnit*, int> m_tru_index[3];             // 0x1882f8 unit -> pool index
    DynToonRenderingUnitDytc m_tru_dytc[TRU_POOL_SIZE];                         // 0x1883b8
    DynToonRenderingUnitEmtc m_tru_emtc[TRU_POOL_SIZE];                         // 0x1bc3b8
    DynToonRenderingUnitEmtcSimplified m_tru_emtc_simplified[TRU_POOL_SIZE];    // 0x1d83b8
    unsigned int m_samplers[DYN_TOON_SAMPLER_POOL_SIZE];                        // 0x1ee3b8
    int m_device_reset;                                                         // 0x1ee3d8 set by OnResetDevice

private:
    // Not copyable: the DLL exports no copy members.
    DynToonRendererInterface(const DynToonRendererInterface&);
    DynToonRendererInterface& operator=(const DynToonRendererInterface&);
};

// Inline members of the rendering units that need the complete renderer.
inline void DynToonRenderingUnitDytc::unregisterAllCanvasFromUnit(int free_canvas) {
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
inline void DynToonRenderingUnitEmtc::setupBlendCanvas() {
    m_blend_canvas = DynToonRendererInterface::GetInstancePtr()->AllocToonCanvas();
}
inline void DynToonRenderingUnitEmtc::shutdownBlendCanvas() {
    DynToonRendererInterface::GetInstancePtr()->FreeToonCanvas(m_blend_canvas);
}

}  // namespace DynToon
}  // namespace XG
