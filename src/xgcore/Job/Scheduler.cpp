#include "Job/Scheduler.h"
#include <string.h>

namespace XG {

template class Singleton<Job::Scheduler>;

namespace Job {

// ---- free functions ----

ISection* CreateSection(const char* name) { return Scheduler::GetInstancePtr()->CreateSection(name); }

void DeleteSection(const char* name) { Scheduler::GetInstancePtr()->DeleteSection(name); }

ISection* FindSection(const char* name) { return Scheduler::GetInstancePtr()->FindSection(name); }

void CleanupSection() { Scheduler::GetInstancePtr()->CleanupSection(); }

void SetThreadCallback(ThreadCallback callback) {
    Scheduler::WorkerDesc desc = Scheduler::GetInstancePtr()->GetWorkerDesc();
    desc.callback = callback;
    Scheduler::GetInstancePtr()->SetWorkerDesc(desc);
}

// ---- Scheduler ----

const Scheduler::WorkerDesc& Scheduler::GetWorkerDesc() const { return m_worker_desc; }

int Scheduler::IsRunning() const { return m_running != 0; }

ErrorCode Scheduler::Initialize() {
    m_running = 0;
    m_worker_desc = m_pending_desc;
    m_desc_dirty = 0;
    return kErrorCode_Success;
}

ErrorCode Scheduler::Start() {
    if (m_desc_dirty) {
        m_desc_dirty = 0;
        m_worker_desc = m_pending_desc;
    }
    return createWorker(m_worker_desc);
}

void Scheduler::Stop() { releaseWorker(); }

void Scheduler::Update() {
    CleanupSection();
    if (m_desc_dirty) {
        m_desc_dirty = 0;
        releaseWorker();
        createWorker(m_pending_desc);
    }
}

void Scheduler::ExecuteSection(Section& section, int enable) {
    for (unsigned int i = 0; i < m_worker_count; ++i) m_workers[i].state = enable ? (int)i + 1 : -1;
    m_executer->Execute(section);
}

void Scheduler::DeleteSection(const char* name) {
    Section* section = FindSection(name);
    if (section) {
        EnterCriticalSection(&section->m_lock);
        section->m_deleted = 1;
        LeaveCriticalSection(&section->m_lock);
    }
}

Section* Scheduler::FindSection(const char* name) {
    for (std::list<Section*>::iterator it = m_sections.begin(); it != m_sections.end(); ++it)
        if (strcmp((*it)->GetName(), name) == 0) return *it;
    return nullptr;
}

void Scheduler::CleanupSection() {
    for (std::list<Section*>::iterator it = m_sections.begin(); it != m_sections.end();) {
        if ((*it)->m_deleted == 1) {
            delete *it;
            it = m_sections.erase(it);
        } else {
            ++it;
        }
    }
}

void Scheduler::SetWorkerDesc(const WorkerDesc& desc) {
    m_pending_desc = desc;
    m_desc_dirty = 1;
}

void Scheduler::SetExecuter(Executer* executer) { m_executer = executer ? executer : &m_default_executer; }

void Scheduler::SetInvoker(Invoker* invoker) { m_invoker = invoker ? invoker : &m_default_invoker; }

// ---- profiling stats ----

struct PA_Stats {
    unsigned char data[0x12020];
};

extern PA_Stats g_pa_stats[2];      // dat_1805d3dc0
extern unsigned int g_pa_current;   // dat_1805f7e00

XGCORE_API PA_Stats& PA_GetCurrentStats() { return g_pa_stats[g_pa_current]; }

XGCORE_API const PA_Stats& PA_GetStats() { return g_pa_stats[g_pa_current == 0]; }

}  // namespace Job
}  // namespace XG
