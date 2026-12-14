#include "Game/Battle/CPacketQuestCast.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketQuestCast::CPacketQuestCast(const NePacketHead* payload) : NetPacketBase(payload, 0x6c) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast::~CPacketQuestCast() {
}

CPacketQuestCast* CPacketQuestCast::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast(data, size);
}

CPacketQuestCast_AreaChange::CPacketQuestCast_AreaChange(const NePacketHead* payload) : NetPacketBase(payload, 0x1c) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_AreaChange::~CPacketQuestCast_AreaChange() {
}

CPacketQuestCast_AreaChange* CPacketQuestCast_AreaChange::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_AreaChange(data, size);
}

CPacketQuestCast_Damage::CPacketQuestCast_Damage(const NePacketHead* payload) : NetPacketBase(payload, 0x1c) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_Damage::~CPacketQuestCast_Damage() {
}

CPacketQuestCast_Damage* CPacketQuestCast_Damage::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_Damage(data, size);
}

CPacketQuestCast_Dead::CPacketQuestCast_Dead(const NePacketHead* payload) : NetPacketBase(payload, 0x14) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_Dead::~CPacketQuestCast_Dead() {
}

CPacketQuestCast_Dead* CPacketQuestCast_Dead::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_Dead(data, size);
}

CPacketQuestCast_Event::CPacketQuestCast_Event(const NePacketHead* payload) : NetPacketBase(payload, 0x20) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_Event::~CPacketQuestCast_Event() {
}

CPacketQuestCast_Event* CPacketQuestCast_Event::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_Event(data, size);
}

CPacketQuestCast_Paramater::CPacketQuestCast_Paramater(const NePacketHead* payload) : NetPacketBase(payload, 0x1c) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_Paramater::~CPacketQuestCast_Paramater() {
}

CPacketQuestCast_Paramater* CPacketQuestCast_Paramater::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_Paramater(data, size);
}

CPacketQuestCast_Rebirth::CPacketQuestCast_Rebirth(const NePacketHead* payload) : NetPacketBase(payload, 0x14) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_Rebirth::~CPacketQuestCast_Rebirth() {
}

CPacketQuestCast_Rebirth* CPacketQuestCast_Rebirth::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_Rebirth(data, size);
}

CPacketQuestCast_Replace::CPacketQuestCast_Replace(const NePacketHead* payload) : NetPacketBase(payload, 0x18) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_Replace::~CPacketQuestCast_Replace() {
}

CPacketQuestCast_Replace* CPacketQuestCast_Replace::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_Replace(data, size);
}

CPacketQuestCast_RisanParentChange::CPacketQuestCast_RisanParentChange(const NePacketHead* payload) : NetPacketBase(payload, 0x18) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQuestCast_RisanParentChange::~CPacketQuestCast_RisanParentChange() {
}

CPacketQuestCast_RisanParentChange* CPacketQuestCast_RisanParentChange::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQuestCast_RisanParentChange(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
