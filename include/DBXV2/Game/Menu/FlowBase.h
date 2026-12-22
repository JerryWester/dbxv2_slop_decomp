#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Agent {
namespace Client {
// Receiver of finished searches of the network client (vtable 0x1410b5520).
// GUESS: slot names and the argument type; the dispatcher is not reviewed.
class ISearchListener {
public:
    virtual void vf00(const void* result) = 0;
    virtual void vf01(const void* result) = 0;
    virtual void vf02(const void* result) = 0;
    virtual void vf03(const void* result) = 0;
    virtual void vf04(const void* result) = 0;
    virtual void vf05(const void* result) = 0;
    virtual void vf06(const void* result) = 0;
    virtual void vf07(const void* result) = 0;
    virtual ~ISearchListener() {}
};
}
}

namespace Menu {
class RecordMain;

// The listener lies at 0x1e0, eight bytes after the known end of OggyBase.
// GUESS: storage or alignment that belongs to OggyBase itself; several other
// menus carry the same eight bytes as their first member.
class FlowOggyBase : public OggyBase {
protected:
    FlowOggyBase(int file_count, int slot_count) : OggyBase(file_count, slot_count) {}
    unsigned char m_unknown1d8[8];
};

// Base of the menu flows that run a search or show a list and then open the
// record screen of the selected player. The current step is a pointer to a
// member function. GUESS: method and member names.
class FlowBase : public FlowOggyBase, public Agent::Client::ISearchListener {
public:
    typedef void (FlowBase::*State)();

    FlowBase();
    ~FlowBase() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    virtual void Start() = 0;        // [18]
    virtual void Finish();           // [19]
    virtual void Cancel();           // [20]
    virtual void OpenRecord();       // [21]
    virtual void UpdateRecord();     // [22]
    virtual void CloseRecord() = 0;  // [23]
    virtual void RemoveListener();   // [24]
    virtual void StopSearch();       // [25]
    virtual int IsSearching();       // [26]

    void vf00(const void* result) override {}
    void vf01(const void* result) override {}
    void vf02(const void* result) override {}
    void vf03(const void* result) override {}
    void vf04(const void* result) override {}
    void vf05(const void* result) override {}
    void vf06(const void* result) override {}
    void vf07(const void* result) override {}

    int GetResult();
    const void* GetTarget();

protected:
    void SetState(const State& state);

    State m_state1e8;
    const void* m_target1f8;  // record the opened screen shows
    int m_target_type200;
    int m_result204;
    RecordMain* m_record208;
    int m_value210;
};
static_assert(sizeof(FlowBase) == 0x218, "flow base extent");
}
}
}
