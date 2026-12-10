#pragma once
// XG::Afx::Profile: the application's settings tree (keys such as
// "System/FrameRate"). Only what the decompiled callers use is declared.
#include "XG/Api.h"

namespace XG {
namespace Afx {

// One key of the profile. GUESS: the names of the virtual slots.
class IProfileKey {
public:
    virtual ~IProfileKey() {}
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual __int64 GetInt() const = 0;  // [3]
    virtual double GetFloat() const = 0;  // [4]
    virtual void vf05() = 0;
    virtual void SetInt(__int64 value) = 0;  // [6], name inferred from callers.
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;  // No-argument operation after key creation; semantics unknown.
};

class XGCORE_API Profile {
public:
    Profile();
    ~Profile();

    IProfileKey& CreateKey(const char* name, const char* value);
    IProfileKey& CreateIntKey(const char* name, __int64 value, __int64 min, __int64 max);
    IProfileKey& CreateFloatKey(const char* name, double value, double min, double max);
    IProfileKey& CreateListKey(const char* name);
    int ExistKey(const char* name) const;
    IProfileKey& operator[](const char* name);
    const IProfileKey& operator[](const char* name) const;
};

}  // namespace Afx
}  // namespace XG
