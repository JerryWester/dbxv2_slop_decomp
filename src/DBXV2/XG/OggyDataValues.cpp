#include "XG/OggyDataValues.h"
#include <cstring>
#include <cwchar>
#include "XG/Heap.h"

namespace XG {

OggyDataValues::OggyDataValues(int count)
    : m_count(0), m_values(nullptr), m_wide_strings(nullptr), m_strings(nullptr) {
    SetCount(count);
}

OggyDataValues::OggyDataValues() : m_count(0), m_values(nullptr), m_wide_strings(nullptr), m_strings(nullptr) {}

inline OggyDataValues::~OggyDataValues() {
    SetCount(0);
}

void OggyDataValues::SetCount(unsigned int count) {
    for (unsigned int i = 0; i < m_count; ++i) {
        XG_SAFE_DELETE_ARRAY(m_strings[i]);
        XG_SAFE_DELETE_ARRAY(m_wide_strings[i]);
    }
    XG_SAFE_DELETE_ARRAY(m_strings);
    XG_SAFE_DELETE_ARRAY(m_wide_strings);
    XG_SAFE_DELETE_ARRAY(m_values);
    m_count = count;
    if (count) {
        m_values = new (nullptr, -1, nullptr) OggyDataValue[count];
        std::memset(m_values, 0, sizeof(OggyDataValue) * m_count);
        m_wide_strings = new (nullptr, -1, nullptr) wchar_t*[m_count];
        std::memset(m_wide_strings, 0, sizeof(wchar_t*) * m_count);
        m_strings = new (nullptr, -1, nullptr) char*[m_count];
        std::memset(m_strings, 0, sizeof(char*) * m_count);
    }
}

void OggyDataValues::Clear(unsigned int index) {
    std::memset(&m_values[index], 0, sizeof(OggyDataValue));
    XG_SAFE_DELETE_ARRAY(m_wide_strings[index]);
    XG_SAFE_DELETE_ARRAY(m_strings[index]);
}

__forceinline void OggyDataValues::StoreBoolean(unsigned int index, int value) {
    Clear(index);
    m_values[index].type = OggyDataValue::kBoolean;
    if (value) {
        m_values[index].boolean = 1;
    } else {
        m_values[index].boolean = 0;
    }
}

__forceinline void OggyDataValues::StoreNumber(unsigned int index, double value) {
    Clear(index);
    m_values[index].type = OggyDataValue::kNumber;
    m_values[index].number = value;
}

__forceinline void OggyDataValues::StoreString(unsigned int index, const char* value) {
    Clear(index);
    m_values[index].type = OggyDataValue::kString;
    OggyDataValue& target = m_values[index];
    if (!value) {
        target.length = 0;
        m_strings[index] = new (nullptr, -1, nullptr) char[1];
    } else {
        target.length = static_cast<int>(std::strlen(value));
        m_strings[index] = new (nullptr, -1, nullptr) char[target.length + 1];
        std::memcpy(m_strings[index], value, target.length);
    }
    m_strings[index][target.length] = 0;
    target.string = m_strings[index];
}

__forceinline void OggyDataValues::StoreWideString(unsigned int index, const wchar_t* value) {
    Clear(index);
    m_values[index].type = OggyDataValue::kWideString;
    OggyDataValue& target = m_values[index];
    if (!value) {
        target.length = 0;
        m_wide_strings[index] = new (nullptr, -1, nullptr) wchar_t[1];
    } else {
        target.length = static_cast<int>(std::wcslen(value));
        m_wide_strings[index] = new (nullptr, -1, nullptr) wchar_t[target.length + 1];
        std::memcpy(m_wide_strings[index], value, target.length * sizeof(wchar_t));
    }
    m_wide_strings[index][target.length] = 0;
    target.wide_string = m_wide_strings[index];
}

int OggyDataValues::SetFormat(const char* format, va_list arguments) {
    if (!format) return 0;
    const unsigned int count = static_cast<unsigned int>(std::strlen(format));
    SetCount(count);
    for (unsigned int i = 0; i < count; ++i) {
        if (format[i] == 'w') {
            StoreWideString(i, va_arg(arguments, const wchar_t*));
        } else if (format[i] == 's') {
            StoreString(i, va_arg(arguments, const char*));
        } else if (format[i] == 'i') {
            StoreNumber(i, va_arg(arguments, int));
        } else if (format[i] == 'd') {
            StoreNumber(i, va_arg(arguments, double));
        } else if (format[i] == 'b') {
            StoreBoolean(i, va_arg(arguments, int));
        } else {
            return 0;
        }
    }
    return 1;
}

int OggyDataValues::IsNonzero(unsigned int index) const {
    if (m_values[index].boolean) return 1;
    return 0;
}

long long OggyDataValues::GetInt64(unsigned int index) const {
    return static_cast<long long>(m_values[index].number);
}

void OggyDataValues::SetInt(unsigned int index, int value) {
    StoreBoolean(index, value);
}

void OggyDataValues::SetInt64(unsigned int index, long long value) {
    StoreNumber(index, static_cast<double>(value));
}

void OggyDataValues::SetWideString(unsigned int index, const wchar_t* value) {
    StoreWideString(index, value);
}

void OggyDataValues::SetValue(unsigned int index, const void* value) {
    Clear(index);
    const OggyDataValue* source = static_cast<const OggyDataValue*>(value);
    if (source->type == OggyDataValue::kNumber) {
        m_values[index] = *source;
    } else if (source->type == OggyDataValue::kBoolean) {
        m_values[index] = *source;
    }
}

int OggyDataValues::GetCount() const {
    return m_count;
}

const void* OggyDataValues::GetData() const {
    return m_values;
}

}  // namespace XG
