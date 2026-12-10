#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Game/Common/Procedure/Single.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include <memory>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names. Opaque members, typed only by size and their out-of-line
// destructors as called from ~MenuTitleDLCList (0x1405fc6e0).
struct DLCListSeq18 {
    ~DLCListSeq18();  // 0x1400577f0
    unsigned char m_data[0x18];
};

struct DLCListSlot20 {
    ~DLCListSlot20();  // sub_140049330
    unsigned char m_data[0x20];
};

struct DLCListValues {
    ~DLCListValues();  // 0x1407973f0 (symbol guess: OggyDataValues)
    unsigned char m_data[0x28];
};

class DLCListChild {
public:
    virtual ~DLCListChild();
};

struct DLCListShared;

class MenuTitleDLCList : public Common::Procedure::Single<MenuTitleDLCList> {
public:
    virtual ~MenuTitleDLCList();

private:
    int m_unk48;                                // +0x048
    void* m_arg50;                              // +0x050 (constructor argument 1)
    void* m_arg58;                              // +0x058 (constructor argument 2)
    void* m_arg60;                              // +0x060 (constructor argument 3)
    Common::Message::File m_msg[1];             // +0x068 (0x10B)
    Battle::CharacterFileTable m_chara_files;   // +0x078 (0x20B)
    DLCListSeq18 m_seq98;                       // +0x098
    DLCListSeq18 m_seqb0;                       // +0x0b0
    __int64 m_unkc8;                            // +0x0c8 (constructor sets -1)
    DLCListSlot20 m_slots[4];                   // +0x0d0..+0x150
    XG::Monitor m_monitor;                      // +0x150 (0x28B)
    DLCListValues m_values;                     // +0x178 (0x28B)
    int m_unk1a0;                               // +0x1a0
    void* m_ptrs1a8[4];                         // +0x1a8..+0x1c8
    std::unique_ptr<DLCListChild> m_child1c8;   // +0x1c8
    std::unique_ptr<DLCListChild> m_child1d0;   // +0x1d0
    std::unique_ptr<DLCListChild> m_child1d8;   // +0x1d8
    int m_unk1e0;                               // +0x1e0
    int m_unk1e4;                               // +0x1e4
    void* m_unk1e8;                             // +0x1e8
    std::unique_ptr<DLCListChild> m_child1f0;   // +0x1f0
    std::shared_ptr<DLCListShared> m_shared;    // +0x1f8 (0x10B)
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
