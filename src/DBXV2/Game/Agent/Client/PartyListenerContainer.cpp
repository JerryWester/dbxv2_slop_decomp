#include "Game/Agent/Client/PartyListenerContainer.h"
#include "XG/Heap.h"
#include <algorithm>

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

ListenerSlot20& ListenerSlot20::operator+=(const ListenerEntry& entry) {
    std::vector<ListenerEntry>::iterator end = m_listeners.end();
    if (end == std::find(m_listeners.begin(), end, entry)) {
        std::vector<ListenerEntry>::iterator cursor = m_cursor;
        m_listeners.push_back(entry);
        if (end == cursor) m_cursor = m_listeners.end();
    }
    return *this;
}

// The entry at the delivery cursor is looked up again after the erase. The
// pointer refers to the old position, so it reads the entry shifted into it.
ListenerSlot20& ListenerSlot20::operator-=(const ListenerEntry& entry) {
    std::vector<ListenerEntry>::iterator it =
        std::find(m_listeners.begin(), m_listeners.end(), entry);
    if (m_listeners.end() != it) {
        const ListenerEntry* current = nullptr;
        if (m_listeners.end() != m_cursor && !(*m_cursor == entry)) current = &*m_cursor;
        m_listeners.erase(it, it + 1);
        if (current == nullptr) {
            m_cursor = m_listeners.end();
        } else {
            m_cursor = std::find(m_listeners.begin(), m_listeners.end(), *current);
        }
    }
    return *this;
}

ChatListenerContainer::ChatListenerContainer() {}

inline ChatListenerContainer::~ChatListenerContainer() {}

void ChatListenerContainer::vf00(const void* arg1, int arg2, int arg3, const void* arg4) {
    m_slot01.Notify(arg1, arg2, arg3, arg4);
}

void ChatListenerContainer::vf01(const void* arg1, int arg2, int arg3) {
    m_slot00.Notify(arg1, arg2, arg3);
}

void ChatListenerContainer::vf02(int arg1, const void* arg2) {
    m_slot03.Notify(arg1, arg2);
}

void ChatListenerContainer::vf03(int arg) {
    m_slot02.Notify(arg);
}

MatchingListenerContainer::MatchingListenerContainer() {}

inline MatchingListenerContainer::~MatchingListenerContainer() {}

void MatchingListenerContainer::vf00() {
    m_slot00.Notify();
}

void MatchingListenerContainer::vf01(int arg) {
    m_slot01.Notify(arg);
}

void MatchingListenerContainer::vf02(int arg1, const void* arg2) {
    m_slot02.Notify(arg1, arg2);
}

void MatchingListenerContainer::vf03(int arg1, const void* arg2) {
    m_slot03.Notify(arg1, arg2);
}

void MatchingListenerContainer::vf04() {
    m_slot04.Notify();
}

void MatchingListenerContainer::vf05(const void* arg) {
    m_slot05.Notify(arg);
}

void MatchingListenerContainer::vf06(const void* arg) {
    m_slot06.Notify(arg);
}

PartyListenerContainer::PartyListenerContainer() {}

inline PartyListenerContainer::~PartyListenerContainer() {}

void PartyListenerContainer::vf00(int arg) {
    m_slot00.Notify(arg);
}

void PartyListenerContainer::vf01(int arg) {
    m_slot01.Notify(arg);
}

void PartyListenerContainer::vf02(const void* arg1, const void* arg2) {
    m_slot02.Notify(arg1, arg2);
}

void PartyListenerContainer::vf03() {
    m_slot03.Notify();
}

void PartyListenerContainer::vf04(int arg) {
    m_slot04.Notify(arg);
}

void PartyListenerContainer::vf05(const void* arg) {
    m_slot05.Notify(arg);
}

void PartyListenerContainer::vf06(const void* arg) {
    m_slot06.Notify(arg);
}

void PartyListenerContainer::vf07(const void* arg) {
    m_slot07.Notify(arg);
}

void PartyListenerContainer::vf08(const void* arg1, int arg2) {
    m_slot19.Notify(arg1, arg2);
}

void PartyListenerContainer::vf09(int arg) {
    m_slot08.Notify(arg);
}

void PartyListenerContainer::vf10(const void* arg1, int arg2) {
    m_slot09.Notify(arg1, arg2);
}

void PartyListenerContainer::vf11(const void* arg) {
    m_slot10.Notify(arg);
}

void PartyListenerContainer::vf12() {
    m_slot11.Notify();
}

void PartyListenerContainer::vf13(const void* arg) {
    m_slot12.Notify(arg);
}

void PartyListenerContainer::vf14(int arg1, unsigned short arg2) {
    m_slot13.Notify(arg1, arg2);
}

void PartyListenerContainer::vf15(int arg) {
    m_slot14.Notify(arg);
}

void PartyListenerContainer::vf16(const void* arg) {
    m_slot15.Notify(arg);
}

void PartyListenerContainer::vf17(const void* arg) {
    m_slot16.Notify(arg);
}

void PartyListenerContainer::vf18(const void* arg1, const void* arg2) {
    m_slot17.Notify(arg1, arg2);
}

void PartyListenerContainer::vf19(const void* arg1, int arg2) {
    m_slot18.Notify(arg1, arg2);
}

PlayerListenerContainer::PlayerListenerContainer() {}

inline PlayerListenerContainer::~PlayerListenerContainer() {}

void PlayerListenerContainer::vf00(const void* arg) {
    m_slot00.Notify(arg);
}

void PlayerListenerContainer::vf01(const void* arg) {
    m_slot01.Notify(arg);
}

void PlayerListenerContainer::vf02(const void* arg1, const void* arg2) {
    m_slot02.Notify(arg1, arg2);
}

void PlayerListenerContainer::vf03(const void* arg1, const void* arg2) {
    m_slot03.Notify(arg1, arg2);
}

void PlayerListenerContainer::vf04(const void* arg1, bool arg2) {
    m_slot04.Notify(arg1, arg2);
}

void PlayerListenerContainer::vf05(int arg1, const void* arg2) {
    m_slot05.Notify(arg1, arg2);
}

void PlayerListenerContainer::vf06(int arg) {
    m_slot06.Notify(arg);
}

void PlayerListenerContainer::vf07() {
    m_slot07.Notify();
}

void PlayerListenerContainer::vf08(const void* arg) {
    m_slot08.Notify(arg);
}

void PlayerListenerContainer::vf09() {
    m_slot09.Notify();
}

PresentListenerContainer::PresentListenerContainer() {}

inline PresentListenerContainer::~PresentListenerContainer() {}

void PresentListenerContainer::vf00() {
    m_slot00.Notify();
}

void PresentListenerContainer::vf01(unsigned short arg1, unsigned short arg2) {
    m_slot01.Notify(arg1, arg2);
}

void PresentListenerContainer::vf02(const void* arg1, int arg2) {
    m_slot02.Notify(arg1, arg2);
}

void PresentListenerContainer::vf03(int arg1, const void* arg2) {
    m_slot03.Notify(arg1, arg2);
}

void PresentListenerContainer::vf04(int arg1, const void* arg2, const void* arg3) {
    m_slot04.Notify(arg1, arg2, arg3);
}

void PresentListenerContainer::vf05(int arg1, const void* arg2, const void* arg3) {
    m_slot05.Notify(arg1, arg2, arg3);
}

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
