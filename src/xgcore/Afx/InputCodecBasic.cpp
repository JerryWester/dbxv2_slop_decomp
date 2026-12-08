#include "Afx/InputCodec.h"
#include "XG/Heap.h"

namespace XG {
namespace Afx {

template <int Mode>
void InputCodecImpl<Mode>::Begin(void* buffer, unsigned __int64 capacity) {
    m_buffer = static_cast<unsigned char*>(buffer);
    m_count = 0;
    m_size = 0;
    m_cursor = static_cast<unsigned char*>(buffer);
    m_capacity = capacity;
}

template <int Mode>
void InputCodecImpl<Mode>::End() {}

template <>
void InputCodecImpl<0>::Capture(unsigned int input) {
    if (m_cursor >= m_buffer + m_capacity)
        return;

    m_cursor[0] = static_cast<unsigned char>(input);
    m_cursor[1] = static_cast<unsigned char>(input >> 8);
    m_cursor[2] = static_cast<unsigned char>(input >> 16);
    m_cursor[3] = static_cast<unsigned char>(input >> 24);
    m_cursor += 4;
    ++m_count;
    m_size = m_cursor - m_buffer;
}

template <>
void InputCodecImpl<1>::Capture(unsigned int input) {
    if (m_cursor >= m_buffer + m_capacity)
        return;

    m_cursor[0] = static_cast<unsigned char>(input);
    m_cursor[1] = static_cast<unsigned char>(input >> 8);
    m_cursor[2] = static_cast<unsigned char>(input >> 16);
    m_cursor += 3;
    ++m_count;
    m_size = m_cursor - m_buffer;
}

template <>
unsigned int InputCodecImpl<0>::GetInput(unsigned __int64 index) const {
    unsigned int input = 0;
    unsigned __int64 count = 0;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 4) {
        input = entry[3];
        input = (input << 8) | entry[2];
        input = (input << 8) | entry[1];
        input = (input << 8) | entry[0];
        if (index < ++count)
            break;
    }
    return input;
}

template <>
unsigned int InputCodecImpl<1>::GetInput(unsigned __int64 index) const {
    unsigned int input = 0;
    unsigned __int64 count = 0;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 3) {
        input = entry[2];
        input = (input << 8) | entry[1];
        input = (input << 8) | entry[0];
        if (index < ++count)
            break;
    }
    return input;
}

template <>
int InputCodecImpl<0>::Load(void* buffer, unsigned __int64 size) {
    m_capacity = size;
    m_cursor = static_cast<unsigned char*>(buffer) + size;
    m_size = m_cursor - static_cast<unsigned char*>(buffer);
    m_buffer = static_cast<unsigned char*>(buffer);
    m_count = size / 4;
    return 1;
}

template <>
int InputCodecImpl<1>::Load(void* buffer, unsigned __int64 size) {
    m_buffer = static_cast<unsigned char*>(buffer);
    m_cursor = m_buffer + size;
    m_capacity = size;
    m_count = size / 3;
    m_size = m_cursor - m_buffer;
    return 1;
}

template class InputCodecImpl<0>;
template class InputCodecImpl<1>;

}  // namespace Afx
}  // namespace XG
