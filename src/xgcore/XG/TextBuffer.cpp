#include "XG/TextBufferImpl.h"
#include "XG/Heap.h"

namespace XG {

static_assert(sizeof(TextBuffer) == 0x30, "TextBuffer size");

TextBuffer::TextBuffer(unsigned int max_lines) : m_impl(nullptr) {
    static_assert(sizeof(TextBuffer::Impl) == 0x30, "TextBuffer::Impl size");
    InitializeCriticalSectionAndSpinCount(reinterpret_cast<CRITICAL_SECTION*>(m_lock), 0);
    m_impl = XG_NEW Impl;
    m_impl->max_lines = max_lines;
}

// Gives the memory of the lines back as well, which clear() would not.
void TextBuffer::Impl::Clear() {
    std::deque<std::string>().swap(lines);
}

unsigned int TextBuffer::GetLineNum() const {
    ScopedCriticalSection lock(reinterpret_cast<Monitor&>(m_lock));
    return static_cast<unsigned int>(m_impl->lines.size());
}

const char* TextBuffer::GetLine(unsigned int index) const {
    ScopedCriticalSection lock(reinterpret_cast<Monitor&>(m_lock));
    return m_impl->lines[index].c_str();
}

void TextBuffer::WriteString(const char* text) {
    ScopedCriticalSection lock(reinterpret_cast<Monitor&>(m_lock));
    if (m_impl->lines.size() >= m_impl->max_lines) {
        m_impl->lines.pop_front();
    }
    std::string str(text);
    m_impl->lines.push_back(str);
}

}  // namespace XG
