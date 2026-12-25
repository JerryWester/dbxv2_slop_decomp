#include "XG/Heap.h"
#include "Eva/EmTask.h"
#include <windows.h>
#include <string.h>

namespace XG {
namespace Eva {

// ---- values ----

inline EmTask::EmTask() : m_data(nullptr) {}

EmTask& EmTask::operator=(EmTaskHandle_t* const handle) {
    m_data = reinterpret_cast<EmTaskData*>(handle);
    return *this;
}

EmTask& EmTask::operator=(const EmTask& other) {
    if (this != &other) m_data = other.m_data;
    return *this;
}

int EmTask::operator==(const EmTask& other) { return m_data == other.m_data; }

int EmTask::operator==(EmTaskHandle_t* const handle) { return m_data == reinterpret_cast<EmTaskData*>(handle); }

int EmTask::operator!=(const EmTask& other) { return m_data != other.m_data; }

int EmTask::operator!=(EmTaskHandle_t* const handle) { return m_data != reinterpret_cast<EmTaskData*>(handle); }

static inline EmTask makeTask(EmTaskData* data) {
    EmTask task;
    task.m_data = data;
    return task;
}

// ---- task system ----

static const unsigned int kGuard = 0x80020280;

// Alignments that are not a power of two leave the value unchanged.
static inline unsigned __int64 alignUp(unsigned __int64 value, unsigned __int64 alignment) {
    const unsigned __int64 mask = (alignment && (alignment & (~alignment + 1)) == alignment) ? alignment - 1 : 0;
    return (value + mask) & ~mask;
}

static inline bool matchGroup(const EmTaskData* data, unsigned int group, unsigned int context,
                              IEmTaskSystem::EmTaskGroupEval eval) {
    switch (eval) {
    case IEmTaskSystem::kGroupEval_Any:
        if ((data->group & group) && (data->context & context)) return true;
        return false;
    case IEmTaskSystem::kGroupEval_All:
        if ((data->group & group) && (data->context & context) == context) return true;
        return false;
    case IEmTaskSystem::kGroupEval_None:
        if ((data->group & group) && !(data->context & context)) return true;
        return false;
    case IEmTaskSystem::kGroupEval_NotAll:
        if ((data->group & group) && (data->context & context) != context) return true;
        return false;
    case IEmTaskSystem::kGroupEval_Ignore:
        if (data->group & group) return true;
        return false;
    }
    return false;
}

// GUESS: class and member names; the retail vtable is at 0x18034f6f0.
class EmTaskSystem : public IEmTaskSystem {
public:
    EmTaskSystem();
    virtual ~EmTaskSystem();
    virtual void Uninstantiate() override;
    virtual EmTask CreateTask(int priority, int group, int context) override;
    virtual void ReleaseTask(EmTask& task) override;
    virtual void ReleaseGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval) override;
    virtual void ReleasePriority(unsigned int begin, unsigned int end, unsigned int group) override;
    virtual void SetName(const char* name) override;
    virtual void SetTaskName(EmTask& task, const char* name) override;
    virtual void SetProcedureFunctor(EmTask& task, IEmTaskFunctor* functor) override;
    virtual void SetDestructorFunctor(EmTask& task, IEmTaskFunctor* functor) override;
    virtual const char* GetTaskName(EmTask& task) const override;
    virtual const char* GetName() const override { return m_name; }
    virtual int GetCapacity() const override { return m_capacity; }
    virtual int GetTaskCount() const override { return m_count; }
    virtual void* GetWork(EmTask& task) override;
    virtual void* GetSystemWork() override { return m_system_work; }
    virtual int GetWorkSize() override { return m_work_size; }
    virtual int GetSystemWorkSize() override { return m_system_work_size; }
    virtual void PauseGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred) override;
    virtual void ResumeGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred) override;
    virtual void SetDelay(EmTask& task, short delay, int deferred) override;
    virtual void SetDelayGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, short delay,
                               int deferred) override;
    virtual void SetDelayPriority(unsigned int begin, unsigned int end, unsigned int group, short delay,
                                  int deferred) override;
    virtual void Flush() override;
    virtual void FlushGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int update) override;
    virtual void GetInfo(EmTaskSystemInfo* info) const override;

    void Initialize(const EmTaskSystemDesc* desc);
    void Finalize();
    void GetTaskInfo(int index, EmTaskInfo* info);

    char m_name[0x20];                  // 0x08
    int m_work_size;                    // 0x28
    int m_system_work_size;             // 0x2c
    void* m_system_work;                // 0x30
    unsigned int* m_system_work_begin;  // 0x38  guards around the system work area
    unsigned int* m_system_work_end;    // 0x40
    EmTaskData** m_tasks;               // 0x48  every task, by index
    EmTaskData** m_free_tasks;          // 0x50  entries from m_count on are free
    int m_count;                        // 0x58
    int m_capacity;                     // 0x5c
    EmTaskData* m_first;                // 0x60
    EmTaskData* m_last;                 // 0x68
    unsigned int* m_tasks_end;          // 0x70  guard after the last task
    void* m_memory;                     // 0x78
    unsigned int m_handle;              // 0x80  slot index and serial number
    unsigned int m_time;                // 0x84
    unsigned int m_max_time;            // 0x88
    int m_active;                       // 0x8c
    void (EmTaskSystem::*m_flush)();    // 0x90
    void (EmTaskSystem::*m_flush_group)(unsigned int, unsigned int, EmTaskGroupEval, int);  // 0x98
    int m_index;                        // 0xa0
    int m_serial;                       // 0xa4  1 to 15
    EmTaskSystem* m_prev;               // 0xa8
    EmTaskSystem* m_next;               // 0xb0

private:
    void flush();
    void flushProfiled();
    void flushGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int update);
    void flushGroupProfiled(unsigned int group, unsigned int context, EmTaskGroupEval eval, int update);
    void runProfiled(EmTaskData* data);
    void collect();
};

// GUESS: name. Owns the storage of every task system.
class EmTaskManager {
public:
    static EmTaskManager& GetInstance();
    static EmTaskSystem* Create(const EmTaskSystemDesc* desc);
    static void Destroy(EmTaskSystem* system);

    EmTaskManager();
    virtual ~EmTaskManager();

    int GetSystemHandle(const EmTask& task) const { return task.m_data->system; }
    EmTaskSystem* GetSystem(int handle) {
        const int index = handle >> 4;
        if (index < 64) {
            EmTaskSystem* system = &m_systems[index];
            if (system->m_active && system->m_handle == handle) return system;
        }
        return nullptr;
    }

    EmTaskSystem m_systems[64];        // 0x08
    EmTaskSystem* m_free_systems[64];  // 0x2e08  entries from m_count on are free
    int m_count;                       // 0x3008
    EmTaskSystem* m_first;             // 0x3010
    EmTaskSystem* m_last;              // 0x3018
    const EmTaskOwnerInfo* m_owners;   // 0x3020
    int m_owner_count;                 // 0x3028
};

static_assert(sizeof(IEmTaskSystem) == 8, "task interface stride");
static_assert(sizeof(EmTaskData) == 0x80, "task size");
static_assert(sizeof(EmTaskSystem) == 0xb8, "task system size");
static_assert(sizeof(EmTaskManager) == 0x3030, "task manager size");

// ---- manager ----

EmTaskManager::EmTaskManager() {
    m_count = 0;
    m_first = nullptr;
    m_last = nullptr;
    for (int i = 0; i < 64; ++i) {
        m_free_systems[i] = &m_systems[i];
        m_systems[i].m_index = i;
        m_systems[i].m_serial = 1;
    }
    m_owners = nullptr;
    m_owner_count = 0;
}

EmTaskManager::~EmTaskManager() {
    for (EmTaskSystem* system = m_first; system;) {
        EmTaskSystem* next = system->m_next;
        Destroy(system);
        system = next;
    }
}

EmTaskManager& EmTaskManager::GetInstance() {
    static EmTaskManager s_instance;
    return s_instance;
}

EmTaskSystem* EmTaskManager::Create(const EmTaskSystemDesc* desc) {
    EmTaskManager& manager = GetInstance();
    if (manager.m_count >= 64) return nullptr;
    EmTaskSystem* system = manager.m_free_systems[manager.m_count];
    system->m_handle = system->m_index << 4 | system->m_serial;
    system->Initialize(desc);
    if (!system->m_active) {
        system->Finalize();
        return nullptr;
    }
    ++manager.m_count;
    if (!manager.m_last)
        manager.m_first = system;
    else
        manager.m_last->m_next = system;
    system->m_prev = manager.m_last;
    system->m_next = nullptr;
    manager.m_last = system;
    return system;
}

void EmTaskManager::Destroy(EmTaskSystem* system) {
    if (!system) return;
    if (system->m_active) {
        EmTaskManager& manager = GetInstance();
        if (system->m_prev)
            system->m_prev->m_next = system->m_next;
        else
            manager.m_first = system->m_next;
        if (system->m_next)
            system->m_next->m_prev = system->m_prev;
        else
            manager.m_last = system->m_prev;
        system->m_prev = nullptr;
        system->m_next = nullptr;
        --manager.m_count;
        manager.m_free_systems[manager.m_count] = system;
        system->Finalize();
        system->m_serial = (system->m_serial + 1) & 0xf;
        if (system->m_serial == 0) system->m_serial = 1;
    }
}

// ---- task system implementation ----

EmTaskSystem::EmTaskSystem()
    : m_name(), m_work_size(0), m_system_work_size(0), m_system_work(nullptr), m_system_work_begin(nullptr),
      m_system_work_end(nullptr), m_tasks(nullptr), m_free_tasks(nullptr), m_capacity(0), m_first(nullptr),
      m_last(nullptr), m_tasks_end(nullptr), m_memory(nullptr), m_handle(0), m_time(0), m_max_time(0), m_active(0),
      m_index(0), m_serial(0), m_prev(nullptr), m_next(nullptr) {
    m_flush = nullptr;
    m_flush_group = nullptr;
}

inline EmTaskSystem::~EmTaskSystem() { Finalize(); }

void EmTaskSystem::Uninstantiate() { EmTaskManager::GetInstance().Destroy(this); }

void EmTaskSystem::Initialize(const EmTaskSystemDesc* desc) {
    struct Limits {
        int capacity;
        int work_size;
        int system_work_size;
        int alignment;
    };
    Limits limits = {256, 32, 32, 16};
    if (desc) {
        if (desc->capacity > 0x400)
            limits.capacity = 0x400;
        else if (desc->capacity > 0)
            limits.capacity = desc->capacity;
        limits.work_size = desc->work_size < 0 ? 0 : desc->work_size;
        limits.system_work_size = desc->system_work_size < 0 ? 0 : desc->system_work_size;
        switch (desc->alignment) {
        case 8:
        case 16:
        case 32:
        case 64:
        case 128:
            limits.alignment = desc->alignment;
            break;
        }
    }
    const int capacity = limits.capacity;
    const int work_size = limits.work_size;
    const int system_work_size = limits.system_work_size;
    const int alignment = limits.alignment;

    unsigned __int64 size = alignUp(capacity * sizeof(EmTaskData*) * 2, alignment);
    if (alignment == 128) size += 64;  // the heap aligns to 16 bytes only
    const unsigned __int64 stride = alignUp(alignUp(sizeof(EmTaskData), alignment) + work_size, alignment);
    size += (capacity - 1) * stride;
    size += alignUp(sizeof(EmTaskData), alignment) + work_size;
    size = alignUp(size, 4) + sizeof(unsigned int);
    size = alignUp(size, 4) + sizeof(unsigned int);
    size = alignUp(size, alignment) + system_work_size;
    size = alignUp(size, 4) + sizeof(unsigned int);

    m_memory = xgHeapAlloc(size, 16);
    if (!m_memory) return;
    memset(m_memory, 0, size);

    m_work_size = work_size;
    m_system_work_size = system_work_size;
    m_capacity = capacity;
    m_count = 0;
    m_tasks = static_cast<EmTaskData**>(m_memory);
    m_free_tasks = m_tasks + capacity;
    unsigned __int64 address = reinterpret_cast<unsigned __int64>(m_memory) + capacity * sizeof(EmTaskData*) * 2;
    address = alignUp(address, alignment);
    for (int i = 0; i < m_capacity; ++i) {
        address = alignUp(address, alignment);
        EmTaskData* data = reinterpret_cast<EmTaskData*>(address);
        void* work = nullptr;
        if (m_work_size > 0) work = reinterpret_cast<void*>(address + alignUp(sizeof(EmTaskData), alignment));
        data->system = m_handle;
        data->index = i;
        data->serial = 0;
        data->work = work;
        data->state = EmTaskData::kState_Free;
        data->pause = EmTaskData::kPause_None;
        data->guard_end = kGuard;
        data->guard_begin = kGuard;
        m_tasks[i] = data;
        m_free_tasks[i] = data;
        address += m_work_size;
        address += alignUp(sizeof(EmTaskData), alignment);
    }
    m_tasks_end = reinterpret_cast<unsigned int*>(alignUp(address, 4));
    *m_tasks_end = kGuard;
    if (m_system_work_size > 0) {
        address = alignUp(reinterpret_cast<unsigned __int64>(m_tasks_end) + sizeof(unsigned int), 4);
        m_system_work_begin = reinterpret_cast<unsigned int*>(address);
        address = alignUp(address + sizeof(unsigned int), alignment);
        m_system_work = reinterpret_cast<void*>(address);
        m_system_work_end = reinterpret_cast<unsigned int*>(alignUp(address + m_system_work_size, 4));
        *m_system_work_begin = kGuard;
        *m_system_work_end = kGuard;
    }
    m_active = 1;
    if (desc && desc->profile) {
        m_flush = &EmTaskSystem::flushProfiled;
        m_flush_group = &EmTaskSystem::flushGroupProfiled;
    } else {
        m_flush = &EmTaskSystem::flush;
        m_flush_group = &EmTaskSystem::flushGroup;
    }
}

void EmTaskSystem::Finalize() {
    for (EmTaskData* data = m_first; data; data = data->next) {
        EmTask task = makeTask(data);
        ReleaseTask(task);
    }
    SetName("");
    m_work_size = 0;
    m_system_work_size = 0;
    m_system_work = nullptr;
    m_system_work_begin = nullptr;
    m_system_work_end = nullptr;
    m_tasks = nullptr;
    m_free_tasks = nullptr;
    m_count = 0;
    m_capacity = 0;
    m_first = nullptr;
    m_last = nullptr;
    m_tasks_end = nullptr;
    m_handle = 0;
    m_time = 0;
    m_max_time = 0;
    m_active = 0;
    if (m_memory) {
        xgHeapFree(m_memory);
        m_memory = nullptr;
    }
}

EmTask EmTaskSystem::CreateTask(int priority, int group, int context) {
    if (m_count >= m_capacity) return makeTask(nullptr);
    EmTaskData* data = m_free_tasks[m_count++];
    data->next_delay = 0;
    data->delay = 0;
    data->procedure = nullptr;
    data->destructor = nullptr;
    data->group = group;
    data->context = context;
    data->priority = priority;
    data->state = EmTaskData::kState_Active;
    data->pause = EmTaskData::kPause_None;
    if (m_first) {
        EmTaskData* after = m_first;
        while (after && after->priority <= data->priority) after = after->next;
        if (after) {
            data->prev = after->prev;
            data->next = after;
            if (after->prev)
                after->prev->next = data;
            else
                m_first = data;
            after->prev = data;
        } else {
            data->prev = m_last;
            data->next = nullptr;
            m_last->next = data;
            m_last = data;
        }
    } else {
        m_first = data;
        m_last = data;
        data->prev = nullptr;
        data->next = nullptr;
    }
    return makeTask(data);
}

// The task leaves the list after the next run.
void EmTaskSystem::ReleaseTask(EmTask& task) {
    EmTaskData* data = task.m_data;
    if (data && data->state != EmTaskData::kState_Released) {
        if (data->destructor) data->destructor->Invoke(task);
        delete data->procedure;
        data->procedure = nullptr;
        delete data->destructor;
        data->destructor = nullptr;
        data->state = EmTaskData::kState_Released;
        data->name[0] = 0;
        task.m_data = nullptr;
    }
}

void EmTaskSystem::ReleaseGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval) {
    for (EmTaskData* data = m_first; data; data = data->next) {
        if (matchGroup(data, group, context, eval)) {
            EmTask task = makeTask(data);
            ReleaseTask(task);
        }
    }
}

void EmTaskSystem::ReleasePriority(unsigned int begin, unsigned int end, unsigned int group) {
    EmTaskData* data = m_first;
    while (data && data->priority < begin) data = data->next;
    for (; data && data->priority < end; data = data->next) {
        if (data->group & group) {
            EmTask task = makeTask(data);
            ReleaseTask(task);
        }
    }
}

void EmTaskSystem::SetName(const char* name) {
    if (name)
        strncpy(m_name, name, sizeof(m_name) - 1);
    else
        m_name[0] = 0;
}

void EmTaskSystem::SetTaskName(EmTask& task, const char* name) {
    EmTaskData* data = task.m_data;
    if (data) {
        if (!name)
            data->name[0] = 0;
        else
            strncpy(data->name, name, sizeof(data->name) - 1);
    }
}

void EmTaskSystem::SetProcedureFunctor(EmTask& task, IEmTaskFunctor* functor) {
    EmTaskData* data = task.m_data;
    if (data) {
        delete data->procedure;
        data->procedure = functor;
    }
}

void EmTaskSystem::SetDestructorFunctor(EmTask& task, IEmTaskFunctor* functor) {
    EmTaskData* data = task.m_data;
    if (data) {
        delete data->destructor;
        data->destructor = functor;
    }
}

const char* EmTaskSystem::GetTaskName(EmTask& task) const {
    EmTaskData* data = task.m_data;
    if (!data) return nullptr;
    return data->name;
}

void* EmTaskSystem::GetWork(EmTask& task) {
    EmTaskData* data = task.m_data;
    if (!data) return nullptr;
    return data->work;
}

void EmTaskSystem::PauseGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred) {
    const int pause = deferred ? EmTaskData::kPause_Pausing : EmTaskData::kPause_Paused;
    for (EmTaskData* data = m_first; data; data = data->next) {
        if (matchGroup(data, group, context, eval)) data->pause = pause;
    }
}

void EmTaskSystem::ResumeGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred) {
    const int pause = deferred ? EmTaskData::kPause_Resuming : EmTaskData::kPause_None;
    for (EmTaskData* data = m_first; data; data = data->next) {
        if (matchGroup(data, group, context, eval)) data->pause = pause;
    }
}

void EmTaskSystem::SetDelay(EmTask& task, short delay, int deferred) {
    EmTaskData* data = task.m_data;
    if (data) {
        if (delay != -1 && deferred) ++delay;
        if (!deferred) data->delay = delay;
        data->next_delay = delay;
    }
}

void EmTaskSystem::SetDelayGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, short delay,
                                 int deferred) {
    for (EmTaskData* data = m_first; data; data = data->next) {
        if (matchGroup(data, group, context, eval)) {
            EmTask task = makeTask(data);
            SetDelay(task, delay, deferred);
        }
    }
}

void EmTaskSystem::SetDelayPriority(unsigned int begin, unsigned int end, unsigned int group, short delay,
                                    int deferred) {
    EmTaskData* data = m_first;
    while (data && data->priority < begin) data = data->next;
    for (; data && data->priority < end; data = data->next) {
        if (data->group & group) {
            EmTask task = makeTask(data);
            SetDelay(task, delay, deferred);
        }
    }
}

void EmTaskSystem::Flush() { (this->*m_flush)(); }

void EmTaskSystem::FlushGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int update) {
    (this->*m_flush_group)(group, context, eval, update);
}

void EmTaskSystem::GetInfo(EmTaskSystemInfo* info) const {
    if (m_active && info) {
        info->name = m_name;
        info->handle = m_handle;
        info->task_count = m_count;
        info->capacity = m_capacity;
        info->system_work_size = m_system_work_size;
        info->work_size = m_work_size;
        info->time = m_time;
        info->max_time = m_max_time;
    }
}

static inline const char* findOwner(unsigned int group) {
    const EmTaskManager& manager = EmTaskManager::GetInstance();
    for (int i = 0; i < manager.m_owner_count; ++i) {
        if ((manager.m_owners[i].mask & group) == manager.m_owners[i].mask) return manager.m_owners[i].name;
    }
    return nullptr;
}

void EmTaskSystem::GetTaskInfo(int index, EmTaskInfo* info) {
    if (index < 0 || index >= m_count || !m_active) return;
    const EmTaskData* data = m_first;
    for (int i = 0; i < index; ++i) data = data->next;
    info->name = data->name;
    info->group = data->group;
    info->owner = findOwner(data->group);
    info->context = data->context;
    info->priority = data->priority;
    info->time = data->time;
    info->max_time = data->max_time;
    info->handle = data->handle;
}

// Applies a deferred pause or resume and counts the delay down.
static inline void updateTask(EmTaskData* data) {
    if (data->pause == EmTaskData::kPause_Pausing) data->pause = EmTaskData::kPause_Paused;
    if (data->pause == EmTaskData::kPause_Resuming) data->pause = EmTaskData::kPause_None;
    if (data->pause != EmTaskData::kPause_Paused && data->next_delay) {
        if (data->next_delay > 0) --data->next_delay;
        data->delay = data->next_delay;
    }
}

static inline int isRunnable(const EmTaskData* data) {
    const int pause = data->pause;
    const int valid = data->procedure ? data->procedure->IsValid() : 0;
    if (pause != EmTaskData::kPause_Paused && pause != EmTaskData::kPause_Resuming && valid && data->delay == 0)
        return 1;
    return 0;
}

void EmTaskSystem::flush() {
    if (!m_first) return;
    for (EmTaskData* data = m_first; data; data = data->next) {
        updateTask(data);
        if (isRunnable(data)) {
            EmTask task = makeTask(data);
            data->procedure->Invoke(task);
        }
    }
    collect();
}

void EmTaskSystem::flushProfiled() {
    EmTaskData* data = m_first;
    if (!data) {
        m_time = 0;
        return;
    }
    LARGE_INTEGER begin, end;
    QueryPerformanceCounter(&begin);
    for (; data; data = data->next) {
        updateTask(data);
        runProfiled(data);
    }
    collect();
    QueryPerformanceCounter(&end);
    m_time = end.LowPart - begin.LowPart;
    if (m_time > m_max_time) m_max_time = m_time;
}

void EmTaskSystem::flushGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int update) {
    if (!m_first) return;
    for (EmTaskData* data = m_first; data; data = data->next) {
        if (matchGroup(data, group, context, eval)) {
            if (update) updateTask(data);
            if (isRunnable(data)) {
                EmTask task = makeTask(data);
                data->procedure->Invoke(task);
            }
        }
    }
    collect();
}

void EmTaskSystem::flushGroupProfiled(unsigned int group, unsigned int context, EmTaskGroupEval eval, int update) {
    EmTaskData* data = m_first;
    if (!data) {
        m_time = 0;
        return;
    }
    LARGE_INTEGER begin, end;
    QueryPerformanceCounter(&begin);
    for (; data; data = data->next) {
        if (matchGroup(data, group, context, eval)) {
            if (update) updateTask(data);
            runProfiled(data);
        }
    }
    collect();
    QueryPerformanceCounter(&end);
    m_time = end.LowPart - begin.LowPart;
    if (m_time > m_max_time) m_max_time = m_time;
}

void EmTaskSystem::runProfiled(EmTaskData* data) {
    if (isRunnable(data)) {
        LARGE_INTEGER begin, end;
        QueryPerformanceCounter(&begin);
        EmTask task = makeTask(data);
        data->procedure->Invoke(task);
        QueryPerformanceCounter(&end);
        data->time = end.LowPart - begin.LowPart;
    } else {
        data->time = 0;
    }
    if (data->time > data->max_time) data->max_time = data->time;
}

// Returns released tasks to the free list.
void EmTaskSystem::collect() {
    for (EmTaskData* data = m_first; data;) {
        EmTaskData* next = data->next;
        if (data->state == EmTaskData::kState_Released && m_count > 0) {
            if (data->prev)
                data->prev->next = data->next;
            else
                m_first = data->next;
            if (data->next)
                data->next->prev = data->prev;
            else
                m_last = data->prev;
            ++data->serial;
            --m_count;
            m_free_tasks[m_count] = data;
        }
        data = next;
    }
}

// ---- interface ----

IEmTaskSystem* IEmTaskSystem::Instantiate(const char*, int, const char*, const void* desc) {
    return EmTaskManager::GetInstance().Create(static_cast<const EmTaskSystemDesc*>(desc));
}

void IEmTaskSystem::SetTaskOwnerList(const EmTaskOwnerInfo* owners, int count) {
    if (count < 0) return;
    EmTaskManager& manager = EmTaskManager::GetInstance();
    manager.m_owners = owners;
    manager.m_owner_count = count;
}

int IEmTaskSystem::GetTaskSystemCount() { return EmTaskManager::GetInstance().m_count; }

unsigned int IEmTaskSystem::GetTaskSystemHandle(int index) {
    if (index >= 0 && index < EmTaskManager::GetInstance().m_count) {
        const EmTaskSystem* system = EmTaskManager::GetInstance().m_first;
        if (system) {
            for (int i = 0; i < index; ++i) system = system->m_next;
            if (system) return system->m_handle;
        }
    }
    return 0;
}

void IEmTaskSystem::GetTaskSystemInfo(unsigned int handle, EmTaskSystemInfo* info) {
    if (!info) return;
    memset(info, 0, sizeof(*info));
    const EmTaskSystem* system = EmTaskManager::GetInstance().GetSystem(handle);
    if (system) system->GetInfo(info);
}

void IEmTaskSystem::GetTaskInfo(unsigned int handle, int index, EmTaskInfo* info) {
    if (!info) return;
    memset(info, 0, sizeof(*info));
    EmTaskSystem* system = EmTaskManager::GetInstance().GetSystem(handle);
    if (system) system->GetTaskInfo(index, info);
}

// On its own at 0x1800835c0 and expanded in the members below, like the constructor
// (0x180016d00) in CreateTask and IEmTaskSystem::CancelDelay (0x1800836f0) in
// EmTask::CancelDelay (0x180083550). The other members are called.
inline IEmTaskSystem* EmTask::getTaskSystem() {
    if (!m_data) return 0;
    const int handle = EmTaskManager::GetInstance().GetSystemHandle(*this);
    return EmTaskManager::GetInstance().GetSystem(handle);
}

void EmTask::Release() {
    if (IEmTaskSystem* system = getTaskSystem()) system->ReleaseTask(*this);
    m_data = 0;
}

void EmTask::SetName(const char* name) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetTaskName(*this, name);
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

void EmTask::SetDelay(short delay, int deferred) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetDelay(*this, delay, deferred);
}

// GUESS: the flag is ignored; the original always passes 1.
void EmTask::CancelDelay(int) {
    if (IEmTaskSystem* system = getTaskSystem()) system->CancelDelay(*this, 1);
}

void EmTask::setProcedure(IEmTaskFunctor* functor) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetProcedureFunctor(*this, functor);
}

void EmTask::setDestructor(IEmTaskFunctor* functor) {
    if (IEmTaskSystem* system = getTaskSystem()) system->SetDestructorFunctor(*this, functor);
}

// ---- callbacks ----

class EmTaskFunctor : public IEmTaskFunctor {
public:
    typedef void (*Function)(EmTask& task);

    explicit EmTaskFunctor(Function function) : m_function(function) {}
    virtual void Invoke(EmTask& task) override {
        if (IsValid()) m_function(task);
    }
    virtual int IsValid() const override { return m_function != nullptr; }

private:
    Function m_function;  // 0x08
};

void EmTask::SetProcedure(void (*procedure)(EmTask& task)) {
    IEmTaskFunctor* functor = nullptr;
    if (procedure) functor = XG_NEW EmTaskFunctor(procedure);
    setProcedure(functor);
}

void EmTask::SetDestructor(void (*destructor)(EmTask& task)) {
    IEmTaskFunctor* functor = nullptr;
    if (destructor) functor = XG_NEW EmTaskFunctor(destructor);
    setDestructor(functor);
}

void IEmTaskSystem::SetProcedure(EmTask& task, void (*procedure)(EmTask& task)) {
    if (procedure)
        SetProcedureFunctor(task, XG_NEW EmTaskFunctor(procedure));
    else
        SetProcedureFunctor(task, nullptr);
}

void IEmTaskSystem::SetDestructor(EmTask& task, void (*destructor)(EmTask& task)) {
    if (destructor)
        SetDestructorFunctor(task, XG_NEW EmTaskFunctor(destructor));
    else
        SetDestructorFunctor(task, nullptr);
}

inline void IEmTaskSystem::CancelDelay(EmTask& task, int deferred) { SetDelay(task, 0, deferred); }

void IEmTaskSystem::CancelDelayGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred) {
    SetDelayGroup(group, context, eval, 0, deferred);
}

void IEmTaskSystem::CancelDelayPriority(unsigned int begin, unsigned int end, unsigned int group, int deferred) {
    SetDelayPriority(begin, end, group, 0, deferred);
}

}  // namespace Eva
}  // namespace XG
