#pragma once
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "Job/Helper.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

class TrainingOwnedObj {
public:
    virtual ~TrainingOwnedObj() {}
};

// RTTI: TrainingEvent with the nonpolymorphic Job::Helper base at +0x08.
class TrainingEvent : public Job::Helper {
public:
    TrainingEvent();
    virtual ~TrainingEvent();

private:
    void* m_unk20;                         // +0x20
    void* m_unk28;                         // +0x28
    void* m_unk30;                         // +0x30
    void* m_unk38;                         // +0x38
    void* m_unk40;                         // +0x40
    int m_unk48;                           // +0x48
    int m_unk4c;                           // +0x4c
    int m_unk50;                           // +0x50
    int m_unk54;                           // +0x54
    int m_unk58;                           // +0x58
    int m_unk5c;                           // +0x5c
    int m_unk60;                           // +0x60
    int m_unk64;                           // +0x64
    int m_unk68;                           // +0x68
    int m_unk6c;                           // +0x6c
    int m_unk70;                           // +0x70
    int m_unk74;                           // +0x74
    int m_unk78;                           // +0x78
    int m_unk7c;                           // +0x7c
    void* m_unk80;                         // +0x80
    Job::HandlePrefix* m_jobs88[2];        // +0x88..+0x97
    void* m_unk98;                         // +0x98
    void* m_unka0;                         // +0xa0
    int m_unka8;                           // +0xa8
    int m_unkac;                           // +0xac
    void* m_unkb0;                         // +0xb0
    int m_unkb8;                           // +0xb8
    int m_unkbc;                           // +0xbc
    CharacterFileTable* m_char_files;      // +0xc0
    void* m_unkc8;                         // +0xc8
    void* m_unkd0;                         // +0xd0
    void* m_unkd8;                         // +0xd8
    int m_unke0;                           // +0xe0
    int m_unke4;                           // +0xe4
    int m_unke8;                           // +0xe8
    TrainingOwnedObj* m_unkf0;             // +0xf0
    std::vector<int> m_vecf8;              // +0xf8..+0x10f
    int m_unk110;                          // +0x110
    void* m_sound118;                      // +0x118
    void* m_unk120;                        // +0x120
    int m_unk128;                          // +0x128
    XG::Monitor m_monitor;                 // +0x130..+0x157
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
