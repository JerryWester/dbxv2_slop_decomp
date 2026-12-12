#include "Game/Agent/Client/NonRealTimeObserver.h"

namespace XG { namespace Game { namespace Agent { namespace Client {
static_assert(sizeof(NrtBox3828) == 0x30, "observed choice-list extent");
static_assert(offsetof(NrtBox3828, m_key18) == 0x18, "checked state");
static_assert(offsetof(NrtBox3828, m_selected28) == 0x28, "checked index");

NrtBox3828::NrtBox3828() : m_key18(0), m_selected28(-1) {
    m_vec.reserve(3);
}

namespace {
inline void assignChecked(NrtSeeded64& destination, const NrtSeeded64& source) {
    if (&destination != &source) destination.Set(source.Get());
}
inline void assignChecked(NrtSeededInt& destination, const NrtSeededInt& source) {
    if (&destination != &source) {
        int encoded = source.Get() ^ static_cast<int>(reinterpret_cast<std::intptr_t>(&destination));
        destination.m_check = encoded;
        destination.m_value = encoded;
    }
}
}

NrtBox3828& NrtBox3828::Replace(const void* source) {
    const NrtBox3828& other = *static_cast<const NrtBox3828*>(source);
    if (this != &other) {
        m_vec = other.m_vec;
        assignChecked(m_key18, other.m_key18);
        assignChecked(m_selected28, other.m_selected28);
    }
    return *this;
}

void NrtBox3828::SetSelected(int index) {
    if (index >= 0 && static_cast<int>(m_vec.size()) > index) {
        int encoded = static_cast<int>(reinterpret_cast<std::intptr_t>(&m_selected28)) ^ index;
        m_selected28.m_value = encoded;
        m_selected28.m_check = encoded;
    } else {
        int encoded = ~static_cast<int>(reinterpret_cast<std::intptr_t>(&m_selected28));
        m_selected28.m_value = encoded;
        m_selected28.m_check = encoded;
    }
}
}}}}
