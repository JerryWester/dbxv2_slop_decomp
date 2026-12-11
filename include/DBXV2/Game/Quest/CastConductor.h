#pragma once
#include <list>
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

// GUESS: element type; only the 8-byte size is known. Its vector(n)
// constructor (sub_1406bf890) differs from the void* one (sub_140240e10).
struct CastElem070 {
    unsigned __int64 m_value;
};

// The list frees its nodes through the shared out-of-line
// std::list<void*> destructor (sub_140046b10).
struct CastListenerList {
    CastListenerList() : m_flag(1) {}
    void Clear();  // sub_140153b80
    ~CastListenerList() { Clear(); }

    std::list<void*> m_list;  // +0x00 (size 0x10; _Buynode0 sub_140047200)
    int m_flag;               // +0x10
    int m_pad14;              // +0x14
};

// The listener list is a non-polymorphic base at +0x08: the constructor
// stores the vtable only after building it.
class CastConductor : public CastListenerList {
public:
    CastConductor();
    virtual ~CastConductor();

private:
    void Finalize();  // sub_1407e2b50
    static void ClearVec8(std::vector<void*>& v);      // sub_1404bbeb0
    static void ClearVec16(std::vector<CastVec16>& v); // sub_14006eb90

    void* m_unk020;                        // +0x020
    std::vector<void*> m_vec028;           // +0x028
    std::vector<CastVec16> m_vec040;       // +0x040
    std::vector<CastVec16> m_vec058;       // +0x058
    std::vector<CastElem070> m_vec070;     // +0x070
    std::vector<void*> m_vec088;           // +0x088
    std::vector<void*> m_vec0a0;           // +0x0a0
    void* m_unk0b8;                        // +0x0b8
    std::vector<void*> m_vec0c0;           // +0x0c0
    std::vector<void*> m_vec0d8;           // +0x0d8
    std::vector<void*> m_vec0f0;           // +0x0f0
    std::vector<void*> m_vec108;           // +0x108
    std::vector<void*> m_vec120;           // +0x120
    std::vector<void*> m_vec138;           // +0x138
    void* m_unk150[14];                    // +0x150
    std::vector<void*> m_vec1c0;           // +0x1c0
    std::vector<void*> m_vec1d8;           // +0x1d8
    void* m_unk1f0;                        // +0x1f0
    void* m_unk1f8;                        // +0x1f8
    void* m_unk200;                        // +0x200
    std::vector<CastSub208*> m_vec208;     // +0x208
    std::vector<CastSub208*> m_vec220[5];  // +0x220..+0x298
    void* m_unk298[14];                    // +0x298
    void* m_unk308;                        // +0x308
    XG::Monitor m_monitor;                 // +0x310
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG

namespace std {
extern template list<void*>::~list();
}
