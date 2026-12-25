#include <string.h>
#include "Eva/EmFileImpl.h"
#include "XG/Heap.h"
#include <algorithm>
#include <string>

namespace XG {
namespace Eva {

namespace {

struct ReplaceSlash {
    char operator()(char c) const {
        return c == '\\' ? '/' : c;
    }
};

}  // namespace

IEmFile::IEmFile() {}

IEmFile::~IEmFile() {}

void IEmFile::Uninstantiate() {
    delete this;
}

IEmFile* IEmFile::Instantiate(const char* file, int line, const char* name, void*) {
    return new (XG::g_heap.Alloc(sizeof(EmFile), 16, file, line, name)) EmFile();
}

int IEmFile::TryOpen(const char* path, unsigned int flags) {
    char out_path[256];
    return SearchFile(path, out_path, flags);
}

int IEmFile::SearchFile(const char* path, char* out_path, unsigned int flags) {
    std::string normalized;
    {
        std::string src(path);
        normalized = src;
        std::transform(src.begin(), src.end(), normalized.begin(), ReplaceSlash());
    }
    int found = 0;
    IEmFileHandle* handle = IEmFileHandle::Open(normalized.c_str(), IEmFileHandle::kMode_Read, flags, out_path);
    if (handle) {
        if (!handle->IsError()) {
            found = 1;
        }
        handle->Close();
        delete handle;
    }
    return found;
}

int IEmFile::IsError() const {
    if (GetStatus() == -1 || GetError() != 0) {
        return 1;
    }
    return 0;
}

int IEmFile::IsComplete() const {
    return GetStatus() == 6;
}

void EmFile::ReportError() {
    if (!(m_flags & FLAG_QUIET)) EmFileSystemImpl::GetInstance()->SetLastError(m_error);
}

EmFile::EmFile()
    : m_name(), m_handle(nullptr), m_status(STATUS_NONE), m_error(0), m_buffer(nullptr), m_flags(ACCESS_MASK),
      m_size(0), m_processed(0), m_stream(nullptr), m_user_buffer(nullptr), m_user_size(0) {
    SetName(nullptr);
}

int EmFile::Load(const char* name, unsigned int flags, void* buffer, __int64 size) {
    if (size < 0) return 0;
    Close();
    m_user_buffer = buffer;
    m_user_size = size;
    if (!Open(name, flags & 0xffff)) {
        ReportError();
        return 0;
    }
    m_status = STATUS_READY;
    for (;;) {
        if (m_handle && !m_handle->IsError()) {
            const unsigned int access = m_flags & ACCESS_MASK;
            if (access == ACCESS_READ) Read(nullptr);
            else if (access == ACCESS_WRITE) Write(nullptr);
        }
        if (m_status == STATUS_DONE) break;
        if (m_status == STATUS_RUNNING) continue;
        if (IsError()) ReportError();
        CloseHandle();
        return 0;
    }
    CloseHandle();
    return 1;
}

int EmFile::Save(const char* name, const void* data, __int64 size) {
    Close();
    if (!Open(name, ACCESS_WRITE)) {
        ReportError();
        return 0;
    }
    m_status = STATUS_READY;
    m_buffer = static_cast<unsigned char*>(const_cast<void*>(data));
    m_size = size;
    for (;;) {
        Process();
        if (m_status == STATUS_DONE) break;
        if (m_status == STATUS_RUNNING) continue;
        if (IsError()) ReportError();
        CloseHandle();
        return 0;
    }
    CloseHandle();
    return 1;
}

__int64 EmFile::GetSize() const {
    switch (m_status) {
    case STATUS_READY:
    case STATUS_RUNNING:
    case 5:
    case STATUS_DONE:
        return m_size;
    }
    return -1;
}

int EmFile::GetError() const {
    int error = m_error;
    if (GetStatus() == STATUS_FAILED && error == 0) error = -1;
    return error;
}

int EmFile::Open(const char* name, unsigned int flags) {
    CloseHandle();
    if (!name || !*name) return 0;
    SetName(name);
    m_flags = flags;
    const unsigned int access = flags & ACCESS_MASK;
    IEmFileHandle::Mode mode;
    if (access == ACCESS_READ) {
        mode = IEmFileHandle::kMode_Read;
    } else if (access == ACCESS_WRITE) {
        mode = IEmFileHandle::kMode_Write;
    } else {
        m_status = STATUS_FAILED;
        m_error = ERROR_BAD_ACCESS;
        return 0;
    }
    m_handle = IEmFileHandle::Open(m_name, mode, flags, nullptr);
    if (m_handle) {
        if (m_handle->IsError()) m_status = STATUS_FAILED;
        m_error = m_handle->GetError();
    } else {
        m_status = STATUS_FAILED;
        m_error = ERROR_NOT_OPENED;
    }
    if (IsError()) {
        m_flags &= ~FLAG_KNOWN_SIZE;
        return 0;
    }
    if (access == ACCESS_READ && !(m_flags & FLAG_KNOWN_SIZE)) {
        if (!(m_flags & FLAG_UNPACK) || !OpenPacked()) m_size = m_handle ? m_handle->GetSize() : 0;
    }
    if (IsError()) return 0;
    if (m_flags & FLAG_KNOWN_SIZE) {
        m_status = STATUS_READY;
    } else {
        m_status = STATUS_OPENED;
        m_flags |= FLAG_KNOWN_SIZE;
    }
    return 1;
}

int EmFile::CloseHandle() {
    if (m_handle) {
        m_handle->Close();
        delete m_handle;
        m_handle = nullptr;
    }
    return 1;
}

void EmFile::Reset() {
    m_handle = nullptr;
    m_status = STATUS_NONE;
    m_error = 0;
    m_buffer = nullptr;
    m_flags = ACCESS_MASK;
    m_size = 0;
    m_processed = 0;
    m_stream = nullptr;
    m_user_buffer = nullptr;
    m_user_size = 0;
    SetName(nullptr);
}

void EmFile::SetName(const char* name) {
    if (name) {
        std::string lower;
        {
            std::string text(name);
            lower = text;
            ToLowerCase(&*text.begin(), &*text.end(), &*lower.begin());
        }
        memset(m_name, 0, sizeof(m_name));
        strncpy(m_name, lower.c_str(), sizeof(m_name) - 1);
    } else {
        m_name[0] = '\0';
    }
}

int EmFile::Read(unsigned int* size) {
    if (!m_buffer) {
        AllocateBuffer();
        if (!m_buffer) {
            if (size) *size = 0;
            CloseHandle();
            return m_status;
        }
        m_status = STATUS_RUNNING;
        if (m_stream) {
            m_stream->next_out = m_buffer;
            m_stream->avail_out = static_cast<unsigned int>(m_size);
        }
    }
    if (m_stream) return Unpack(size);

    unsigned int block = static_cast<unsigned int>(min(m_size - m_processed, 0xffffffffLL));
    if (size) block = min(*size, block);
    unsigned char* output = m_buffer + m_processed;
    m_handle->Seek(m_processed);
    if (!m_handle->Read(output, &block)) {
        m_status = STATUS_FAILED;
        m_error = m_handle->GetError();
    } else {
        m_processed += block;
        if (m_size <= m_processed) m_status = STATUS_DONE;
        else m_status = STATUS_RUNNING;
    }
    if (size) *size = block;
    return m_status;
}

int EmFile::Write(unsigned int* size) {
    if (!m_buffer) {
        if (size) *size = 0;
        m_status = STATUS_FAILED;
        m_error = ERROR_NO_BUFFER;
        return m_status;
    }
    unsigned int block = static_cast<unsigned int>(min(m_size - m_processed, 0xffffffffLL));
    if (size) block = min(block, *size);
    const unsigned char* data = m_buffer + m_processed;
    m_handle->Seek(m_processed);
    if (!m_handle->Write(data, &block)) {
        m_status = STATUS_FAILED;
        m_error = m_handle->GetError();
    } else {
        m_processed += block;
        if (m_size <= m_processed) m_status = STATUS_DONE;
        else m_status = STATUS_RUNNING;
    }
    if (size) *size = block;
    return m_status;
}

EmPooledFile::EmPooledFile() : m_owners(0) {}

EmPooledFile::~EmPooledFile() { m_owners = 0; }

int EmPooledFile::Close() {
    if (--m_owners <= 0) {
        EmFile::Close();
        m_owners = 0;
    }
    return 1;
}

int EmPooledFile::Open(const char* name, unsigned int flags) {
    m_owners = 1;
    if (!EmFile::Open(name, flags)) return 0;
    m_status = STATUS_READY;
    return 1;
}

void EmPooledFile::Reset() {
    EmFile::Reset();
    m_owners = 0;
}

EmFileRequest::EmFileRequest() : m_name(), m_callback(nullptr), m_lock(0) { Reset(); }

EmFileRequest::~EmFileRequest() { Reset(); }

int EmFileRequest::Close() { return EmFileSystemImpl::GetInstance()->Release(this); }

int EmFileRequest::GetStatus() const {
    if (static_cast<IEmFileSystem*>(EmFileSystemImpl::GetInstance())->GetLastError() == EmFileSystemImpl::ERROR_DEVICE) {
        return EmFile::STATUS_FAILED;
    }
    return m_file ? m_file->GetStatus() : 0;
}

int EmFileRequest::GetError() const {
    int error = 0;
    if (m_file) error = m_file->GetError();
    if (static_cast<IEmFileSystem*>(EmFileSystemImpl::GetInstance())->GetLastError() == EmFileSystemImpl::ERROR_DEVICE) {
        if (error == 0) error = -1;
    }
    return error;
}

void EmFileRequest::Reset() {
    m_file = nullptr;
    m_flags = EmFile::ACCESS_MASK;
    m_buffer = nullptr;
    m_size = 0;
    m_unk128 = 0;
    delete m_callback;
    m_callback = nullptr;
    m_previous = nullptr;
    m_next = nullptr;
    SetName(nullptr);
}

void EmFileRequest::SetName(const char* name) {
    if (name) {
        std::string lower;
        {
            std::string text(name);
            lower = text;
            ToLowerCase(&*text.begin(), &*text.end(), &*lower.begin());
        }
        memset(m_name, 0, sizeof(m_name));
        strncpy(m_name, lower.c_str(), sizeof(m_name) - 1);
    } else {
        m_name[0] = '\0';
    }
}

}  // namespace Eva
}  // namespace XG
