#include "Afx/ProfileKey.h"
#include "XG/Heap.h"

namespace XG {
namespace Afx {

static_assert(sizeof(Profile) == 0x08, "Profile size");

Profile::Profile() {
    m_impl = XG_NEW Impl();
}

Profile::~Profile() {
    if (m_impl) {
        delete m_impl;
    }
}

IProfileKey& Profile::CreateKey(const char* name, const char* value) {
    IProfileKey& key = m_impl->CreateKey(name);
    key.SetString(value);
    return key;
}

IProfileKey& Profile::CreateIntKey(const char* name, __int64 value, __int64 min, __int64 max) {
    IProfileKey& key = m_impl->CreateIntKey(name, min, max);
    key.SetInt(value);
    return key;
}

IProfileKey& Profile::CreateFloatKey(const char* name, double value, double min, double max) {
    IProfileKey& key = m_impl->CreateFloatKey(name, min, max);
    key.SetFloat(value);
    return key;
}

IProfileKey& Profile::CreateListKey(const char* name) {
    return m_impl->CreateListKey(name);
}

int Profile::ExistKey(const char* name) const {
    return m_impl->ExistKey(name);
}

IProfileKey& Profile::operator[](const char* name) {
    return m_impl->FindKey(name);
}

const IProfileKey& Profile::operator[](const char* name) const {
    return m_impl->FindKey(name);
}

}  // namespace Afx
}  // namespace XG
