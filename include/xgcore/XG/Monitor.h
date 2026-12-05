#pragma once
#include "XG/Api.h"

namespace XG {

// A lock exported by xgcore. Size is a GUESS.
class XGCORE_API Monitor {
public:
    explicit Monitor(unsigned int spin_count);
    ~Monitor();

private:
    unsigned char m_data[0x30];
};

}  // namespace XG
