#pragma once
// XG::Afx::Profile: the application's settings tree (keys such as
// "System/FrameRate").
#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Afx {

// One key of the profile. GUESS: the names of the virtual slots.
class IProfileKey {
public:
    virtual ~IProfileKey() {}
    virtual void vf01() = 0;
    virtual const char* GetString() const = 0;    // [2]
    virtual __int64 GetInt() const = 0;           // [3]
    virtual double GetFloat() const = 0;          // [4]
    virtual void SetString(const char* value) = 0;  // [5]
    virtual void SetInt(__int64 value) = 0;       // [6]
    virtual void SetFloat(double value) = 0;      // [7]
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;  // No-argument operation after key creation; semantics unknown.
};

class XGCORE_API Profile : public NonCopyable<Profile> {
public:
    struct Impl;

    Profile();
    ~Profile();

    IProfileKey& CreateKey(const char* name, const char* value);
    IProfileKey& CreateIntKey(const char* name, __int64 value, __int64 min, __int64 max);
    IProfileKey& CreateFloatKey(const char* name, double value, double min, double max);
    IProfileKey& CreateListKey(const char* name);
    int ExistKey(const char* name) const;
    IProfileKey& operator[](const char* name);
    const IProfileKey& operator[](const char* name) const;

    Impl* GetImpl() const { return m_impl; }

private:
    Impl* m_impl;
};

}  // namespace Afx
}  // namespace XG
