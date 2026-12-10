#pragma once
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;

namespace Utility {

template <class T>
class CDataManager {
public:
    virtual ~CDataManager() {
        if (m_buf20) {
            XG::HeapFree(m_buf20);
            m_buf20 = nullptr;
        }
        if (m_buf18) {
            XG::HeapFree(m_buf18);
            m_buf18 = nullptr;
        }
        m_unk10 = 0;
    }

    unsigned __int64 m_unk10;  // +0x08 (parent +0x10)
    void* m_buf18;             // +0x10 (parent +0x18)
    void* m_buf20;             // +0x18 (parent +0x20)
};

}  // namespace Utility

// Opaque STL container destructors (out-of-line in retail DBXV2):
//   sub_14003e8b0 (0x20B), sub_140046b10 (0x10B),
//   sub_1400577f0 (0x18B), sub_14006f480 (0x18B).
struct LobbyContainer20 {
    ~LobbyContainer20();
    unsigned char m_data[0x20];
};

struct LobbyContainer10 {
    ~LobbyContainer10();
    unsigned char m_data[0x10];
};

struct LobbyVectorA {
    ~LobbyVectorA();
    unsigned char m_data[0x18];
};

struct LobbyVectorB {
    ~LobbyVectorB();
    unsigned char m_data[0x18];
};

class ILobbyCharaManager {
public:
    virtual ~ILobbyCharaManager();
    virtual void vf01() {}
    virtual void vf02() {}
    virtual void vf03();

    Utility::CDataManager<ILobbyChara> m_data_mgr;  // +0x08..+0x27
    LobbyVectorB m_vec28;                           // +0x28..+0x3f
    LobbyContainer20 m_str40;                       // +0x40..+0x5f
    LobbyContainer10 m_list60;                      // +0x60..+0x6f
    LobbyContainer20 m_str70;                       // +0x70..+0x8f
    unsigned char m_pad90[0x10];                    // +0x90..+0x9f
    LobbyContainer10 m_listA0;                      // +0xa0..+0xaf
    LobbyContainer20 m_strB0;                       // +0xb0..+0xcf
    unsigned char m_padD0[0x10];                    // +0xd0..+0xdf
    LobbyContainer10 m_listE0;                      // +0xe0..+0xef
    LobbyContainer20 m_strF0;                       // +0xf0..+0x10f
    unsigned char m_pad110[0x10];                   // +0x110..+0x11f
    LobbyContainer10 m_list120;                     // +0x120..+0x12f
    LobbyContainer20 m_str130;                      // +0x130..+0x14f
    unsigned char m_pad150[0x260];                  // +0x150..+0x3af
    LobbyVectorA m_vec3b0;                          // +0x3b0..+0x3c7
    LobbyVectorA m_vec3c8;                          // +0x3c8..+0x3df
    LobbyVectorA m_vec3e0;                          // +0x3e0..+0x3f7
    LobbyVectorA m_vec3f8;                          // +0x3f8..+0x40f
    LobbyVectorA m_vec410;                          // +0x410..+0x427
    LobbyVectorA m_vec428;                          // +0x428..+0x43f
    LobbyVectorA m_vec440;                          // +0x440..+0x457
    LobbyVectorA m_vec458;                          // +0x458..+0x46f
    unsigned __int64 m_unk470;                      // +0x470
    unsigned __int64 m_unk478;                      // +0x478
    unsigned int m_unk480;                          // +0x480
    unsigned char m_pad484[0x1c];                   // +0x484..+0x49f
    LobbyVectorB m_vec4a0[4];                       // +0x4a0..+0x4ff
    LobbyContainer20 m_str500;                      // +0x500..+0x51f
    XG::Monitor m_monitor;                          // +0x520..+0x547
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
