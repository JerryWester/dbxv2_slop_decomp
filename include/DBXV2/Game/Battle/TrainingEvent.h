#pragma once
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "ao/SysMsg.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

class TrainingOwnedObj {
public:
    virtual ~TrainingOwnedObj() {}
};

class TrainingEvent {
public:
    virtual ~TrainingEvent();

private:
    ao::CSysMsgListenerList m_listeners;   // +0x08..+0x1f
    void* m_unk20;                         // +0x20
    void* m_unk28;                         // +0x28
    unsigned char m_pad30[0x58];           // +0x30..+0x87
    ao::SysMsgListener* m_objs88[2];       // +0x88..+0x97
    unsigned char m_pad98[0x28];           // +0x98..+0xbf
    CharacterFileTable* m_char_files;      // +0xc0
    void* m_unkc8;                         // +0xc8
    unsigned char m_padd0[0x20];           // +0xd0..+0xef
    TrainingOwnedObj* m_unkf0;             // +0xf0
    std::vector<int> m_vecf8;              // +0xf8..+0x10f
    unsigned __int64 m_unk110;             // +0x110
    void* m_sound118;                      // +0x118
    unsigned char m_pad120[0x10];          // +0x120..+0x12f
    XG::Monitor m_monitor;                 // +0x130..+0x157
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
