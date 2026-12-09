// XG::DynToon::DynToonRendererInterface and DynToonCustomColor
#include "DynToon/DynToonRendererInterface.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmTask.h"
#include "GE/Resource.h"

namespace XG {
namespace DynToon {

using Eva::EmColor32;
using Eva::EmSamplerMemoryPool;

const int DynToonRendererInterface::TRU_POOL_SIZE;
const int DynToonRendererInterface::CUSTOM_COLOR_POOL_SIZE;
const int DynToonRendererInterface::DYN_TOON_SAMPLER_POOL_SIZE;

// ---------------------------------------------------------------------------
// DynToonCustomColor

DynToonCustomColor::DynToonCustomColor() : m_valid(0), m_modified(1) {}

int DynToonCustomColor::GetColor(EmColor32& color, unsigned int block, DynToonBlock::ToonLineIdx line) const {
    if (m_valid && block < DynToonCluster::NUM_OF_TOON_BLOCKS) {
        DynToonTone tone;
        tone.color.value = TOON_CUSTOM_DEFAULT_COLOR;
        m_cluster.m_blocks[block].m_lines[line].GetNthTone(tone, 0);
        color = tone.color;
        return 1;
    }
    return 0;
}

int DynToonCustomColor::GetColor(unsigned int* colors, int num, unsigned int block) const {
    if (m_valid && block < DynToonCluster::NUM_OF_TOON_BLOCKS) {
        const DynToonBlock& b = m_cluster.m_blocks[block];
        for (int i = 0; i < DynToonBlock::NUM_OF_TOON_LINES && i < num; ++i) {
            DynToonTone tone;
            tone.color.value = TOON_CUSTOM_DEFAULT_COLOR;
            b.m_lines[i].GetNthTone(tone, 0);
            colors[i] = tone.color.value;
        }
        return 1;
    }
    return 0;
}

int DynToonCustomColor::SetColor(unsigned int block, const unsigned int* colors, int num) {
    if (m_valid && block < DynToonCluster::NUM_OF_TOON_BLOCKS) {
        DynToonBlock& b = m_cluster.m_blocks[block];
        for (int i = 0; i < DynToonBlock::NUM_OF_TOON_LINES && i < num; ++i) {
            DynToonTone tone;
            tone.start = 0.0f;
            tone.end = 1.0f;
            tone.color.value = colors[i];
            b.m_lines[i].UpdateNthTone(0, tone);
        }
        m_modified = 1;
        return 1;
    }
    return 0;
}

int DynToonCustomColor::SetColor(unsigned int block, DynToonBlock::ToonLineIdx line, EmColor32 color) {
    if (m_valid && block < DynToonCluster::NUM_OF_TOON_BLOCKS) {
        DynToonTone tone;
        tone.start = 0.0f;
        tone.end = 1.0f;
        tone.color = color;
        m_cluster.m_blocks[block].m_lines[line].UpdateNthTone(0, tone);
        m_modified = 1;
        return 1;
    }
    return 0;
}

int DynToonCustomColor::SetEnable(unsigned int block, int enable) {
    if (m_valid && block < DynToonCluster::NUM_OF_TOON_BLOCKS) {
        m_enables.set(block, enable != 0);
        m_modified = 1;
        return 1;
    }
    return 0;
}

int DynToonCustomColor::IsEnabled(unsigned int block) const {
    if (m_valid && block < DynToonCluster::NUM_OF_TOON_BLOCKS) return m_enables.test(block);
    return 0;
}

int DynToonCustomColor::IsUpToDate() const { return m_modified == 0; }

void DynToonCustomColor::MarkUpToDate() { m_modified = 0; }

void DynToonCustomColor::Reset() { reset(); }

void DynToonCustomColor::setup() {
    m_enables.reset();
    for (unsigned int i = 0; i < DynToonCluster::NUM_OF_TOON_BLOCKS; ++i) {
        for (int j = 0; j < DynToonBlock::NUM_OF_TOON_LINES; ++j) {
            DynToonLine& line = m_cluster.m_blocks[i].m_lines[j];
            line.DeleteAllTones(1);
            DynToonTone tone;
            tone.start = 0.0f;
            tone.end = 1.0f;
            tone.color.value = TOON_CUSTOM_DEFAULT_COLOR;
            line.CreateAddTone(tone);
        }
    }
    m_cluster.Regulate(nullptr);
    m_valid = 1;
    m_modified = 1;
}

void DynToonCustomColor::clear() {
    m_enables.reset();
    for (unsigned int i = 0; i < DynToonCluster::NUM_OF_TOON_BLOCKS; ++i) {
        for (int j = 0; j < DynToonBlock::NUM_OF_TOON_LINES; ++j) {
            m_cluster.m_blocks[i].m_lines[j].DeleteAllTones(0);
        }
    }
    m_valid = 0;
    m_modified = 1;
}

void DynToonCustomColor::reset() {
    m_enables.reset();
    for (unsigned int i = 0; i < DynToonCluster::NUM_OF_TOON_BLOCKS; ++i) {
        for (int j = 0; j < DynToonBlock::NUM_OF_TOON_LINES; ++j) {
            DynToonLine& line = m_cluster.m_blocks[i].m_lines[j];
            for (int k = 0; k < line.GetNumberOfTones(); ++k) {
                DynToonTone tone;
                tone.start = 0.0f;
                tone.end = 1.0f;
                tone.color.value = TOON_CUSTOM_DEFAULT_COLOR;
                line.UpdateNthTone(k, tone);
            }
        }
    }
    m_cluster.Regulate(nullptr);
    m_modified = 1;
}

// ---------------------------------------------------------------------------
// Samplers

// GUESS: names. The two samplers the rendering units use.
struct DynToonSamplerDesc {
    int type;
    unsigned int address_u;
    unsigned int address_v;
    unsigned int filter_min;
    unsigned int filter_mag;
    unsigned int filter_mip;
};

DynToonSamplerDesc s_dyn_toon_sampler_descs[] = {
    {0, 3, 3, 2, 2, 0},
    {1, 3, 3, 1, 1, 2},
};

unsigned int CreateDynToonSampler(const int& type) {
    EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
    if (!samplers) return 0xffffffff;
    const DynToonSamplerDesc& src = s_dyn_toon_sampler_descs[type];
    GE::SamplerCreationDesc desc;
    desc.address_u = src.address_u;
    desc.address_v = src.address_v;
    desc.filter_min = src.filter_min;
    desc.filter_mag = src.filter_mag;
    desc.filter_mip = src.filter_mip;
    return samplers->CreateAddSampler(desc);
}

// ---------------------------------------------------------------------------
// DynToonRendererInterface

DynToonRendererInterface::DynToonRendererInterface()
    : m_monitor(0), m_initialized(0), m_config(), m_rerender_request(0), m_device_reset(0) {
    for (int type = 0; type < 3; ++type) {
        for (int i = 0; i < TRU_POOL_SIZE; ++i) getTRU((TRUType)type, i)->neutralize();
    }
    for (int i = 0; i < DYN_TOON_SAMPLER_POOL_SIZE; ++i) m_samplers[i] = 0xffffffff;
}

DynToonRendererInterface::~DynToonRendererInterface() { Finalize(); }

void DynToonRendererInterface::Initialize(const InitConfig& config) {
    m_config = config;
    m_device_reset = 0;
    setupCustomColorManagement();
    initializeSampler();
    m_initialized = 1;
}

void DynToonRendererInterface::Finalize() {
    m_initialized = 0;
    FreeAllCustomColor();
    shutdownCustomColorManagement();
    finalizeSampler();
    m_device_reset = 0;
    FreeAllTRU();
}

void DynToonRendererInterface::OnResetDevice() { m_device_reset = 1; }

void DynToonRendererInterface::MakeDynToonCanvasDesc(int first, int last,
                                                     std::vector<std::pair<int, Eva::EmCanvasDesc> >& descs) {
    int num = last - first + 1;
    for (int i = 0; i < num; ++i) {
        Eva::EmCanvasDesc desc;
        desc.sample_type = (Eva::EmMultiSampleType)0;
        desc.sample_quality = 0;
        desc.usage = (Eva::EmCanvasUsageId)0;
        desc.format = (Eva::EmCanvasFormatId)0;
        desc.size_mode = 0;
        desc.width = 0x80;
        desc.height = 0x20;
        descs.push_back(std::make_pair(first + i, desc));
    }
}

// GUESS: name. The update task of the dyn toon pass does nothing.
static void taskProcUpdate(Eva::EmTask& task) {}

void DynToonRendererInterface::MakeDynToonRenderPassTaskState(int update_arg, int render_arg, int unused,
                                                              RenderPass::SubScenePriority priority,
                                                              RenderPass::SubScenePriority unused_priority) {
    RenderPass::State* state = RenderPass::GetNextTaskState();
    state->m_task.func = taskProcUpdate;
    state->m_task.name = "DynToon Update";
    state->m_task.arg = update_arg;
    state = RenderPass::GetNextTaskState();
    state->m_task.func = taskProcRender;
    state->m_task.name = "DynToon Render";
    state->m_task.priority = priority;
    state->m_task.arg = render_arg;
    state->m_task.unk18 = 0;
}

void DynToonRendererInterface::ExecuteDirectDynToonRenderPassRender() { render(); }

void DynToonRendererInterface::RequestRerenderDynToon() {
    if (m_initialized) m_rerender_request = 1;
}

void DynToonRendererInterface::RegisterCanvas(unsigned int canvas) {
    MonitorLock lock(m_monitor);
    m_free_canvases.push(canvas);
}

template<class Queue>
static inline void resetQueue(Queue& queue) {
    Queue empty;
    empty.swap(queue);
}

void DynToonRendererInterface::UnregisterAllCanvas() {
    MonitorLock lock(m_monitor);
    resetQueue(m_free_canvases);
}

unsigned int DynToonRendererInterface::AllocToonCanvas() {
    MonitorLock lock(m_monitor);
    if (m_initialized && !m_free_canvases.empty()) {
        unsigned int canvas = m_free_canvases.front();
        m_used_canvases.insert(canvas);
        m_free_canvases.pop();
        return canvas;
    }
    return 0xffffffff;
}

void DynToonRendererInterface::FreeToonCanvas(unsigned int canvas) {
    MonitorLock lock(m_monitor);
    if (m_initialized && m_used_canvases.find(canvas) != m_used_canvases.end()) {
        m_free_canvases.push(canvas);
        m_used_canvases.erase(canvas);
    }
}

void DynToonRendererInterface::FreeUsedCanvases() {
    MonitorLock lock(m_monitor);
    m_used_canvases.clear();
}

IDynToonRenderingUnit* DynToonRendererInterface::AllocTRU(TRUType type) {
    MonitorLock lock(m_monitor);
    if (!m_initialized) return nullptr;
    for (int i = 0; i < TRU_POOL_SIZE; ++i) {
        if (!m_tru_used[type].test(i)) {
            m_tru_used[type].set(i);
            IDynToonRenderingUnit* tru = getTRU(type, i);
            m_tru_index[type].insert(std::make_pair(tru, i));
            return tru;
        }
    }
    return nullptr;
}

void DynToonRendererInterface::FreeTRU(IDynToonRenderingUnit* tru) {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        TRUType type = tru->GetTRUType();
        int index = m_tru_index[type][tru];
        m_tru_index[type].erase(tru);
        m_tru_used[type].reset(index);
        tru->neutralize();
    }
}

void DynToonRendererInterface::FreeAllTRU() {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        for (int type = 0; type < 3; ++type) {
            m_tru_used[type].reset();
            m_tru_index[type].clear();
            for (int i = 0; i < TRU_POOL_SIZE; ++i) getTRU((TRUType)type, i)->neutralize();
        }
    }
}

int DynToonRendererInterface::PrepareToonRenderingUnit(DynToonRUController* controller, DynToonContainer* container) {
    if (m_initialized) {
        if (controller->IsTRUAttached()) controller->DetachTRU();
        IDynToonRenderingUnit* tru = GetInstancePtr()->AllocTRU(TRU_TYPE_DYTC);
        if (tru) {
            tru->initialize();
            tru->setUnchangeSamplerStateOption(m_config.unchange_sampler_state_option);
            tru->setSamplerHandle(m_samplers[0], m_samplers[1]);
            controller->attachTRUDytc(static_cast<DynToonRenderingUnitDytc*>(tru), container);
            return 1;
        }
    }
    return 0;
}

int DynToonRendererInterface::PrepareToonRenderingUnit(DynToonRUController* controller,
                                                       Eva::EmTextureContainer* container, int simplified) {
    if (m_initialized) {
        if (controller->IsTRUAttached()) controller->DetachTRU();
        IDynToonRenderingUnit* tru =
            GetInstancePtr()->AllocTRU(simplified ? TRU_TYPE_EMTC_SIMPLIFIED : TRU_TYPE_EMTC);
        if (tru) {
            tru->initialize();
            tru->setUnchangeSamplerStateOption(m_config.unchange_sampler_state_option);
            tru->setSamplerHandle(m_samplers[0], m_samplers[1]);
            if (simplified) {
                controller->attachTRUEmtcSimplified(static_cast<DynToonRenderingUnitEmtcSimplified*>(tru), container);
            } else {
                controller->attachTRUEmtc(static_cast<DynToonRenderingUnitEmtc*>(tru), container);
            }
            return 1;
        }
    }
    return 0;
}

DynToonCustomColor* DynToonRendererInterface::AllocCustomColor() {
    MonitorLock lock(m_monitor);
    if (!m_initialized) return nullptr;
    for (int i = 0; i < CUSTOM_COLOR_POOL_SIZE; ++i) {
        if (!m_custom_color_used.test(i)) {
            m_custom_color_used.set(i);
            m_custom_colors[i].reset();
            return &m_custom_colors[i];
        }
    }
    return nullptr;
}

void DynToonRendererInterface::FreeCustomColor(DynToonCustomColor* custom_color) {
    MonitorLock lock(m_monitor);
    if (m_initialized && custom_color) {
        for (int i = 0; i < CUSTOM_COLOR_POOL_SIZE; ++i) {
            if (&m_custom_colors[i] == custom_color) {
                m_custom_color_used.reset(i);
                m_custom_colors[i].reset();
            }
        }
    }
}

void DynToonRendererInterface::FreeAllCustomColor() {
    MonitorLock lock(m_monitor);
    if (m_initialized) {
        m_custom_color_used.reset();
        for (int i = 0; i < CUSTOM_COLOR_POOL_SIZE; ++i) m_custom_colors[i].reset();
    }
}

void DynToonRendererInterface::taskProcRender(Eva::EmTask& task) {
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    RenderPass::GetTaskState(work->state_index);
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(0);
    RenderPass::BeginRender(context, work);
    GetInstancePtr()->render();
    RenderPass::EndRender(context, work);
}

void DynToonRendererInterface::render() {
    for (int type = 0; type < 3; ++type) {
        for (int i = 0; i < TRU_POOL_SIZE; ++i) {
            IDynToonRenderingUnit* tru = getTRU((TRUType)type, i);
            if (m_tru_used[type].test(i) && tru->IsPrepared()) tru->draw();
        }
    }
    if (m_rerender_request) {
        setForceRerender();
        m_rerender_request = 0;
    }
    if (m_device_reset) {
        setForceRerender();
        m_device_reset = 0;
    }
}

void DynToonRendererInterface::setForceRerender() {
    for (int type = 0; type < 3; ++type) {
        for (int i = 0; i < TRU_POOL_SIZE; ++i) {
            IDynToonRenderingUnit* tru = getTRU((TRUType)type, i);
            if (m_tru_used[type].test(i) && tru->IsPrepared()) tru->invalidateRendered();
        }
    }
}

void DynToonRendererInterface::initializeSampler() {
    finalizeSampler();
    int type = 0;
    m_samplers[0] = CreateDynToonSampler(type);
    type = 1;
    m_samplers[1] = CreateDynToonSampler(type);
}

}  // namespace DynToon
}  // namespace XG
