#pragma once

namespace XG {
namespace Game {
namespace Common {
namespace Procedure {

// RTTI: SingleBase (vtable 0x140f9f600) is the root of every
// Procedure::Single<T> menu procedure. Its destructor (sub_1402a8f90) only
// restores the vtable. The observed root fields end at +0x23; Single<T>
// places its state callback at +0x28 and its state-change flag at +0x40.
// The field at +0x10 and broader procedure API remain unrecovered.
class SingleBase {
public:
    // Out of line (0x1402a8f30): stores the vtable and zeroes +0x08..+0x23.
    SingleBase();
    virtual ~SingleBase();  // sub_1402a8f90
    // Original root table has a pure callback slot after the deleting entry.
    // GUESS: name; the update provider dispatches it with only this.
    virtual void vf01() = 0;
    // GUESS: name. Saturating counter/millisecond update dispatching vf01().
    void Update();

protected:
    // GUESS: names. Update() copies m_count14 to m_prev_count08, increments
    // it, and measures milliseconds since m_start18 into m_elapsed0c,
    // restarting the clock when m_restart20 is set.
    void ResetCount();    // 0x1402a91b0: m_count14 = 0
    void RestartTimer();  // 0x1402a91c0: m_restart20 = 1
    // GUESS: name. Out of line (ICF 0x140043140, returns +0x08); called by
    // DBStpExpend::StateResult to detect the first update of a state.
    int GetPrevCount() const;
    // GUESS: name. Out of line (ICF 0x1400431a0, returns +0x0c): milliseconds
    // since the last RestartTimer(), compared as unsigned by its callers.
    unsigned int GetElapsed() const;
    // GUESS: names. Step inside the current state, free for the derived class.
    // Out of line, folded into 0x1400433d0 and 0x140043410 (+0x10).
    int GetStep() const;
    void SetStep(int step);

private:
    int m_prev_count08;            // +0x08
    int m_elapsed0c;               // +0x0c
    int m_unk10;                   // +0x10
    unsigned int m_count14;        // +0x14
    unsigned __int64 m_start18;    // +0x18
    int m_restart20;               // +0x20
};

// RTTI: Single<T> derives directly from SingleBase. Its destructor is inline
// and only restores Single<T>'s own vtable before ~SingleBase, as seen in
// ??_G?$Single@VMenuTitleDLCList@...@@ (0x1405fc890).
//
// Single<T> adds a state member-function pointer at +0x28. T is incomplete
// where Single<T> is instantiated, so MSVC uses the 0x18-byte general
// pointer-to-member representation (PartnerCustomizeStatus's constructor
// copies 0x18 bytes, with -1 in the third word for the null value), then an
// int at +0x40 that is 0 after construction and 1 after a state change.
template <class T>
class Single : public SingleBase {
public:
    typedef void (T::*State)();

    Single() {
        SetState(nullptr);
        m_state_set40 = 0;
    }
    virtual ~Single() {}
    // External, type-specific callback. Its implementation remains
    // unrecovered; this declares the observed slot1.
    void vf01() override;

protected:
    void SetState(State state) {
        m_state28 = state;
        ResetCount();
        RestartTimer();
        m_state_set40 = 1;
    }
    // GUESS: name. Not inline: DBStpExpend's wait state tail-calls an
    // ICF-shared out-of-line copy (0x1404c3460) that clears the state.
    void Finish();

private:
    State m_state28;     // +0x28
    int m_state_set40;   // +0x40
};

template <class T>
void Single<T>::Finish() {
    SetState(nullptr);
}

}  // namespace Procedure
}  // namespace Common
}  // namespace Game
}  // namespace XG
