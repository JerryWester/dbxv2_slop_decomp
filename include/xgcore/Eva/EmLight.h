#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

// Only the fields render_pass touches. Names are GUESSES.
class XGCORE_API EmLight {
public:
    unsigned char m_unk00[0x48];
    unsigned int m_group;          // 0x48 light groups this light belongs to
    unsigned int m_group_masked;   // 0x4c groups where it is switched off
};

class XGCORE_API EmLightSystem {
public:
    static EmLightSystem* Instantiate(const char* name, int line, const char* file, void* work);
    virtual void Release() = 0;  // GUESS: slot 0, called by Finalize
};

}  // namespace Eva
}  // namespace XG
