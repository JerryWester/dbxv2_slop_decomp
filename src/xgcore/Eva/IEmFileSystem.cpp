#include "Eva/EmFileArchive.h"
#include "Eva/EmFileImpl.h"
#include "XG/HeapManager.h"

#include <string.h>
#include <windows.h>

extern "C" unsigned long crc32(unsigned long crc, const unsigned char* buf, unsigned int len);  // sub_180008f20

namespace XG {
namespace Eva {

extern char g_default_path[0x100];         // dat_1805c2bd0
extern CRITICAL_SECTION g_path_list_lock;  // dat_1805d2dc8
extern IEmFilePathList* g_path_list;       // dat_1805c2cd0

IEmFileSystem* IEmFileSystem::Instantiate(const char*, int, const char*) { return EmFileSystemImpl::GetInstance(); }

static inline void initializeFileSystem(const EmFileSystemCaps* caps, EmFileSystemImpl* filesystem) {
    filesystem->Initialize(caps);
}

void IEmFileSystem::Initialize(const EmFileSystemCaps* caps) {
    initializeFileSystem(caps, EmFileSystemImpl::GetInstance());
}

void IEmFileSystem::Finalize() { EmFileSystemImpl::GetInstance()->Finalize(); }

void IEmFileSystem::SetDefaultPath(const char* path) { EmFileSystemImpl::SetDefaultPath(path); }

IEmFilePathList* IEmFileSystem::SetPathList(IEmFilePathList* list) {
    EnterCriticalSection(&g_path_list_lock);
    IEmFilePathList* old = g_path_list;
    g_path_list = list;
    LeaveCriticalSection(&g_path_list_lock);
    return old;
}

unsigned int IEmFileSystem::CalcCRC(const void* data, int size) {
    if (!data || size <= 0) return (unsigned int)-1;
    return crc32(0, static_cast<const unsigned char*>(data), size);
}

void IEmFileSystem::GetEntryInfo(int index, EmEntryInfo& info) {
    EmFileSystemImpl::GetInstance()->GetEntryInfo(index, info);
}

EmEntryInfo IEmFileSystem::GetEntryInfo(int index) {
    EmEntryInfo info;
    EmFileSystemImpl::GetInstance()->GetEntryInfo(index, info);
    return info;
}

void IEmFileSystem::GetFileInfo(int index, EmFileInfo& info) {
    EmFileSystemImpl::GetInstance()->GetFileInfo(index, info);
}

EmFileInfo IEmFileSystem::GetFileInfo(int index) {
    EmFileInfo info;
    EmFileSystemImpl::GetInstance()->GetFileInfo(index, info);
    return info;
}

void IEmFileSystem::GetArchiveInfo(std::vector<EmArchiveInfo>& info) {
    EmFileSystemImpl::GetInstance()->m_archives->GetInfo(info);
}

void IEmFileSystem::GetBaseFileName(const char* path, char* out, unsigned int size) {
    if (!path || !out) return;
    memset(out, 0, size);
    std::string name(path);
    std::string::size_type pos = name.rfind('\\');
    if (pos != std::string::npos && pos < name.length()) {
        strncpy(out, name.substr(pos + 1).c_str(), size);
    }
}

// On its own at 0x1800281e0 and expanded in ~EmFileSystemImpl.
inline IEmFileSystem::~IEmFileSystem() {}

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags, void* buffer, __int64 size,
                             EmFileCallback callback) {
    EmFileCallbackObj* obj = XG_NEW EmFileCallbackObj(callback);
    if (!obj) return nullptr;
    IEmFile* file = LoadFile(name, flags, buffer, size, obj);
    if (!file) delete obj;
    return file;
}

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags) { return Load(name, flags, nullptr, 0, nullptr); }

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags, EmFileCallback callback) {
    return Load(name, flags, nullptr, 0, callback);
}

IEmFile* IEmFileSystem::Load(const char* name, EmFileCallback callback) {
    return Load(name, LOAD_DEFAULT, nullptr, 0, callback);
}

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags, void* buffer, __int64 size) {
    return Load(name, flags, buffer, size, nullptr);
}

IEmFile* IEmFileSystem::Load(const char* name, void* buffer, __int64 size) {
    return Load(name, LOAD_DEFAULT, buffer, size, nullptr);
}

template class EmThreadMethodTask<EmFileSystemImpl>;

EmFileSystemImpl::EmFileSystemImpl()
    : m_file_lock(0), m_request_lock(0), m_order_lock(0), m_active_lock(0), m_queue_lock(0) {
    m_files = nullptr;
    m_free_files = nullptr;
    m_requests = nullptr;
    m_free_requests = nullptr;
    m_orders = nullptr;
    m_free_orders = nullptr;
    m_open_files = 0;
    m_max_files = 0;
    m_used_requests = 0;
    m_next_free_request = 0;
    m_last_free_request = 0;
    m_max_requests = 0;
    m_used_orders = 0;
    m_max_orders = 0;
    m_first_request = nullptr;
    m_last_request = nullptr;
    m_first_order = nullptr;
    m_last_order = nullptr;
    m_running = 0;
    m_unk7c = 0;
    m_paused = 0;
    m_unk84 = 0;
    m_unk88 = 0;
    m_step_size = 0x200000;
    m_total_size = 0;
    m_processed_size = 0;
    m_unka0 = 0;
    m_last_error = 0;
    m_archives = nullptr;
    m_thread = nullptr;
}

EmFileSystemImpl::~EmFileSystemImpl() {}

EmFileSystemImpl* EmFileSystemImpl::GetInstance() {
    static EmFileSystemImpl s_instance;
    return &s_instance;
}

IEmFile* EmFileSystemImpl::LoadFile(const char* name, unsigned int flags, void* buffer, __int64 size,
                                    EmFileCallbackBase* callback) {
    if (!name || !*name) return nullptr;
    EmFileRequest* request = TakeRequest();
    if (!request) return nullptr;
    EmFileOrder* order = TakeOrder();
    if (!order) {
        ReturnRequest(request);
        return nullptr;
    }
    order->m_request = request;
    order->m_type = EmFileOrder::ORDER_LOAD;
    order->m_previous = nullptr;
    order->m_next = nullptr;
    request->SetName(name);
    request->m_flags = flags & 0xffff;
    request->m_buffer = buffer;
    request->m_size = size;
    request->SetCallback(callback);
    PushOrder(order);
    return request;
}

IEmFile* EmFileSystemImpl::SaveFile(const char* name, const void* data, __int64 size, unsigned int flags) {
    EmFileRequest* request = TakeRequest();
    if (!request) return nullptr;
    EmFileOrder* order = TakeOrder();
    if (!order) {
        ReturnRequest(request);
        return nullptr;
    }
    order->m_type = EmFileOrder::ORDER_SAVE;
    order->m_request = request;
    order->m_previous = nullptr;
    order->m_next = nullptr;
    request->SetName(name);
    request->SetCallback(nullptr);
    request->m_buffer = const_cast<void*>(data);
    request->m_size = size;
    request->m_flags = (flags & (EmFile::FLAG_QUIET | EmFileRequest::PRIORITY_MASK)) | EmFile::ACCESS_WRITE;
    PushOrder(order);
    return request;
}

int EmFileSystemImpl::Release(EmFileRequest* request) {
    if (!request) return 0;
    EmFileOrder* order = TakeOrder();
    if (!order) return 0;
    request->SetCallback(nullptr);
    order->m_type = EmFileOrder::ORDER_RELEASE;
    order->m_request = request;
    order->m_next = nullptr;
    order->m_previous = nullptr;
    PushOrder(order);
    return 1;
}

void EmFileSystemImpl::AddArchive(const char* path, const char* directory) {
    if (m_archives) m_archives->Add(path, directory);
}

void EmFileSystemImpl::RemoveArchive(const char* path) {
    if (m_archives) m_archives->Remove(path);
}

void EmFileSystemImpl::UpdateProgress() {
    EmScopedLock lock(m_active_lock);
    m_total_size = 0;
    m_processed_size = 0;
    for (EmFileRequest* request = m_first_request; request; request = request->m_next) {
        if (request->m_file) {
            m_total_size += request->m_file->m_size;
            m_processed_size += request->m_file->m_processed;
        }
    }
}

// Cuts a backslash at the end and gives the length.
static size_t trimPath(std::string& path) {
    if (path.length() == 0) return 0;
    if (path[path.length() - 1] == '\\') path = path.substr(0, path.length() - 1);
    return path.length();
}

void EmFileSystemImpl::SetDefaultPath(const char* path) {
    if (path) {
        std::string directory;
        {
            std::string text(path);
            directory = text;
            ToBackslashes(&*text.begin(), &*text.end(), &*directory.begin());
        }
        trimPath(directory);
        memset(g_default_path, 0, sizeof(g_default_path));
        strncpy(g_default_path, directory.c_str(), sizeof(g_default_path) - 1);
    } else {
        g_default_path[0] = '\0';
    }
}

void EmFileSystemImpl::GetEntryInfo(int index, EmEntryInfo& info) {
    EmScopedLock lock(m_request_lock);
    if (index >= 0 && index < m_max_requests) m_requests[index].GetInfo(info);
}

void EmFileSystemImpl::GetFileInfo(int index, EmFileInfo& info) {
    EmScopedLock lock(m_file_lock);
    if (index >= 0 && index < m_max_files) m_files[index].GetInfo(info);
}

EmPooledFile* EmFileSystemImpl::FindSharedFile(EmFileRequest* request) {
    if (!(request->m_flags & EmFile::FLAG_SHARED)) return nullptr;
    EmScopedLock lock(m_file_lock);
    EmPooledFile* found = nullptr;
    for (int i = 0; i < m_max_files; ++i) {
        EmPooledFile* file = &m_files[i];
        if ((file->m_flags & EmFile::FLAG_SHARED) && _stricmp(request->m_name, file->m_name) == 0) {
            found = file;
            break;
        }
    }
    return found;
}

EmFileRequest* EmFileSystemImpl::TakeRequest() {
    EmScopedLock lock(m_request_lock);
    if (m_used_requests >= m_max_requests) return nullptr;
    EmFileRequest* request = m_free_requests[m_next_free_request];
    ++m_used_requests;
    ++m_next_free_request;
    if (m_next_free_request >= m_max_requests) m_next_free_request = 0;
    request->m_used = 1;
    return request;
}

// Opens the file of a request, or takes the one that is already there.
void EmFileSystemImpl::OpenFile(EmFileRequest* request) {
    EmPooledFile* file = request->m_file;
    if (!file) {
        request->m_file = FindSharedFile(request);
        if (request->m_file) {
            ++request->m_file->m_owners;
            m_total_size += request->m_file->m_size;
            m_processed_size += request->m_file->m_processed;
            return;
        }
        if (m_open_files >= m_max_files) {
            file = nullptr;
        } else {
            EmScopedLock lock(m_file_lock);
            file = m_free_files[m_open_files++];
        }
        request->m_file = file;
        if (!file) return;
        file->Open(request->m_name, request->m_flags);
        if ((request->m_flags & EmFile::ACCESS_MASK) == EmFile::ACCESS_WRITE) {
            request->m_file->m_buffer = static_cast<unsigned char*>(request->m_buffer);
            request->m_file->m_size = request->m_size;
        } else if (request->m_buffer) {
            request->m_file->m_user_buffer = request->m_buffer;
            request->m_file->m_user_size = request->m_size;
        }
        m_total_size += request->m_file->m_size;
        m_processed_size += request->m_file->m_processed;
        return;
    }
    if (file->m_status != EmFile::STATUS_FAILED && file->m_status != EmFile::STATUS_READY &&
        file->m_status != EmFile::STATUS_RUNNING) {
        return;
    }
    if (file->m_handle && file->m_handle->GetError() == 0) return;
    file->m_status = EmFile::STATUS_READY;
    file->EmFile::Open(file->m_name, file->m_flags);
}

void EmFileSystemImpl::RemoveRequest(EmFileRequest* request) {
    EmScopedLock lock(m_active_lock);
    EmPooledFile* file = request->m_file;
    if (file) {
        if (file->GetStatus() != EmFile::STATUS_DONE) {
            m_total_size -= file->m_size;
            m_processed_size -= file->m_processed;
        }
        file->Close();
        if (file->m_owners <= 0) ReturnFile(file);
        request->m_file = nullptr;
    }
    if (request->m_previous) request->m_previous->m_next = request->m_next;
    else if (m_first_request == request) m_first_request = request->m_next;
    if (request->m_next) request->m_next->m_previous = request->m_previous;
    else if (m_last_request == request) m_last_request = request->m_previous;
    request->m_next = nullptr;
    request->m_previous = nullptr;
    ReturnRequest(request);
}

void EmFileSystemImpl::ReturnRequest(EmFileRequest* request) {
    if (!request->m_used) return;
    EmScopedLock lock(m_request_lock);
    if (m_used_requests > 0) {
        request->Reset();
        m_free_requests[m_last_free_request] = request;
        ++m_last_free_request;
        --m_used_requests;
        if (m_last_free_request >= m_max_requests) m_last_free_request = 0;
    }
}

// Low and normal requests keep their order; they go behind the ones that shall be
// first and before the ones that shall be last.
void EmFileSystemImpl::InsertRequest(EmFileRequest* request) {
    EmScopedLock lock(m_active_lock);
    const unsigned int priority = request->m_flags & EmFileRequest::PRIORITY_MASK;
    switch (priority) {
    case EmFileRequest::PRIORITY_LOW:
    case EmFileRequest::PRIORITY_NORMAL:
        for (EmFileRequest* it = m_first_request; it; it = it->m_next) {
            const unsigned int other = it->m_flags & EmFileRequest::PRIORITY_MASK;
            if (other == EmFileRequest::PRIORITY_FIRST) continue;
            if (other == EmFileRequest::PRIORITY_LAST || other > priority) {
                if (it->m_previous) it->m_previous->m_next = request;
                else m_first_request = request;
                request->m_previous = it->m_previous;
                it->m_previous = request;
                request->m_next = it;
                return;
            }
        }
    case EmFileRequest::PRIORITY_LAST:
        if (m_last_request) m_last_request->m_next = request;
        else m_first_request = request;
        request->m_previous = m_last_request;
        m_last_request = request;
        break;
    case EmFileRequest::PRIORITY_FIRST:
        if (m_first_request) m_first_request->m_previous = request;
        else m_last_request = request;
        request->m_next = m_first_request;
        m_first_request = request;
        break;
    }
}

EmFileOrder* EmFileSystemImpl::TakeOrder() {
    EmScopedLock lock(m_order_lock);
    if (m_used_orders >= m_max_orders) return nullptr;
    return m_free_orders[m_used_orders++];
}

void EmFileSystemImpl::PushOrder(EmFileOrder* order) {
    EmScopedLock lock(m_queue_lock);
    if (m_last_order) {
        order->m_previous = m_last_order;
        m_last_order->m_next = order;
    } else {
        order->m_previous = nullptr;
        m_first_order = order;
    }
    order->m_next = nullptr;
    m_last_order = order;
}

void EmFileSystemImpl::ExecuteOrders(EmFileOrder* order) {
    while (order) {
        EmFileRequest* request = order->m_request;
        switch (order->m_type) {
        case EmFileOrder::ORDER_LOAD:
        case EmFileOrder::ORDER_SAVE:
            InsertRequest(request);
            break;
        case EmFileOrder::ORDER_RELEASE:
            RemoveRequest(request);
            break;
        }
        EmFileOrder* next = order->m_next;
        ReturnOrder(order);
        order = next;
    }
}

void EmFileRequest::GetInfo(EmEntryInfo& info) {
    info.m_name = GetName();
    info.m_flags = m_flags;
    info.m_is_used = m_used;
    info.m_is_queued = m_next || m_previous;
    if (m_file) {
        info.m_has_file = 1;
        m_file->GetInfo(info.m_file);
    }
}

void EmFile::GetInfo(EmFileInfo& info) {
    info.m_is_write = 0;
    info.m_name = GetName();
    if (m_flags & ACCESS_WRITE) info.m_is_write = 1;
    info.m_flags = m_flags;
    info.m_status = m_status;
    info.m_error = m_error;
    info.m_size = m_size;
    info.m_processed_size = m_processed;
}

struct EmSlashToBackslash {
    char operator()(char c) const { return c == '/' ? '\\' : c; }
};

char* ToBackslashes(char* first, char* last, char* out) {
    EmSlashToBackslash convert;
    for (; first != last; ++first, ++out) *out = convert(*first);
    return out;
}

// One step of the thread: takes over the new orders and works on the requests from
// the first one on until the step has moved enough bytes.
int EmFileSystemImpl::Process(EmThreadData* data) {
    if (!m_running || data->stop_requested) return 1;
    m_event.Wait();

    EmFileOrder* order;
    {
        EmScopedLock lock(m_queue_lock);
        order = m_first_order;
        m_first_order = nullptr;
        m_last_order = nullptr;
    }
    ExecuteOrders(order);

    EmScopedLock lock(m_active_lock);
    EmFileRequest* request = m_first_request;
    unsigned int done = 0;
    while (request && done < m_step_size && !m_paused && m_running) {
        OpenFile(request);
        EmPooledFile* file = request->m_file;
        if (!file) break;
        const unsigned int size = file->Process(m_step_size - done);
        done += size;
        m_processed_size += request->m_file->m_owners * size;
        switch (file->m_status) {
        case EmFile::STATUS_DONE:
            file->CloseHandle();
            if (request->m_previous) request->m_previous->m_next = request->m_next;
            else if (m_first_request == request) m_first_request = request->m_next;
            if (request->m_next) request->m_next->m_previous = request->m_previous;
            else if (m_last_request == request) m_last_request = request->m_previous;
            request->m_next = nullptr;
            request->m_previous = nullptr;
            request->m_lock.Enter();
            if (request->m_callback) request->m_callback->Invoke(request);
            request->m_lock.Leave();
            request = m_first_request;
            break;
        case EmFile::STATUS_FAILED:
            if (!(file->m_flags & EmFile::FLAG_QUIET)) m_last_error = file->GetError();
            request = request->m_next;
            break;
        }
    }
    return 0;
}

void EmFileSystemImpl::FindFiles(const char* directory, std::vector<EmFoundFile>& files) {
    files.clear();
    if (!directory) return;
    std::string path;
    {
        std::string text(directory);
        path = text;
        ToBackslashes(&*text.begin(), &*text.end(), &*path.begin());
    }
    trimPath(path);
    if (*path.c_str()) path += '\\';
    path += '*';
    WIN32_FIND_DATAA data;
    HANDLE handle = FindFirstFileA(path.c_str(), &data);
    if (handle != INVALID_HANDLE_VALUE) {
        do {
            EmFoundFile file;
            memset(&file, 0, sizeof(file));
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) file.flags |= EmFoundFile::IS_DIRECTORY;
            strncpy(file.name, data.cFileName, sizeof(file.name) - 1);
            files.push_back(file);
        } while (FindNextFileA(handle, &data));
        FindClose(handle);
    }
}

}  // namespace Eva
}  // namespace XG
