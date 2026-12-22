#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG {
namespace Game {
namespace Menu {
struct RecordPlayerInfo;
struct SearchSource1ce0;
struct SearchSource2130;
struct SearchSource2200;
struct SearchSource22d0;
}

namespace Agent {
namespace Client {
// Receiver of finished searches of the network client (vtable 0x1410b5520).
// GUESS: slot names. Slot 0 gets the record of one player, slots 1 and 2 a list
// of found avatars, slot 3 a list of found parties, slot 5 the list of
// favorites and slot 6 the result of a change to the favorites; the arguments
// of slots 4 and 7 are not known.
class ISearchListener {
public:
    virtual void vf00(const Menu::RecordPlayerInfo* player, int is_found) = 0;
    virtual void vf01(const std::vector<Menu::SearchSource2130>& found) = 0;
    virtual void vf02(const std::vector<Menu::SearchSource2200>& found) = 0;
    virtual void vf03(const std::vector<Menu::SearchSource22d0>& found) = 0;
    virtual void vf04(const void* result) = 0;
    virtual void vf05(const std::vector<Menu::SearchSource1ce0>& found) = 0;
    virtual void vf06(int is_done) = 0;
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
    virtual int IsAvailable();       // [26]

    void vf00(const RecordPlayerInfo* player, int is_found) override {}
    void vf01(const std::vector<Menu::SearchSource2130>& found) override {}
    void vf02(const std::vector<Menu::SearchSource2200>& found) override {}
    void vf03(const std::vector<Menu::SearchSource22d0>& found) override {}
    void vf04(const void* result) override {}
    void vf05(const std::vector<Menu::SearchSource1ce0>& found) override {}
    void vf06(int is_done) override {}
    void vf07(const void* result) override {}

    int GetResult();
    unsigned __int64 GetTargetId();

protected:
    void SetState(const State& state);

    State m_state1e8;
    unsigned __int64 m_target_id1f8;  // player the record screen shows
    int m_target_type200;
    int m_result204;
    RecordMain* m_record208;
    int m_value210;
};
static_assert(sizeof(FlowBase) == 0x218, "flow base extent");
}
}
}
