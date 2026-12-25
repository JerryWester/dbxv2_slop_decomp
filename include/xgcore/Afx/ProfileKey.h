#pragma once
// The keys of a profile (Afx/Profile.h) and the object behind Profile.
// All names are guesses except IProfileKey and Profile.
#include "Afx/Profile.h"
#include <map>
#include <string>

namespace XG {
namespace Afx {

enum ProfileKeyType {
    PROFILE_KEY_STRING = 0,
    PROFILE_KEY_INT = 1,
    PROFILE_KEY_FLOAT = 2,
    PROFILE_KEY_LIST = 3,
};

// Keeps its value as text; numbers are converted on access. Table 0x180354a20.
class StringProfileKey : public IProfileKey {
public:
    StringProfileKey() : m_value(), m_flag(0) {}

    virtual int GetType() const;
    virtual const char* GetString() const;
    virtual __int64 GetInt() const;
    virtual double GetFloat() const;
    virtual void SetString(const char* value);
    virtual void SetInt(__int64 value);
    virtual void SetFloat(double value);
    virtual void SetItem(const char* name, const char* value);
    virtual void SetItem(const char* name, __int64 value);
    virtual int GetFlag() const;
    virtual void vf11();
    virtual void ClearFlag();
    virtual const char* GetText() const;
    virtual void SetText(const char* text);

protected:
    std::string m_value;  // +0x08
    int m_flag;           // +0x28
};

// An integer within limits. Table 0x1803549a8.
class IntProfileKey : public StringProfileKey {
public:
    IntProfileKey(__int64 min, __int64 max) : m_min(min), m_max(max) {}

    virtual int GetType() const;
    virtual void SetInt(__int64 value);
    virtual void SetText(const char* text);

private:
    __int64 m_min;  // +0x30
    __int64 m_max;  // +0x38
};

// A number within limits. Table 0x180354a98.
class FloatProfileKey : public StringProfileKey {
public:
    FloatProfileKey(double min, double max) : m_min(min), m_max(max) {}

    virtual int GetType() const;
    virtual void SetFloat(double value);
    virtual void SetText(const char* text);

private:
    double m_min;  // +0x30
    double m_max;  // +0x38
};

// One of several named values; the text is the name of the chosen one.
// Table 0x180354928.
class ListProfileKey : public StringProfileKey {
public:
    ListProfileKey();

    virtual int GetType() const;
    virtual const char* GetString() const;
    virtual __int64 GetInt() const;
    virtual double GetFloat() const;
    virtual void SetItem(const char* name, const char* value);
    virtual void SetItem(const char* name, __int64 value);

private:
    std::map<std::string, std::string> m_items;  // +0x30
};

// Table 0x1803549a0.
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
    StringProfileKey m_null_key;                 // +0x18, returned when a key cannot be created
};

static_assert(sizeof(StringProfileKey) == 0x30, "StringProfileKey size");
static_assert(sizeof(IntProfileKey) == 0x40, "IntProfileKey size");
static_assert(sizeof(FloatProfileKey) == 0x40, "FloatProfileKey size");
static_assert(sizeof(ListProfileKey) == 0x40, "ListProfileKey size");
static_assert(sizeof(Profile::Impl) == 0x48, "Profile::Impl size");

// Exported (0x1800c6810, both forms folded) and expanded in EmShaderUtil
// (0x18005ffd4, 0x180060124 and the calls behind them).
inline IProfileKey& Profile::operator[](const char* name) { return m_impl->FindKey(name); }

inline const IProfileKey& Profile::operator[](const char* name) const { return m_impl->FindKey(name); }

}  // namespace Afx
}  // namespace XG
