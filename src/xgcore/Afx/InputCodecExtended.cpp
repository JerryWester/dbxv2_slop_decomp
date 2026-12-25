#include "Afx/InputCodec.h"
#include "XG/Heap.h"

namespace XG {
namespace Afx {
namespace {

constexpr unsigned int kRepeatBit = 0x400000;
constexpr unsigned int kInputMask = 0x3fffff;

__forceinline unsigned int Read24(const unsigned char* entry) {
    unsigned int value = entry[2];
    value = (value << 8) | entry[1];
    return (value << 8) | entry[0];
}

__forceinline unsigned int Read32(const unsigned char* entry) {
    return (static_cast<unsigned int>(entry[3]) << 24) | Read24(entry);
}

// Snapshot the first write position; later stores reread the member cursor
// because byte-buffer stores can alias the codec object.
// The last record of Capture is written without these helpers: behind them the
// cursor is read after the count was raised, in the original before.
__forceinline void Write24(unsigned char* entry, unsigned char*& cursor, unsigned int value) {
    entry[0] = static_cast<unsigned char>(value);
    cursor[1] = static_cast<unsigned char>(value >> 8);
    cursor[2] = static_cast<unsigned char>(value >> 16);
    cursor += 3;
}

__forceinline void Write32(unsigned char* entry, unsigned char*& cursor, unsigned int value) {
    entry[0] = static_cast<unsigned char>(value);
    cursor[1] = static_cast<unsigned char>(value >> 8);
    cursor[2] = static_cast<unsigned char>(value >> 16);
    cursor[3] = static_cast<unsigned char>(value >> 24);
    cursor += 4;
}

__forceinline void WriteRun(unsigned char* entry, unsigned char*& cursor, unsigned char count, unsigned int input) {
    entry[0] = count;
    cursor[1] = static_cast<unsigned char>(input);
    cursor[2] = static_cast<unsigned char>(input >> 8);
    cursor[3] = static_cast<unsigned char>(input >> 16);
    cursor += 4;
}

}  // namespace

template <int Mode>
void ExtendedInputCodec<Mode>::Begin(void* buffer, unsigned __int64 capacity) {
    m_buffer = static_cast<unsigned char*>(buffer);
    m_count = 0;
    m_size = 0;
    m_last_input = 0;
    m_repeats = 0;
    m_cursor = static_cast<unsigned char*>(buffer);
    m_capacity = capacity;
}

template <>
void ExtendedInputCodec<2>::End() {
    if (m_buffer) {
        if (m_repeats)
            Write32(m_cursor, m_cursor, (m_repeats << 2) | 1);
        m_size = m_cursor - m_buffer;
    }
}

template <>
void ExtendedInputCodec<2>::Capture(unsigned int input) {
    unsigned char* entry = m_cursor;
    if (entry >= m_buffer + m_capacity)
        return;

    if (m_last_input == input) {
        ++m_repeats;
    } else {
        if (m_repeats)
            Write32(entry, m_cursor, (m_repeats << 2) | 1);
        entry = m_cursor;
        m_repeats = 0;
        m_last_input = input;
        const unsigned int value = input << 2;
        entry[0] = static_cast<unsigned char>(value);
        m_cursor[1] = static_cast<unsigned char>(value >> 8);
        m_cursor[2] = static_cast<unsigned char>(value >> 16);
        m_cursor[3] = static_cast<unsigned char>(value >> 24);
        m_cursor += 4;
    }
    ++m_count;
    m_size = m_cursor - m_buffer;
}

template <>
unsigned int ExtendedInputCodec<2>::GetInput(unsigned __int64 index) const {
    unsigned int input = 0;
    unsigned __int64 count = 0;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 4) {
        unsigned int value = Read32(entry);
        if (value & 3) {
            count += static_cast<unsigned __int64>(value) >> 2;
        } else {
            input = value >> 2;
            ++count;
        }
        if (index < count)
            break;
    }
    return input;
}

template <>
int ExtendedInputCodec<2>::Load(void* buffer, unsigned __int64 size) {
    m_buffer = static_cast<unsigned char*>(buffer);
    m_cursor = m_buffer + size;
    m_capacity = size;
    m_count = 0;
    m_size = m_cursor - m_buffer;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 4) {
        unsigned int value = Read32(entry);
        if (value & 3)
            m_count += static_cast<unsigned __int64>(value) >> 2;
        else
            ++m_count;
    }
    return 1;
}

void ExtendedInputCodec<3>::Begin(void* buffer, unsigned __int64 capacity) {
    m_buffer = static_cast<unsigned char*>(buffer);
    m_count = 0;
    m_size = 0;
    m_last_input = 0;
    m_run_length = 0;
    m_cursor = static_cast<unsigned char*>(buffer);
    m_capacity = capacity;
}

void ExtendedInputCodec<3>::End() {
    if (m_buffer) {
        if (m_run_length) {
            unsigned char* entry = m_cursor;
            unsigned int input = m_last_input;
            entry[0] = m_run_length;
            m_cursor[1] = static_cast<unsigned char>(input);
            m_cursor[2] = static_cast<unsigned char>(input >> 8);
            m_cursor[3] = static_cast<unsigned char>(input >> 16);
            m_cursor += 4;
        }
        m_size = m_cursor - m_buffer;
    }
}

void ExtendedInputCodec<3>::Capture(unsigned int input) {
    unsigned char* entry = m_cursor;
    if (entry >= m_buffer + m_capacity)
        return;

    if (m_last_input == input) {
        if (++m_run_length == 0xff) {
            const unsigned int last = m_last_input;
            entry[0] = 0xff;
            m_cursor[1] = static_cast<unsigned char>(last);
            m_cursor[2] = static_cast<unsigned char>(last >> 8);
            m_cursor[3] = static_cast<unsigned char>(last >> 16);
            m_cursor += 4;
            ++m_count;
            m_size = m_cursor - m_buffer;
            m_run_length = 0;
            return;
        }
    } else {
        if (m_run_length)
            WriteRun(entry, m_cursor, m_run_length, m_last_input);
        m_run_length = 1;
        m_last_input = input;
    }
    ++m_count;
    m_size = m_cursor - m_buffer;
}

unsigned int ExtendedInputCodec<3>::GetInput(unsigned __int64 index) const {
    unsigned int input = 0;
    unsigned __int64 count = 0;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 4) {
        input = entry[3];
        input = (input << 8) | entry[2];
        input = (input << 8) | entry[1];
        count += entry[0];
        if (index < count)
            break;
    }
    return input;
}

int ExtendedInputCodec<3>::Load(void* buffer, unsigned __int64 size) {
    m_capacity = size;
    m_buffer = static_cast<unsigned char*>(buffer);
    m_cursor = m_buffer + size;
    m_count = 0;
    m_size = m_cursor - m_buffer;
    unsigned __int64 count = 0;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 4) {
        count += entry[0];
        m_count = count;
    }
    return 1;
}

template <>
void ExtendedInputCodec<4>::End() {
    if (m_buffer) {
        if (m_repeats)
            Write24(m_cursor, m_cursor, (m_repeats & kInputMask) | kRepeatBit);
        m_size = m_cursor - m_buffer;
    }
}

template <>
void ExtendedInputCodec<4>::Capture(unsigned int input) {
    unsigned char* entry = m_cursor;
    if (entry >= m_buffer + m_capacity)
        return;

    if (m_last_input == input) {
        ++m_repeats;
    } else {
        if (m_repeats)
            Write24(entry, m_cursor, (m_repeats & kInputMask) | kRepeatBit);
        entry = m_cursor;
        m_last_input = input;
        m_repeats = 0;
        input &= kInputMask;
        entry[0] = static_cast<unsigned char>(input);
        m_cursor[1] = static_cast<unsigned char>(input >> 8);
        m_cursor[2] = static_cast<unsigned char>(input >> 16);
        m_cursor += 3;
    }
    ++m_count;
    m_size = m_cursor - m_buffer;
}

template <>
unsigned int ExtendedInputCodec<4>::GetInput(unsigned __int64 index) const {
    unsigned int input = 0;
    unsigned int count = 0;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 3) {
        unsigned int value = Read24(entry);
        if (value & kRepeatBit) {
            count += value & kInputMask;
        } else {
            input = value & kInputMask;
            ++count;
        }
        if (index < count)
            break;
    }
    return input;
}

template <>
int ExtendedInputCodec<4>::Load(void* buffer, unsigned __int64 size) {
    m_buffer = static_cast<unsigned char*>(buffer);
    m_cursor = m_buffer + size;
    m_capacity = size;
    m_count = 0;
    m_size = m_cursor - m_buffer;
    for (const unsigned char* entry = m_buffer; entry < m_cursor; entry += 3) {
        unsigned int value = Read24(entry);
        if (value & kRepeatBit)
            m_count += value & kInputMask;
        else
            ++m_count;
    }
    return 1;
}

template class ExtendedInputCodec<2>;
template class ExtendedInputCodec<4>;

}  // namespace Afx
}  // namespace XG
