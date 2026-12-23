#pragma once
// The inside of XG::TextBuffer, for xgcore only. Clear and the
// destructor are expanded in Log/Manager.cpp (0x1800d4330, 0x1800d46e0), so they
// are inline here; the class still exports them.
#include "XG/Monitor.h"
#include "XG/TextBuffer.h"
#include <windows.h>
#include <deque>
#include <string>

namespace XG {

// GUESS: name.
class ScopedCriticalSection {
public:
    explicit ScopedCriticalSection(Monitor& monitor) : m_cs(reinterpret_cast<CRITICAL_SECTION*>(&monitor)) {
        EnterCriticalSection(m_cs);
    }
    ~ScopedCriticalSection() { LeaveCriticalSection(m_cs); }

private:
    CRITICAL_SECTION* m_cs;
};

struct TextBuffer::Impl {
    void Clear();  // GUESS: name

    std::deque<std::string> lines;  // +0x00 (size 0x28)
    unsigned int max_lines;         // +0x28
};

inline TextBuffer::~TextBuffer() {
    delete m_impl;
    DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_lock));
}

inline void TextBuffer::Clear() {
    ScopedCriticalSection lock(reinterpret_cast<Monitor&>(m_lock));
    m_impl->Clear();
}

}  // namespace XG
