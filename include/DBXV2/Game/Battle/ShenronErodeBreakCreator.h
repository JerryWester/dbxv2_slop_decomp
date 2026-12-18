#pragma once
#include "Game/Battle/ShenronErode.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// Parameter block passed to ShenronErodeCreator::Create.
// GUESS: struct and member names.
struct ShenronErodeCreateParam {
    unsigned char m_pad00[0x08];
    int m_type08;                 // +0x08 (1 = break erosion)
    unsigned char m_pad0c[0x04];
    void* m_unk10;                // +0x10
    int m_unk18;                  // +0x18
    float m_unk1c;                // +0x1c
};
static_assert(sizeof(ShenronErodeCreateParam) == 0x20, "ShenronErodeCreateParam size");

// Minimal caller ABI view for ShenronErodeBreak (0x30 bytes, inherits ShenronErode).
// Implemented in its own TU (0x14024ec30..).
class ShenronErodeBreak : public ShenronErode {
public:
    ShenronErodeBreak(unsigned char id, int unk18, float unk1c, void* unk10);  // 0x14024ec30
    void vf04() override;
    void vf05() override;

    unsigned char m_pad18[0x18];
};
static_assert(sizeof(ShenronErodeBreak) == 0x30, "ShenronErodeBreak size");

// RTTI ShenronErodeCreator (base of ShenronErodeBreakCreator, 2 vtable slots).
// GUESS: Create method name.
class ShenronErodeCreator {
public:
    virtual ~ShenronErodeCreator() = default;
    virtual int Create(ShenronErode** out, const ShenronErodeCreateParam* param) = 0;
};
static_assert(sizeof(ShenronErodeCreator) == 0x08, "ShenronErodeCreator size");

// RTTI ShenronErodeBreakCreator (vtable 0x140f98128, base ShenronErodeCreator, 0x10 bytes).
// GUESS: member name.
class ShenronErodeBreakCreator : public ShenronErodeCreator {
public:
    explicit ShenronErodeBreakCreator(int initialCount);  // 0x14024f500
    ~ShenronErodeBreakCreator() override;                 // 0x14024f520 (deleting 0x14024f530)

    int Create(ShenronErode** out, const ShenronErodeCreateParam* param) override;  // 0x14024f570

    int m_count08;  // +0x08
};
static_assert(sizeof(ShenronErodeBreakCreator) == 0x10, "ShenronErodeBreakCreator size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
