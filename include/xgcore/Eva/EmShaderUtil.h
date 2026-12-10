#pragma once
#include "XG/Api.h"

namespace XG {

namespace Afx {
class Profile;
}

namespace GE {

struct ConstantBufferLayoutDesc {
    struct Slot {
        Slot() : size(0), buffer_count(0) {}
        unsigned short size;          // +0x00
        unsigned short buffer_count;  // +0x02
    };

    ConstantBufferLayoutDesc() : unk40(0) {}

    Slot vs[8];            // +0x00
    Slot ps[8];            // +0x20
    unsigned short unk40;  // +0x40
    unsigned short pad42;  // +0x42
};

}  // namespace GE

namespace Eva {

class XGCORE_API EmShaderUtil {
public:
    static void InitializeConstantBufferLayoutProfileToDefault(Afx::Profile& profile);
    static void ChangeConstantBufferLayoutProfile(Afx::Profile& profile,
                                                  const GE::ConstantBufferLayoutDesc& desc);
    static void GetConstantBufferLayoutProfile(GE::ConstantBufferLayoutDesc& desc,
                                               const Afx::Profile& profile);
};

}  // namespace Eva
}  // namespace XG
