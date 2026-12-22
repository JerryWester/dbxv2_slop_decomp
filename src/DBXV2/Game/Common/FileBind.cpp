#include "Game/Common/FileBind.h"
#include <cstring>

// CRI File System. GUESS from the arguments: criFsBinder_BindCpk,
// BindDirectory, GetStatus, SetPriority and Unbind.
extern "C" {
int sub_140a0e4f4(void* binder, void* source, const char* path, void* work, int work_size, unsigned int* id);
int sub_140a0e51c(void* binder, void* source, const char* path, void* work, int work_size, unsigned int* id);
int sub_140a0f2d0(unsigned int id, int* status);
int sub_140a0f938(unsigned int id, int priority);
int sub_140a0fb38(unsigned int id);
}

namespace XG {
namespace Game {
namespace Common {

void sub_1402ab2e0(char* dest, unsigned int size, const char* source);

FileBind::FileBind() {
    m_id = 0;
    m_binder = nullptr;
    std::memset(m_path, 0, sizeof(m_path));
    m_type = 3;
    m_priority = 0;
    m_completed = 0;
    m_failed = 0;
}

FileBind::~FileBind() {
    Clear();
}

void FileBind::Start() {
    if (m_type == 0) {
        sub_140a0e4f4(m_binder, nullptr, m_path, nullptr, 0, &m_id);
    } else {
        sub_140a0e51c(m_binder, nullptr, m_path, nullptr, 0, &m_id);
    }
    sub_140a0f938(m_id, m_priority);
}

const char* FileBind::GetPath() const {
    return m_path;
}

int FileBind::IsCompleted() const {
    return m_completed;
}

int FileBind::IsBinding() const {
    return m_id != 0 && m_failed == 0 && m_completed == 0;
}

int FileBind::IsFailed() const {
    return m_failed;
}

int FileBind::IsIdle() const {
    return !IsBinding() && !IsCompleted();
}

void FileBind::Setup(void* binder, const char* path, int type, int priority) {
    Clear();
    m_binder = binder;
    sub_1402ab2e0(m_path, sizeof(m_path), path);
    m_type = type;
    m_priority = priority;
}

void FileBind::Clear() {
    m_binder = nullptr;
    if (m_id != 0) {
        sub_140a0fb38(m_id);
        m_id = 0;
    }
    std::memset(m_path, 0, sizeof(m_path));
    m_type = 3;
    m_priority = 0;
    m_completed = 0;
    m_failed = 0;
}

void FileBind::Update() {
    if (IsBinding()) {
        int status;
        sub_140a0f2d0(m_id, &status);
        if (status == 2) {  // complete
            m_completed = 1;
        } else if (status == 5 || status == 6) {  // invalid, error
            m_failed = 1;
        }
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
