#include "RenderPass/RenderPass.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTask.h"
#include "RenderPass/TaskStatePool.h"

namespace XG {
namespace RenderPass {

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

TaskStatePool dat_1816c8ba0;  // initializer 0x180001180

extern "C" void sub_1800753f0() { resetTaskStates(); }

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
