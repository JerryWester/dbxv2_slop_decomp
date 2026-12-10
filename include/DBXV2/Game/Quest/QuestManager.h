#pragma once
#include "Eva/EmRandom.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Quest {

struct QuestMgrList08 {
    ~QuestMgrList08();  // sub_140046b10 (0x10B)
    void Clear();       // sub_140153b80
    unsigned char m_data[0x10];
};

class QuestListenerBase08 {
public:
    ~QuestListenerBase08() { m_list.Clear(); }
    QuestMgrList08 m_list;  // +0x00 (QuestManager +0x08)
};

struct QuestMgrSub41A50 {
    ~QuestMgrSub41A50();  // sub_140041a50
    unsigned char m_data[0x30];
};

struct QuestSlotObj {
    unsigned char m_pad00[0xb0];
    QuestMgrSub41A50 m_sub_b0;  // +0xb0
};

struct QuestSlotEntry {
    QuestSlotObj* ptr;
    __int64 unk08;
    int unk10;
};

struct QuestMgrSub70770 {
    ~QuestMgrSub70770();  // sub_140070770 (0x18B)
    unsigned char m_data[0x18];
};

struct QuestMgrSub6BCFE0 {
    ~QuestMgrSub6BCFE0();  // sub_1406bcfe0
    unsigned char m_data[0x08];
};

struct QuestMgrSub577F0 {
    ~QuestMgrSub577F0();  // sub_1400577f0 (0x18B)
    unsigned char m_data[0x18];
};

class QuestManager : public QuestListenerBase08, public Singleton<QuestManager> {
public:
    virtual ~QuestManager();
    void Finalize();  // sub_14080d4d0

private:
    unsigned char m_pad18[0x08];       // +0x18..+0x1f
    QuestMgrSub70770 m_sub20;          // +0x20..+0x37
    QuestMgrSub70770 m_sub38;          // +0x38..+0x4f
    QuestMgrSub70770 m_sub50;          // +0x50..+0x67
    QuestMgrSub70770 m_sub68;          // +0x68..+0x7f
    QuestMgrSub6BCFE0 m_sub80;         // +0x80
    unsigned char m_pad88[0x3a0];      // +0x88..+0x427
    QuestMgrSub577F0 m_sub428;         // +0x428..+0x43f
    unsigned char m_pad440[0x38];      // +0x440..+0x477
    QuestMgrSub577F0 m_sub478;         // +0x478..+0x48f
    unsigned char m_pad490[0x08];      // +0x490..+0x497
    QuestSlotEntry m_slots498[7];      // +0x498..+0x53f
    QuestSlotEntry m_slots540[2];      // +0x540..+0x56f
    QuestSlotEntry m_slots570[20];     // +0x570..+0x74f
    Eva::EmRandom m_random;            // +0x750..+0x75f
    unsigned char m_pad760[0x380];     // +0x760..+0xadf
    QuestMgrSub41A50 m_subae0;         // +0xae0..+0xb0f
    QuestMgrSub70770 m_subb10;         // +0xb10..+0xb27
    QuestMgrSub70770 m_subb28;         // +0xb28..+0xb3f
    QuestMgrSub70770 m_subb40;         // +0xb40..+0xb57
    QuestMgrSub70770 m_subb58;         // +0xb58..+0xb6f
    unsigned char m_padb70[0x08];      // +0xb70..+0xb77
    XG::Monitor m_monitor;             // +0xb78..+0xb9f
    void* m_sound_ba0;                 // +0xba0
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
