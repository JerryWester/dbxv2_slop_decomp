#include "XG/TextBuffer.h"
#include "XG/Heap.h"
#include <windows.h>
#include <deque>
#include <string>

namespace XG {

namespace {

class ScopedCriticalSection {
public:
    explicit ScopedCriticalSection(CRITICAL_SECTION* cs) : m_cs(cs) {
        EnterCriticalSection(m_cs);
    }
    ~ScopedCriticalSection() {
        LeaveCriticalSection(m_cs);
    }

private:
    CRITICAL_SECTION* m_cs;
};

}  // namespace

struct TextBuffer::Impl {
    std::deque<std::string> lines;  // +0x00 (size 0x28)
    unsigned int max_lines;         // +0x28
};

static_assert(sizeof(TextBuffer) == 0x30, "TextBuffer size");

TextBuffer::TextBuffer(unsigned int max_lines) : m_impl(nullptr) {
    static_assert(sizeof(TextBuffer::Impl) == 0x30, "TextBuffer::Impl size");
    InitializeCriticalSectionAndSpinCount(reinterpret_cast<CRITICAL_SECTION*>(m_lock), 0);
    m_impl = XG_NEW Impl();
    m_impl->max_lines = max_lines;
}

TextBuffer::~TextBuffer() {
    if (m_impl) {
        delete m_impl;
    }
    DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_lock));
}

void TextBuffer::Clear() {
    ScopedCriticalSection lock(reinterpret_cast<CRITICAL_SECTION*>(m_lock));
    m_impl->lines.clear();
}

unsigned int TextBuffer::GetLineNum() const {
    ScopedCriticalSection lock(reinterpret_cast<CRITICAL_SECTION*>(m_lock));
    return static_cast<unsigned int>(m_impl->lines.size());
}

const char* TextBuffer::GetLine(unsigned int index) const {
    ScopedCriticalSection lock(reinterpret_cast<CRITICAL_SECTION*>(m_lock));
    return m_impl->lines[index].c_str();
}

void TextBuffer::WriteString(const char* text) {
    ScopedCriticalSection lock(reinterpret_cast<CRITICAL_SECTION*>(m_lock));
    if (m_impl->lines.size() >= m_impl->max_lines) {
        m_impl->lines.pop_front();
    }
    std::string str(text);
    m_impl->lines.push_back(str);
}

}  // namespace XG
