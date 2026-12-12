#include "Game/Agent/Client/NonRealTimeObserver.h"
#include <cstring>

namespace XG { namespace Game { namespace Agent { namespace Client {
// Shipped shared return-1 entry. This is the cache caller's ABI alias only;
// neither argument is read and no original class ownership is asserted.
int sub_14001fa10(NrtChoicePrefix*, std::uintptr_t) { return 1; }

// Owner layout is a bounded caller contract, not a recovered owning class.
// Preserve the delegated check even when the caller ignores its return value.
std::uintptr_t sub_14072fd40(void* owner) {
    NonRealTimeObserver* observer;
    std::memcpy(&observer, static_cast<const char*>(owner) + 0x72b8, sizeof(observer));
    return observer->ReadContextValue();
}

NrtSlotRecord::NrtSlotRecord() {
    m_flag93 = 0;
    m_key98.Set(0);
    m_ida8 = ~std::uint64_t(0);
    m_wordb0 = 0;
    m_wordb8 = 0;
    m_wordc0.m_whole = 0;
    m_data11[0] = 0;
    m_unknown00[0] = 0;
}

NrtSlotTable::NrtSlotTable() {
    m_count = 0;
    for (unsigned char index = 0; index < 20; ++index) m_order[index] = index;
}

NrtChoicePrefix::NrtChoicePrefix(std::uint64_t identity, const char* label) {
    m_flag93 = 0;
    m_key98.Set(0);
    m_ida8 = identity;
    m_wordb0 = 0;
    m_wordb8 = 0;
    m_wordc0.m_whole = 0;
    std::size_t length = 0;
    if (label && label[0]) {
        std::memcpy(m_unknown00, label, 16);
        length = 16;
    }
    m_unknown00[length] = 0;
    m_data11[0] = 0;
}

void NrtChoicePrefix::ClearDataAndIncrementCounter() {
    std::memset(m_data11, 0, sizeof(m_data11));
    ++m_wordb8;
}

inline void NrtChoicePayload::Initialize() {
    m_word58 = 0;
    std::memset(this, 0, 0x56);
}
NrtChoiceRecord::NrtChoiceRecord() {
    m_flag93 = 0;
    m_key98.Set(0);
    m_ida8 = ~std::uint64_t(0);
    m_wordb0 = 0;
    m_wordb8 = 0;
    m_wordc0.m_whole = 0;
    m_data11[0] = 0;
    m_unknown00[0] = 0;
    m_payloadc8.Initialize();
    m_status124 = 99;
}

inline void NrtChoicePayload::Assign(const NrtChoicePayload& other) {
    if (this == &other) return;
    std::memcpy(m_head00, other.m_head00, sizeof(m_head00));
    m_word18 = other.m_word18;
    m_word1c = other.m_word1c;
    std::memcpy(m_data1e, other.m_data1e, sizeof(m_data1e));
    m_word4e = other.m_word4e;
    m_word50 = other.m_word50;
    m_word54 = other.m_word54;
    m_word58 = other.m_word58;
}

NrtChoiceRecord& NrtChoiceRecord::Assign(const NrtChoiceRecord& other) {
    if (this != &other) {
        AssignPrefix(other);
        m_payloadc8.Assign(other.m_payloadc8);
        m_status124 = other.m_status124;
    }
    return *this;
}
namespace {
inline void assignCheckedKey(NrtSeeded64& destination, const NrtSeeded64& source) {
    if (&destination != &source) destination.Set(source.Get());
}
}
NrtChoicePrefix& NrtChoicePrefix::AssignPrefix(const NrtChoicePrefix& other) {
    if (this != &other) {
        m_ida8 = other.m_ida8;
        m_wordb0 = other.m_wordb0;
        m_wordb8 = other.m_wordb8;
        assignCheckedKey(m_key98, other.m_key98);
        m_wordc0.m_words.m_first = other.m_wordc0.m_words.m_first;
        m_wordc0.m_words.m_second = other.m_wordc0.m_words.m_second;
        std::memcpy(m_unknown00, other.m_unknown00, sizeof(m_unknown00));
        std::memcpy(m_data11, other.m_data11, sizeof(m_data11));
        m_flag93 = other.m_flag93;
    }
    return *this;
}
int NrtChoiceRecord::IsUnavailableA() const {
    return static_cast<unsigned int>(m_status124) - 10u <= 4u;
}
int NrtChoiceRecord::IsUnavailableB() const { return m_status124 == 99; }
}}}}
