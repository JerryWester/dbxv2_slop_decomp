#include "Game/Lobby/CEventControl.h"
#include "Game/Lobby/CLobbyCharaManager.h"
#include "Game/Lobby/CLobbyScriptDataManager.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

// The first user of the managers makes them.
template void CSingleton<CLobbyCharaManager>::CreateInstance();                             // 0x1403bc050
template CLobbyCharaManager* CSingleton<CLobbyCharaManager>::GetInstance();                 // 0x1403bc240
template CLobbyScriptDataManager* CSingleton<CLobbyScriptDataManager>::GetInstance();       // 0x1403bc2c0

extern void* g_141568168;
extern void sub_1402c8d60(void* mgr, int a, int b);

CEventControl::~CEventControl() {
    if (m_unk670 != nullptr) {
        m_unk670->vf05();
        m_unk670 = nullptr;
    }
    if (m_unk678 != nullptr) {
        m_unk678->vf05();
        m_unk678 = nullptr;
    }
    if (m_unk668 != nullptr) {
        delete m_unk668;
        m_unk668 = nullptr;
    }
    sub_1402c8d60(g_141568168, 0, 0);
    if (m_unk680 != nullptr) {
        delete m_unk680;
        m_unk680 = nullptr;
    }
    std::vector<EventVecElem16>().swap(m_vec70);
    if (m_unk68 != nullptr) {
        delete m_unk68;
        m_unk68 = nullptr;
    }
    if (m_unk650 != nullptr) {
        delete m_unk650;
        m_unk650 = nullptr;
    }
    if (m_unk658 != nullptr) {
        delete m_unk658;
        m_unk658 = nullptr;
    }
    if (m_unk640 == 0 && m_unk638 != nullptr) {
        delete m_unk638;
        m_unk638 = nullptr;
    }
}

void CEventControl::vf02() {
    std::vector<EventVecElem16>().swap(m_vec70);
    if (m_unk68 != nullptr) {
        delete m_unk68;
        m_unk68 = nullptr;
    }
    if (m_unk650 != nullptr) {
        delete m_unk650;
        m_unk650 = nullptr;
    }
    if (m_unk658 != nullptr) {
        delete m_unk658;
        m_unk658 = nullptr;
    }
    if (m_unk640 == 0 && m_unk638 != nullptr) {
        delete m_unk638;
        m_unk638 = nullptr;
    }
}

void CEventControl::vf03(int value) {
    m_unk94 = value;
}

std::string CEventControl::sub_1403bc360() {
    if (m_unk68 == nullptr) return "";
    return m_unk68->sub_14041a4e0();
}

std::string CEventControl::sub_1403bc3c0() {
    if (m_unk68 == nullptr) return "";
    return m_unk68->sub_14041a4f0();
}

void* CEventControl::sub_1403bc420() {
    return &m_unk660;
}

void CEventControl::SetElement(unsigned char index, int value) {
    m_vec70[index].m_unk00 = value;
    m_vec70[index].m_unk04 = 0;
    m_vec70[index].m_unk08 = -1;
    m_vec70[index].m_unk0c = 0;
}

void CEventControl::SetElementNum(unsigned char num) {
    m_vec70.resize(num);
}

void CEventControl::sub_1403bc4a0(const int& value) {
    m_unk8c = value;
}

void CEventControl::sub_1403bc4c0(int value) {
    m_unk88 = value;
}

void CEventControl::SetSlots(const std::unordered_map<unsigned char, EventSlot30>& slots) {
    for (const auto& entry : slots) {
        EventSlot30& slot = m_slots[entry.first];
        slot.m_unk08 = entry.second.m_unk08;
        slot.m_unk0c = entry.second.m_unk0c;
        slot.m_str10 = entry.second.m_str10.c_str();
    }
}

void CEventControl::vf01(float value) {
    m_unk0c = value;
    sub_1404115d0();
}

void CEventControl::vf02(void* arg) {
    if (m_unk68 != nullptr) {
        m_unk68->vf01();
    }
    if (m_unk648 != 0 && m_unk658 != nullptr) {
        m_unk658->vf03(arg);
    }
}

void CEventControl::vf03() {
    m_unk94 = 1;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
