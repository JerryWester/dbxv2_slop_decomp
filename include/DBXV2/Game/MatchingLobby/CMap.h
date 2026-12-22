#pragma once
#include <vector>
#include "ao/SysMsg.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {

namespace Lobby {
template <class T>
class CSingleton {
public:
    virtual ~CSingleton() {}

    // Creates the object on first use (0x1402fe050 for Lobby::CMap).
    static T* GetInstance() {
        if (!s_instance) s_instance = new (nullptr, -1, nullptr) T;
        return s_instance;
    }
    static T* s_instance;
};
}  // namespace Lobby

namespace MatchingLobby {

struct MMapSub3E8B0 {
    ~MMapSub3E8B0();  // sub_14003e8b0 (0x18B)
    unsigned char m_data[0x18];
};

struct MMapSub70770 {
    ~MMapSub70770();  // sub_140070770 (0x18B)
    unsigned char m_data[0x18];
};

struct MMapList218 {
    ~MMapList218() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1403fa270
    void* m_head;
    unsigned __int64 m_size;
};

struct MMapSub41A50 {
    ~MMapSub41A50();  // sub_140041a50 (0x20B)
    unsigned char m_data[0x20];
};

// A number, -1 when unset, and a list. Both bodies are in another file than CMap.
struct MMapSub3FE2E0 {
    MMapSub3FE2E0();   // 0x1403fe2c0
    ~MMapSub3FE2E0();  // 0x1403fe2e0
    int m_index;                            // +0x00
    std::vector<unsigned __int64> m_items;  // +0x08, GUESS: element type
};

class MMapOwnedObj {
public:
    virtual ~MMapOwnedObj() {}
};

class CMap : public Lobby::CSingleton<CMap> {
public:
    virtual ~CMap();

private:
    void Finalize();  // sub_140457e60

    ao::CSysMsgListenerList m_listeners;   // +0x08..+0x1f
    unsigned char m_pad20[0x28];           // +0x20..+0x47
    MMapSub3E8B0 m_sub48;                  // +0x48..+0x5f
    MMapSub70770 m_sub60;                  // +0x60..+0x77
    MMapSub70770 m_sub78;                  // +0x78..+0x8f
    MMapSub70770 m_sub90;                  // +0x90..+0xa7
    unsigned char m_pada8[0x08];           // +0xa8..+0xaf
    MMapSub70770 m_subb0;                  // +0xb0..+0xc7
    MMapSub70770 m_subc8;                  // +0xc8..+0xdf
    unsigned char m_pade0[0x10];           // +0xe0..+0xef
    MMapSub3E8B0 m_subf0;                  // +0xf0..+0x107
    unsigned char m_pad108[0x110];         // +0x108..+0x217
    MMapList218 m_list218;                 // +0x218..+0x227
    MMapSub3E8B0 m_sub228;                 // +0x228..+0x23f
    unsigned char m_pad240[0x18];          // +0x240..+0x257
    MMapSub41A50 m_sub258;                 // +0x258..+0x277
    unsigned char m_pad278[0x08];          // +0x278..+0x27f
    MMapSub41A50 m_sub280;                 // +0x280..+0x29f
    unsigned char m_pad2a0[0x20];          // +0x2a0..+0x2bf
    ao::SysMsgListener* m_unk2c0;          // +0x2c0
    ao::SysMsgListener* m_unk2c8;          // +0x2c8
    ao::SysMsgListener* m_unk2d0;          // +0x2d0
    ao::SysMsgListener* m_unk2d8;          // +0x2d8
    MMapSub3E8B0 m_sub2e0;                 // +0x2e0..+0x2f7
    MMapOwnedObj* m_unk2f8;                // +0x2f8
    MMapOwnedObj* m_unk300;                // +0x300
    MMapOwnedObj* m_unk308;                // +0x308
    MMapOwnedObj* m_unk310;                // +0x310
    MMapOwnedObj* m_unk318;                // +0x318
    XG::Monitor m_monitor;                 // +0x320..+0x347
    unsigned char m_pad348[0x10];          // +0x348..+0x357
    MMapSub3FE2E0 m_sub358;                // +0x358
};

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
