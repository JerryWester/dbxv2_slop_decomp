#pragma once
// The pool of task states, private to the render pass library. The reset is
// inlined into ClearTaskStates, GetNextTaskState and Initialize.
#include "RenderPass/RenderPass.h"

namespace XG {
namespace RenderPass {

extern "C" void sub_180071930(void* block);

// The shared initializer constructs 128 slots, then initializes the counter.
// The next global starts exactly after this aggregate (0x1d008 bytes).
struct TaskStatePool {
    TaskStatePool() { count = 0; }

    unsigned int count;
    State states[128];
};
extern "C" TaskStatePool dat_1816c8ba0;
static_assert(sizeof(State) == 0x3a0, "render task state stride");
static_assert(sizeof(TaskStatePool) == 0x1d008, "render task state pool extent");

inline void ResetTaskState(State* state) {
    state->m_render_flags = 0;
    state->m_flags = 0;
    sub_180071930(state);
    state->m_secondary.m_flags = 0;
    sub_180071930(&state->m_secondary);
    state->m_state_index = -1;
    state->m_task.func = 0;
    state->m_task.name = 0;
    state->m_task.arg = -1;
    state->m_task.priority = -1;
    state->m_task.unk18 = 0;
    state->m_task.unk1c = 0;
}

inline State::State() { ResetTaskState(this); }

__forceinline void resetTaskStates() {
    for (unsigned int i = 0; i < dat_1816c8ba0.count; ++i) {
        ResetTaskState(&dat_1816c8ba0.states[i]);
    }
    dat_1816c8ba0.count = 0;
}

}  // namespace RenderPass
}  // namespace XG
