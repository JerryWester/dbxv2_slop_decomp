#include <string.h>

#include "Eva/EmZipImpl.h"

namespace XG {
namespace Eva {

inline IEmZipSystem::IEmZipSystem() {}

IEmZipSystem::~IEmZipSystem() {}

void IEmZipSystem::Uninstantiate() {}

EmResult IEmZipSystem::Initialize() {
    EmZipSystemImpl::GetInstance();
    return static_cast<EmResult>(0);
}

IEmZip* IEmZipSystem::CreateJob() {
    EmZipSystemImpl::GetInstance();
    return EmZipSystemImpl::CreateJob();
}

void IEmZipSystem::ReleaseJob(IEmZip* job) {
    EmZipSystemImpl::GetInstance()->ReleaseJob(job);
}

void IEmZipSystem::Execute() {
    EmZipSystemImpl::GetInstance()->Execute();
}

int IEmZipSystem::GetProcessSize() {
    return EmZipSystemImpl::GetInstance()->m_process_size;
}

int IEmZipSystem::GetProgressSize() {
    return EmZipSystemImpl::GetInstance()->m_progress_size;
}

void IEmZipSystem::ResetProgress() {
    EmZipSystemImpl::GetInstance();
}

int EmZipJob::Compress(const void* data, int size, unsigned int flags) {
    BeginCompress(data, size, flags);
    if (m_status != STATUS_READY) return -1;
    EmZipSystemImpl::GetInstance()->Enqueue(this);
    return 0;
}

int EmZipJob::Decompress(const void* data, int size, unsigned int flags) {
    BeginDecompress(data, size, flags);
    if (m_status != STATUS_READY) return -1;
    EmZipSystemImpl::GetInstance()->Enqueue(this);
    return 0;
}

EmZipSystemImpl* EmZipSystemImpl::GetInstance() {
    static EmZipSystemImpl instance;
    return &instance;
}

void EmZipSystemImpl::Enqueue(EmZipJob* job) {
    EmScopedLock lock(m_waiting_lock);
    m_waiting.PushBack(job);
}

void EmZipSystemImpl::ReleaseJob(IEmZip* job) {
    int found = 0;
    {
        EmScopedLock lock(m_waiting_lock);
        EmZipJob* it = m_waiting.Find(job);
        if (it) {
            RemoveWaiting(it);
            found = 1;
        }
    }
    if (!found) {
        EmScopedLock lock(m_active_lock);
        EmZipJob* it = m_active.Find(job);
        if (it) RemoveActive(it);
    }
    delete job;
}

// Takes over the waiting jobs, then works on 512 KB of input at most.
void EmZipSystemImpl::Execute() {
    if (!m_waiting.m_first && !m_active.m_first) return;
    {
        EmScopedLock waiting_lock(m_waiting_lock);
        EmScopedLock active_lock(m_active_lock);
        EmZipJob* job = m_waiting.m_first;
        while (job) {
            EmZipJob* next = job->m_next;
            m_waiting.Remove(job);
            m_active.PushBack(job);
            m_process_size += job->m_size;
            job = next;
        }
    }

    EmScopedLock lock(m_active_lock);
    int budget = 0x80000;
    EmZipJob* job = m_active.m_first;
    while (budget > 0 && job) {
        const int size = job->Process(budget);
        budget -= size;
        m_progress_size += size;
        if (job->GetStatus() == EmZipImpl::STATUS_DONE) {
            EmZipJob* next = job->m_next;
            m_active.Remove(job);
            job = next;
        }
    }
}

void EmZipSystemImpl::RemoveWaiting(EmZipJob* job) { m_waiting.Remove(job); }

void EmZipSystemImpl::RemoveActive(EmZipJob* job) { m_active.Remove(job); }

}  // namespace Eva
}  // namespace XG
