#include "Afx/Profile.h"
#include "XG/Heap.h"
#include <map>
#include <string>

namespace XG {
namespace Afx {

namespace {

// Embedded fallback/default key inside Profile::Impl (+0x18..+0x47).
class NullProfileKey : public IProfileKey {
public:
    NullProfileKey() : m_name(), m_type(0) {}
    virtual ~NullProfileKey();
    virtual void vf01() {}
    // GUESS: return value for NullProfileKey::GetString not read from vtable body.
    virtual const char* GetString() const { return ""; }
    virtual __int64 GetInt() const { return 0; }
    virtual double GetFloat() const { return 0.0; }
    virtual void SetString(const char*) {}
    virtual void SetInt(__int64) {}
    virtual void SetFloat(double) {}
    virtual void vf08() {}
    virtual void vf09() {}
    virtual void vf10() {}
    virtual void vf11() {}

    std::string m_name;  // +0x08 (Impl +0x20)
    int m_type;          // +0x28 (Impl +0x40)
};

}  // namespace

struct Profile::Impl {
    Impl() : m_keys(), m_null_key() {}
    virtual ~Impl();

    IProfileKey& CreateKey(const char* name);
    IProfileKey& CreateIntKey(const char* name, __int64 min, __int64 max);
    IProfileKey& CreateFloatKey(const char* name, double min, double max);
    IProfileKey& CreateListKey(const char* name);
    int ExistKey(const char* name) const;
    IProfileKey& FindKey(const char* name) const;

    std::map<std::string, IProfileKey*> m_keys;  // +0x08
    NullProfileKey m_null_key;                   // +0x18
};

static_assert(sizeof(Profile) == 0x08, "Profile size");
static_assert(sizeof(Profile::Impl) == 0x48, "Profile::Impl size");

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
