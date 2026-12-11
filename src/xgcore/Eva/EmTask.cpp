#include "Eva/EmTask.h"

namespace XG {
namespace Eva {

EmTask::EmTask() : m_data(nullptr) {}

EmTask& EmTask::operator=(EmTaskHandle_t* const handle) {
    m_data = reinterpret_cast<EmTaskData*>(handle);
    return *this;
}

EmTask& EmTask::operator=(const EmTask& other) {
    if (this != &other) m_data = other.m_data;
    return *this;
}

// Borrowed manager-slot view. The interface is 8 bytes; slots are 0xb8 bytes.
struct EmTaskSystemSlot {
    void* vptr;
    unsigned char unknown08[0x78];
    int id;                            // 0x80
    unsigned char unknown84[8];
    int active;                        // 0x8c
    unsigned char unknown90[0x20];
    EmTaskSystemSlot* next;             // 0xb0
};
static_assert(sizeof(IEmTaskSystem) == 8, "task interface stride");
static_assert(sizeof(EmTaskSystemSlot) == 0xb8, "task manager slot stride");

struct EmTaskSystemTable {
    int GetSystemId(const EmTask& task) const { return task.m_data->flags >> 22; }
    IEmTaskSystem* GetSystem(int id) {
        unsigned int index = id >> 4;
        EmTaskSystemSlot* slot = &m_systems[index];
        if (slot->active && slot->id == id) return reinterpret_cast<IEmTaskSystem*>(slot);
        return 0;
    }

    void* unknown00;
    EmTaskSystemSlot m_systems[64];      // explicit bound in GetTaskSystemInfo/GetTaskInfo
};

// Function-static instance (sub_180081b60).
EmTaskSystemTable& GetTaskSystemTable();
extern "C" IEmTaskSystem* sub_180081bd0(const void* desc);

IEmTaskSystem* IEmTaskSystem::Instantiate(const char*, int, const char*, const void* desc) {
    GetTaskSystemTable();
    return sub_180081bd0(desc);
}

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
