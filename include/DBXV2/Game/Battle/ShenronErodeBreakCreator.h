#pragma once
#include "Game/Battle/ShenronErode.h"
#include "Game/Battle/ShenronErodeBreak.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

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
