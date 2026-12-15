#include "Game/Battle/CPacketMobStateLite.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {
namespace {

inline bool IsLiteNan(float value) {
    const unsigned int& bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0;
}

inline bool IsLiteInfinite(float value) {
    unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7fffffff) == 0x7f800000;
}

}

CPacketMobStateLite::CPacketMobStateLite(const void* data)
    : NetPacketBase(data, 0x14) {}

CPacketMobStateLite::~CPacketMobStateLite() {}

CPacketMobStateLite* CPacketMobStateLite::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketMobStateLite(data, size);
}

int CPacketMobStateLite::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) return 0;
    int sub_type = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != sub_type) return 0;
    const MobStateLiteData* data = static_cast<const MobStateLiteData*>(GetData());
    if (data == nullptr) return 0;
    float value = data->m_value0c;
    if (IsLiteNan(value) || IsLiteInfinite(value)) return 0;
    return 1;
}

}}}
