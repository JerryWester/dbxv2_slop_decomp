#include "Eva/EmTask.h"

namespace XG {
namespace Eva {

// The task systems, indexed by the id stored in each task.
struct EmTaskSystemTable {
    int GetSystemId(const EmTask& task) const { return task.m_data->flags >> 22; }
    IEmTaskSystem* GetSystem(int id) {
        unsigned int index = id >> 4;
        IEmTaskSystem* system = &m_systems[index];
        if (system->m_active && system->m_id == id) return system;
        return 0;
    }

    void* m_unk00;
    IEmTaskSystem m_systems[1];
};

// Function-static instance (sub_180081b60).
EmTaskSystemTable& GetTaskSystemTable();

IEmTaskSystem* EmTask::getTaskSystem() {
    if (!m_data) return 0;
    int id = GetTaskSystemTable().GetSystemId(*this);
    return GetTaskSystemTable().GetSystem(id);
}

void EmTask::Release() {
    if (IEmTaskSystem* system = getTaskSystem()) system->ReleaseTask(*this);
    m_data = 0;
}

void EmTask::SetName(const char* name) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetName(*this, name);
}

void* EmTask::GetWork() {
    if (IEmTaskSystem* system = getTaskSystem()) return system->GetWork(*this);
    return 0;
}

int EmTask::GetWorkSize() {
    if (IEmTaskSystem* system = getTaskSystem()) return system->GetWorkSize();
    return 0;
}

void* EmTask::GetSystemWork() {
    if (IEmTaskSystem* system = getTaskSystem()) return system->GetSystemWork();
    return 0;
}

int EmTask::GetSystemWorkSize() {
    if (IEmTaskSystem* system = getTaskSystem()) return system->GetSystemWorkSize();
    return 0;
}

void EmTask::SetDelay(short delay, int flag) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetDelay(*this, delay, flag);
}

// GUESS: the flag is ignored; the original always passes 1.
void EmTask::CancelDelay(int) {
    if (IEmTaskSystem* system = getTaskSystem()) system->CancelDelay(*this, 1);
}

void EmTask::setProcedure(IEmTaskFunctor* functor) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetProcedure(*this, functor);
}

void EmTask::setDestructor(IEmTaskFunctor* functor) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetDestructor(*this, functor);
}

void IEmTaskSystem::CancelDelay(EmTask& task, int flag) { SetDelay(task, 0, flag); }

}  // namespace Eva
}  // namespace XG
