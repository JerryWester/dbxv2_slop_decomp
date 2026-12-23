#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

struct EMS_FUNCTION {
    int id;
    int parameters[3];
};

class XGCORE_API EmSpriteUserWork {
public:
    // Only the copies are exported, no moves.
    EmSpriteUserWork& operator=(const EmSpriteUserWork&) = default;

    static const int BUFFER_SIZE = 32;

    EmSpriteUserWork();
    void Initialize();
    void SetFunc(int id, int parameter0, int parameter1, int parameter2);
    void SetFunc(const EMS_FUNCTION* function);
    int GetFuncParameter(unsigned int index) const;

private:
    EMS_FUNCTION m_function;
    unsigned char m_buffer[BUFFER_SIZE];
};

static_assert(sizeof(EmSpriteUserWork) == 0x30, "Sprite user work size");

}  // namespace Eva
}  // namespace XG
