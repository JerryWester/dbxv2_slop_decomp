#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Quest {

struct CastVec16 {
    unsigned __int64 a;
    unsigned __int64 b;
};

struct CastSub208;

struct CastListStorage {
    ~CastListStorage();  // sub_140046b10 (std::list<ao::SysMsgListener*>::~list)
    void* m_head;
    unsigned __int64 m_size;
};

struct CastListenerList {
    void Clear();  // sub_140153b80
    ~CastListenerList() { Clear(); }

    CastListStorage m_list;  // +0x00 (size 0x10)
    int m_flag;              // +0x10
    int m_pad14;             // +0x14
};

class CastConductor {
public:
    virtual ~CastConductor();

private:
    void Finalize();  // sub_1407e2b50
    static void ClearVec8(std::vector<void*>& v);      // sub_1404bbeb0
    static void ClearVec16(std::vector<CastVec16>& v); // sub_14006eb90

    CastListenerList m_listener_list;      // +0x008 (0x18B)
    unsigned char m_pad020[0x08];          // +0x020
    std::vector<void*> m_vec028;           // +0x028
    std::vector<CastVec16> m_vec040;       // +0x040
    std::vector<CastVec16> m_vec058;       // +0x058
    std::vector<void*> m_vec070;           // +0x070
    std::vector<void*> m_vec088;           // +0x088
    std::vector<void*> m_vec0a0;           // +0x0a0
    unsigned char m_pad0b8[0x08];          // +0x0b8
    std::vector<void*> m_vec0c0;           // +0x0c0
    std::vector<void*> m_vec0d8;           // +0x0d8
    std::vector<void*> m_vec0f0;           // +0x0f0
    std::vector<void*> m_vec108;           // +0x108
    std::vector<void*> m_vec120;           // +0x120
    std::vector<void*> m_vec138;           // +0x138
    unsigned char m_pad150[0x70];          // +0x150
    std::vector<void*> m_vec1c0;           // +0x1c0
    std::vector<void*> m_vec1d8;           // +0x1d8
    unsigned char m_pad1f0[0x18];          // +0x1f0
    std::vector<CastSub208*> m_vec208;     // +0x208
    std::vector<CastSub208*> m_vec220[5];  // +0x220..+0x298
    unsigned char m_pad298[0x78];          // +0x298
    XG::Monitor m_monitor;                 // +0x310
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
