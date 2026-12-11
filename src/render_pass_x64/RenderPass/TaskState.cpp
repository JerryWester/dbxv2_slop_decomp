#include "RenderPass/RenderPass.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTask.h"

namespace XG {
namespace RenderPass {

// The shared initializer constructs 128 slots, then initializes the counter.
// The next global starts exactly after this aggregate (0x1d008 bytes).
struct TaskStatePool {
    unsigned int count;
    State states[128];
};
extern "C" TaskStatePool dat_1816c8ba0;
// Only the sampler-handle suffix of each 0x15c-byte block is identified.
struct SamplerStateView {
    unsigned char unknown00[0x13c];
    unsigned int handles[8];
};

extern "C" void sub_180071930(void* block) {
    SamplerStateView* state = static_cast<SamplerStateView*>(block);
    for (unsigned int i = 0; i < 8; ++i) {
        if (state->handles[i] != 0xffffffff) {
            Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
            if (pool) {
                for (unsigned int j = 0; j < 8; ++j) pool->SafeRemove(state->handles[j]);
            }
            return;
        }
    }
}

static_assert(sizeof(State) == 0x3a0, "render task state stride");
static_assert(sizeof(TaskStatePool) == 0x1d008, "render task state pool extent");

inline void ResetTaskState(State* state) {
    state->m_render_flags = 0;
    state->m_flags = 0;
    sub_180071930(state);
    state->m_secondary_flags = 0;
    sub_180071930(&state->m_secondary_flags);
    state->m_state_index = -1;
    state->m_task.func = 0;
    state->m_task.name = 0;
    state->m_task.arg = -1;
    state->m_task.priority = -1;
    state->m_task.unk18 = 0;
    state->m_task.unk1c = 0;
}

extern "C" void sub_1800753f0() {
    for (unsigned int i = 0; i < dat_1816c8ba0.count; ++i) {
        ResetTaskState(&dat_1816c8ba0.states[i]);
    }
    dat_1816c8ba0.count = 0;
}

inline State* GetTaskState(int index) {
    return &dat_1816c8ba0.states[index];
}

// Submission records these inputs for the tasks executed by this render pass.
extern "C" int dat_1816e5ba8;
extern "C" int dat_1816e5bac;
extern "C" int dat_1816e5cb4;

extern "C" void sub_180075550(Eva::IEmTaskSystem* system, int context, int flags, int render_arg) {
    dat_1816e5ba8 = context;
    dat_1816e5bac = flags;
    dat_1816e5cb4 = render_arg;
    Eva::EmTask task;
    unsigned int count = dat_1816c8ba0.count;
    // Unsigned iteration converts to the accessor's signed slot index.
    for (unsigned int i = 0; i < count; ++i) {
        task = system->CreateTask(GetTaskState(i)->m_task.arg, dat_1816e5ba8, dat_1816e5bac);
        task.SetName(GetTaskState(i)->m_task.name);
        task.SetProcedure(GetTaskState(i)->m_task.func);
        static_cast<RenderTaskWork*>(task.GetWork())->state_index = GetTaskState(i)->m_state_index;
    }
}

State* GetNextTaskState() {
    State* state = &dat_1816c8ba0.states[dat_1816c8ba0.count];
    ResetTaskState(state);
    state->m_state_index = dat_1816c8ba0.count;
    ++dat_1816c8ba0.count;
    return state;
}

void BeginRender(Eva::EmDrawContext* context, RenderTaskWork* work) {
    GetTaskState(work->state_index)->Begin(context);
}

void EndRender(Eva::EmDrawContext* context, RenderTaskWork* work) {
    GetTaskState(work->state_index)->End(context);
}

// Render pass globals next to the submission inputs above (RenderLod reads
// the same block). GUESS: the table maps RenderTechniqueId to technique slots.
extern "C" int dat_1816e5cc0[];
extern "C" unsigned int dat_1816e5ffc;

int GetTechIndex(RenderTechniqueId id) { return dat_1816e5cc0[id]; }

int IsRenderFlag(unsigned int flag) { return dat_1816e5ffc & flag; }

}  // namespace RenderPass
}  // namespace XG
