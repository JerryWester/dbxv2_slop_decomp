#include "Eva/EmDrawContext.h"
#include "Game/Common/JobManager.h"
#include "Job/Functor.h"
#include "XG/Heap.h"
#include "XG/OggyManager.h"

// What XG::UserApp sets up for the movies. GUESS: all names, and that the three
// functions form a file of their own.
namespace XG {

// Not written and not read. The slot it goes into takes the hook for the events
// of the movies.
int sub_140791bd0(void* event, Iggy* player, void* context);

void OggySyncJob(Job::HandlePrefix* job);  // 0x140791df0

// Queues the job below; XG::UserApp::vf04 calls this. The job detaches itself, so
// each call makes it run once.
void QueueOggySyncJob() {
    Job::QueuePrefix* queue =
        reinterpret_cast<Job::QueuePrefix*>(Game::Common::JobManager::GetInstancePtr()->GetSection(23));
    queue->Submit(XG_NEW Job::Functor<void>(OggySyncJob), nullptr);
}

void SetOggyEventHook() { sub_140790710()->SetEventHook(sub_140791bd0, nullptr); }

// The largest user priority puts the synchronization behind the rest of its pass.
void OggySyncJob(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(15));
    device->SetPriorityUser(0xfffff);
    device->ApplyPriority();
    sub_140790710()->QueueSync(context);
    device->PopPriority();
    job->Detach();
}

}  // namespace XG
