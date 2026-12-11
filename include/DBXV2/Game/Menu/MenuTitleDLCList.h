#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Game/Common/Procedure/Single.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/OggyDataValues.h"
#include <array>
#include <memory>
#include <string>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names. Opaque members, typed only by size and their out-of-line
// destructors as called from ~MenuTitleDLCList (0x1405fc6e0).
struct DLCListSeq18 {
    // The constructor (0x1405fc4f0) zeroes the three words inline.
    DLCListSeq18() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~DLCListSeq18();  // 0x1400577f0
    void* m_begin;
    void* m_end;
    void* m_cap;
};


class DLCListChild {
public:
    virtual ~DLCListChild();
};

struct DLCListShared;

class MenuTitleDLCList : public Common::Procedure::Single<MenuTitleDLCList> {
public:
    MenuTitleDLCList(void* arg50, void* arg58, void* arg60,
                     const std::shared_ptr<DLCListShared>& shared);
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
    // Value-initialized in the constructor (memset, then the aggregate's
    // array construction with nested EH states); elements use the shared
    // out-of-line wide-string constructor (0x1401bf220) and destructor
    // (sub_140049330).
    std::array<std::wstring, 4> m_slots;        // +0x0d0..+0x150
    XG::Monitor m_monitor;                      // +0x150 (0x28B)
    XG::OggyDataValues m_values;                // +0x178 (ctor 0x140797390, dtor 0x1407973f0)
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
