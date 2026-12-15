#include "Game/Battle/CPacketMobState.h"
#include "Game/Battle/CPacketDbAction.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {
namespace {

// Observed sign/exponent/mantissa expansion, including its signed-zero case.
// Exponent encodings are rebased directly; this is not an IEEE half converter.
union DecodedStateFloat {
    unsigned int bits;
    float number;
    struct {
        unsigned int mantissa : 23;
        unsigned int exponent : 8;
        unsigned int sign : 1;
    } parts;

    explicit DecodedStateFloat(unsigned int value) {
        if ((value & 0x7fff) == 0) {
            bits = value << 16;
        } else {
            unsigned int sign_mantissa = ((value & 0xffff8000) << 3) | (value & 0x3ff);
            int exponent = static_cast<int>((value >> 10) & 0x1f) - 15 + 127;
            bits = sign_mantissa << 13;
            parts.exponent = exponent;
        }
    }
};

inline bool IsStateNan(float value) {
    unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0;
}

inline bool IsStateInfinite(float value) {
    unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7fffffff) == 0x7f800000;
}

}

CPacketMobState::CPacketMobState(const void* data)
    : NetPacketBase(data, 0x3c) {}

CPacketMobState::~CPacketMobState() {}

CPacketMobState* CPacketMobState::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketMobState(data, size);
}

int CPacketMobState::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) return 0;
    int sub_type = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != sub_type) return 0;
    const MobStatePacketData* data = static_cast<const MobStatePacketData*>(GetData());
    if (data == nullptr) return 0;

    DecodedStateFloat value0(data->m_values08[0]);
    DecodedStateFloat value1(data->m_values08[1]);
    DecodedStateFloat value2(data->m_values08[2]);
    if (IsStateNan(value0.number) || IsStateInfinite(value0.number)) return 0;
    if (IsStateNan(value1.number) || IsStateInfinite(value1.number)) return 0;
    if (IsStateNan(value2.number) || IsStateInfinite(value2.number)) return 0;

    DecodedStateFloat value3(data->m_values0e[0]);
    DecodedStateFloat value4(data->m_values0e[1]);
    DecodedStateFloat value5(data->m_values0e[2]);
    if (!IsFinite(value3.number)) return 0;
    if (!IsFinite(value4.number)) return 0;
    if (!IsFinite(value5.number)) return 0;
    if (!IsFinite(data->m_value24)) return 0;
    if (!IsFinite(DecodedStateFloat(data->m_value2c).number)) return 0;
    return 1;
}

}}}
