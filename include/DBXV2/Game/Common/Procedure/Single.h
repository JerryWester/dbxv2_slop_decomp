#pragma once

namespace XG {
namespace Game {
namespace Common {
namespace Procedure {

// RTTI: SingleBase (vtable 0x140f9f600) is the root of every
// Procedure::Single<T> menu procedure. Its destructor (sub_1402a8f90) only
// restores the vtable. MenuTitleDLCList's constructor shows that the
// SingleBase/Single<T> part ends at +0x48. Which of those bytes belong to
// SingleBase and which to Single<T> is not recovered yet.
class SingleBase {
public:
    virtual ~SingleBase();  // sub_1402a8f90
    // Original root table has a pure callback slot after the deleting entry.
    // GUESS: name; the update provider dispatches it with only this.
    virtual void vf01() = 0;
    // GUESS: name. External counter/timer update dispatching vf01().
    void Update();

private:
    unsigned char m_opaque08[0x40];  // +0x08..+0x48
};

// RTTI: Single<T> derives directly from SingleBase. Its destructor is inline
// and only restores Single<T>'s own vtable before ~SingleBase, as seen in
// ??_G?$Single@VMenuTitleDLCList@...@@ (0x1405fc890).
template <class T>
class Single : public SingleBase {
public:
    virtual ~Single() {}
    // External, type-specific callback. Construction/state split and callback
    // implementation remain unrecovered; this declares the observed slot1.
    void vf01() override;
};

}  // namespace Procedure
}  // namespace Common
}  // namespace Game
}  // namespace XG
