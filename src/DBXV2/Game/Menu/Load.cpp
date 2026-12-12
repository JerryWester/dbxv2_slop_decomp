#include "XG/Heap.h"
#include "Game/Menu/Load.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/FrameTiming.h"
#include "Job/Functor.h"

namespace XG { namespace Game { namespace Menu {
int sub_14066d5a0(OggyBase* self);

Load::Load(int file_count, int slot_count) : OggyBase(file_count, slot_count) {
    m_load_fields.flags = 0;
}

// Expanded in the deleting destructor of this file only.
inline Load::~Load() {}

void Load::SubmitDraw(void* queue) {
    if (Common::IsLastFrameworkFrame()) {
        Job::Functor<Load>::Callback callback = &Load::vf19;
        Job::IFunctor* functor = XG_NEW Job::Functor<Load>(this, callback);
        void* job = static_cast<Job::QueuePrefix*>(queue)->Submit(functor, nullptr);
        if (job) m_list08.push_back(job);
    }
}

static_assert(sizeof(Job::Functor<Load>::Callback) == 16, "observed callback storage");
static_assert(sizeof(Job::Functor<Load>) == 32, "observed allocation size");

int Load::TestFlags(int mask) const {
    return (m_load_fields.flags & mask) != 0;
}

void Load::SetFlags(int mask, int enabled) {
    if (enabled) m_load_fields.flags |= mask;
    else m_load_fields.flags &= ~mask;
}

void Load::vf20(Eva::EmDrawContext* context) {
    vf11(context);
}

void Load::vf21() {
    if ((m_load_fields.flags & 1) == 0) {
        vf18();
        m_load_fields.flags |= 1;
    }
}

int Load::vf22() {
    return sub_14066d5a0(this);
}

void Load::vf19(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    const int flags = m_load_fields.flags;
    if (flags & 2) {
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(0));
        device->SetPrioritySubScene(63);
    } else if (flags & 4) {
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(43);
    } else {
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(50);
    }
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(125);
    device->ApplyPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    vf20(context);
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
    job->Detach();
    m_list08.remove(job);
}
}}}
