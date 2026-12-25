#include <windows.h>
#include "Eva/IEmFile.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

// A file of the operating system, table 0x180352c18. GUESS: every name.
class EmFileHandleWin : public IEmFileHandle {
public:
    ~EmFileHandleWin() override;  // sub_1800b8630

    void Close() override;
    int Read(void* buffer, unsigned int* size) override;
    int Write(const void* data, unsigned int* size) override;
    int Seek(__int64 position) override;
    __int64 GetSize() const override { return m_size; }
    __int64 GetTime() const override { return m_time; }
    int IsError() const override;
    int GetError() const override { return m_error; }

    __int64 m_time;      // 0x08
    int m_error;         // 0x10
    __int64 m_size;      // 0x18
    __int64 m_position;  // 0x20
    int m_mode;          // 0x28 IEmFileHandle::Mode
    HANDLE m_file;       // 0x30
};
static_assert(sizeof(EmFileHandleWin) == 0x38, "EmFileHandleWin size");

IEmFileHandle::IEmFileHandle() {}

IEmFileHandle::~IEmFileHandle() {}

// NON_MATCHING: large Win32/pack-file factory (0x5a5 bytes) allocating derived handle via XG_NEW (#267).
IEmFileHandle* IEmFileHandle::Open(const char* path, Mode mode, unsigned int flags, char* out_path) {
    (void)path;
    (void)mode;
    (void)flags;
    (void)out_path;
    return nullptr;
}

int EmFileHandleWin::IsError() const { return m_error != 0; }

void EmFileHandleWin::Close() {
    if (m_file != INVALID_HANDLE_VALUE) {
        CloseHandle(m_file);
        m_file = INVALID_HANDLE_VALUE;
    }
}

int EmFileHandleWin::Read(void* buffer, unsigned int* size) {
    int result = 0;
    DWORD count = 0;
    if (!IsError() && m_file != INVALID_HANDLE_VALUE && buffer) {
        const unsigned __int64 position = m_position;
        count = static_cast<DWORD>(min(static_cast<__int64>(m_size - position), 0xffffffffLL));
        if (size) count = min(count, *size);
        if (count) {
            OVERLAPPED overlapped = {};
            overlapped.Offset = static_cast<DWORD>(position);
            overlapped.OffsetHigh = static_cast<DWORD>(position >> 32);
            // The original asks for a negative result, which ReadFile never gives.
            if (ReadFile(m_file, buffer, count, &count, &overlapped) < 0) {
                switch (GetLastError()) {
                case ERROR_NOT_READY:
                case ERROR_FILE_INVALID:
                    m_position += count;
                    m_error = ERROR_NOT_THERE;
                    break;
                default:
                    m_position += count;
                    m_error = ERROR_FAILED;
                    break;
                }
            } else {
                m_position += count;
                result = 1;
            }
        }
    }
    if (size) *size = count;
    return result;
}

int EmFileHandleWin::Write(const void* data, unsigned int* size) {
    int result = 0;
    DWORD count = 0;
    if (!IsError() && m_file != INVALID_HANDLE_VALUE && data && size) {
        count = *size;
        if (count) {
            const unsigned __int64 position = m_position;
            OVERLAPPED overlapped = {};
            overlapped.Offset = static_cast<DWORD>(position);
            overlapped.OffsetHigh = static_cast<DWORD>(position >> 32);
            if (WriteFile(m_file, data, count, &count, &overlapped) < 0) {
                switch (GetLastError()) {
                case ERROR_NOT_READY:
                case ERROR_FILE_INVALID:
                    m_error = ERROR_NOT_THERE;
                    break;
                default:
                    m_error = ERROR_FAILED;
                    break;
                }
            } else {
                result = 1;
            }
            m_position += count;
            if (m_size < m_position) m_size = m_position;
            *size = count;
        }
    }
    return result;
}

int EmFileHandleWin::Seek(__int64 position) {
    if (!IsError() && m_file != INVALID_HANDLE_VALUE) {
        if (m_mode == kMode_Read) {
            if (position <= m_size) {
                m_position = position;
                return 1;
            }
        } else {
            m_position = position;
            if (m_size < position) m_size = position;
            return 1;
        }
    }
    return 0;
}

}  // namespace Eva
}  // namespace XG
