#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// Binary combo script file header (32-byte entries starting at m_entriesOffset0c).
// GUESS: struct and member names.
struct BattleAIComboEntry {
    unsigned char m_pad00[0x10];
    unsigned int m_flags10;          // +0x10 (bit5=skipFirst, bit6=absPos, bit7=relPos, bit8=targetDir)
    unsigned int m_duration14;       // +0x14 (in 60fps frames)
    unsigned int m_posOffset18;      // +0x18 (offset from file base to 3x 16-byte pos/angle)
    unsigned int m_tracksOffset1c;   // +0x1c (offset from file base to 3x 6x 8-byte track headers)
};
static_assert(sizeof(BattleAIComboEntry) == 0x20, "BattleAIComboEntry size");

struct BattleAIComboPos {
    float x;
    float y;
    float z;
    float angle;
};
static_assert(sizeof(BattleAIComboPos) == 0x10, "BattleAIComboPos size");

struct BattleAIComboTrackHeader {
    unsigned short m_unk00;          // +0x00
    unsigned short m_count02;        // +0x02
    unsigned int m_dataOffset04;     // +0x04 (>= 8: offset from file base)
};
static_assert(sizeof(BattleAIComboTrackHeader) == 0x08, "BattleAIComboTrackHeader size");

struct BattleAIComboTrackSpan {
    unsigned int m_start00;          // +0x00
    unsigned int m_end04;            // +0x04
    unsigned int m_value08;          // +0x08
};
static_assert(sizeof(BattleAIComboTrackSpan) == 0x0c, "BattleAIComboTrackSpan size");

struct BattleAIComboStickFrame {
    unsigned int m_unk00;            // +0x00
    float m_stickX04;                // +0x04
    float m_stickY08;                // +0x08
};
static_assert(sizeof(BattleAIComboStickFrame) == 0x0c, "BattleAIComboStickFrame size");

struct BattleAIComboFile {
    unsigned char m_pad00[0x08];
    int m_entryCount08;              // +0x08
    unsigned int m_entriesOffset0c;  // +0x0c (>= 0x10)
};

// RTTI TtlBattleAICombo (vtable 0x14111b7c0, 1 slot, 0x38 bytes):
// plays scripted 3-actor AI combo sequences from a BattleAIComboFile.
// GUESS: method and member names.
class TtlBattleAICombo {
public:
    explicit TtlBattleAICombo(const BattleAIComboFile* file);  // 0x140872620
    virtual ~TtlBattleAICombo();                               // 0x140872660 (deleting 0x140872670)

    void Start(int comboIndex);                                // 0x1408726b0
    void SetFile(const BattleAIComboFile* file);               // 0x1408726e0
    void SetSlotId(int index, int slotId);                     // 0x1408726f0
    void Stop();                                               // 0x140872710
    void Update();                                             // 0x140872720

private:
    void SetControlEnabled(int enabled);                       // 0x140872770
    void SetupPositions();                                     // 0x1408727f0
    void StepFrame();                                          // 0x140872a90

    int m_state08;                    // +0x08 (0=idle, 1=starting, 2=playing)
    const BattleAIComboFile* m_file10;// +0x10
    int m_comboIndex18;               // +0x18
    float m_frame1c;                  // +0x1c
    int m_slotIds20[3];               // +0x20
    int m_skipFirst2c[3];             // +0x2c
};
static_assert(sizeof(TtlBattleAICombo) == 0x38, "TtlBattleAICombo size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
