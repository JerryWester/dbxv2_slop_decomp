#include "XG/Heap.h"
#include "Game/Common/Chat/Logger.h"
#include <cstring>

namespace XG { namespace Game { namespace Common { namespace Chat {

Logger::Logger() {
    m_text = nullptr;
    m_entries = nullptr;
    m_unknown18 = 0;
    m_unknown1c = 0;
    m_head = 0;
    m_unknown2c = 0;
    m_unknown30 = 0;
    m_text_units = 0;
    m_entry_capacity = 0;
}

Logger::Logger(const Logger& other) {
    m_text_units = other.m_text_units;
    m_entry_capacity = other.m_entry_capacity;
    m_text = nullptr;
    if (m_text_units != 0U) {
        m_text = new (nullptr, -1, nullptr) wchar_t[m_text_units];
        std::memcpy(m_text, other.m_text, static_cast<std::size_t>(m_text_units) * sizeof(wchar_t));
    }
    m_unknown18 = other.m_unknown18;
    m_unknown1c = other.m_unknown1c;
    m_entries = nullptr;
    if (m_entry_capacity != 0U) {
        m_entries = new (nullptr, -1, nullptr) Entry[m_entry_capacity];
        for (unsigned int i = 0; i < m_entry_capacity; ++i) {
            std::memcpy(&m_entries[i], &other.m_entries[i], sizeof(Entry));
        }
    }
    m_head = other.m_head;
    m_unknown2c = other.m_unknown2c;
    m_unknown30 = other.m_unknown30;
}

inline void Logger::ClearBuffers() {
    m_unknown18 = 0;
    m_unknown1c = 0;
    m_head = 0;
    m_unknown2c = 0;
    m_unknown30 = 0;
    m_text_units = 0;
    m_entry_capacity = 0;
    XG_SAFE_DELETE_ARRAY(m_text);
    XG_SAFE_DELETE_ARRAY(m_entries);
}

inline Logger::~Logger() {
    ClearBuffers();
}

void Logger::sub_1402a4480() {
    ClearBuffers();
}

inline const Logger::Entry& Logger::GetEntry(int index) const {
    unsigned int slot = (m_head + static_cast<unsigned int>(index)) % m_entry_capacity;
    return m_entries[slot];
}

unsigned char* Logger::sub_1402a44f0(unsigned char* color, int index) const {
    const Entry& entry = GetEntry(index);
    color[3] = 0xff;
    unsigned int value = entry.color;
    color[2] = static_cast<unsigned char>(value >> 16);
    color[1] = static_cast<unsigned char>(value >> 8);
    color[0] = static_cast<unsigned char>(value);
    return color;
}

const wchar_t* Logger::sub_1402a4560(int index) const {
    return m_text + GetEntry(index).second_offset;
}

const wchar_t* Logger::sub_1402a4590(int index) const {
    return m_text + GetEntry(index).first_offset;
}

const LoggerRecordView* Logger::sub_1402a45c0(int index) const {
    return &GetEntry(index).record;
}

int Logger::sub_1402a46d0(int index) const {
    return GetEntry(index).record.bytes[0] != 0;
}

}}}}
