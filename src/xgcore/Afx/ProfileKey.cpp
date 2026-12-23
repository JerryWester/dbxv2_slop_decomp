#include "Afx/ProfileKey.h"
#include "XG/Heap.h"
#include <stdlib.h>

// Called in retail, not expanded.
extern template int std::string::compare(const std::string&) const noexcept;
extern template std::pair<std::map<std::string, std::string>::iterator, bool>
std::map<std::string, std::string>::_Try_emplace<std::string>(std::string&&);
typedef std::_Tree<std::_Tmap_traits<std::string, XG::Afx::IProfileKey*, std::less<std::string>,
    std::allocator<std::pair<const std::string, XG::Afx::IProfileKey*>>, false>> KeyTree;
extern template std::pair<KeyTree::const_iterator, KeyTree::const_iterator> KeyTree::equal_range(const std::string&) const;

namespace XG {
namespace Afx {

int StringProfileKey::GetType() const { return PROFILE_KEY_STRING; }

const char* StringProfileKey::GetString() const { return m_value.c_str(); }

__int64 StringProfileKey::GetInt() const {
    if (!m_value.empty()) {
        return strtoll(m_value.c_str(), nullptr, 10);
    }
    return 0;
}

double StringProfileKey::GetFloat() const {
    if (!m_value.empty()) {
        return strtod(m_value.c_str(), nullptr);
    }
    return 0.0;
}

void StringProfileKey::SetString(const char* value) { m_value = value; }

void StringProfileKey::SetInt(__int64 value) { m_value = std::to_string(value); }

void StringProfileKey::SetFloat(double value) { m_value = std::to_string(value); }

void StringProfileKey::SetItem(const char*, const char*) {}

void StringProfileKey::SetItem(const char*, __int64) {}

int StringProfileKey::GetFlag() const { return m_flag; }

void StringProfileKey::vf11() { m_flag = 1; }

void StringProfileKey::ClearFlag() { m_flag = 0; }

const char* StringProfileKey::GetText() const { return m_value.c_str(); }

void StringProfileKey::SetText(const char* text) { m_value = text; }

int IntProfileKey::GetType() const { return PROFILE_KEY_INT; }

void IntProfileKey::SetInt(__int64 value) {
    value = value < m_min ? m_min : value;
    value = m_max < value ? m_max : value;
    m_value = std::to_string(value);
}

void IntProfileKey::SetText(const char* text) {
    __int64 value = 0;
    if (text) {
        value = strtoll(text, nullptr, 10);
    }
    SetInt(value);
}

int FloatProfileKey::GetType() const { return PROFILE_KEY_FLOAT; }

void FloatProfileKey::SetFloat(double value) {
    value = m_min > value ? m_min : value;
    value = value < m_max ? value : m_max;
    m_value = std::to_string(value);
}

void FloatProfileKey::SetText(const char* text) {
    double value = 0.0;
    if (text) {
        value = strtod(text, nullptr);
    }
    SetFloat(value);
}

ListProfileKey::ListProfileKey() {}

int ListProfileKey::GetType() const { return PROFILE_KEY_LIST; }

const char* ListProfileKey::GetString() const {
    std::map<std::string, std::string>::const_iterator it = m_items.find(m_value);
    return it != m_items.end() ? it->second.c_str() : "";
}

__int64 ListProfileKey::GetInt() const {
    std::map<std::string, std::string>::const_iterator it = m_items.find(m_value);
    return it != m_items.end() ? strtoll(it->second.c_str(), nullptr, 10) : 0;
}

double ListProfileKey::GetFloat() const {
    std::map<std::string, std::string>::const_iterator it = m_items.find(m_value);
    return it != m_items.end() ? strtod(it->second.c_str(), nullptr) : 0.0;
}

void ListProfileKey::SetItem(const char* name, const char* value) { m_items[name] = value; }

void ListProfileKey::SetItem(const char* name, __int64 value) {
    m_items[name] = std::to_string(value);
}

Profile::Impl::~Impl() {
    for (std::map<std::string, IProfileKey*>::iterator it = m_keys.begin(); it != m_keys.end();
         ++it) {
        if (it->second) {
            delete it->second;
            it->second = nullptr;
        }
    }
}

int Profile::Impl::ExistKey(const char* name) const {
    return m_keys.count(name) != 0;
}

}  // namespace Afx
}  // namespace XG
