#pragma once
#include <cstddef>
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestInfomationWindow (vtable 0x141109988, one slot: the deleting
// destructor). The messages the game shows during a quest: it has a list of
// thirty entries and puts the names of fighters into the text of a message.
// GUESS: method and member names.
class QuestInfomationWindow {
public:
    enum { kEntryCount = 30 };
    // What a mark in a text stands for.
    enum Mark { kMarkChara, kMarkTarget, kMarkLastHit, kMarkCount };

    QuestInfomationWindow();           // 0x1407bd3c0
    virtual ~QuestInfomationWindow();  // inlined into the deleting destructor 0x1407bd5d0
    int IsReady();                     // 0x1407bd630
    // Puts text with the first mark of this kind replaced by name into out.
    void ReplaceMark(std::wstring& out, int mark, const wchar_t* text, const wchar_t* name);  // 0x1407bd680
    // Returns the text of out, or null when a name is missing.
    const wchar_t* ReplaceNames(std::wstring& out, const wchar_t* text, int player);  // 0x1407bdc90

private:
    struct Entry {
        int m_unknown0 = 0;
        int m_unknown4 = -1;
        int m_unknown8 = -1;
    };

    // Owns its entries.
    class EntryList {
    public:
        explicit EntryList(int capacity)
            : m_entries00(new (nullptr, -1, nullptr) Entry[capacity]), m_capacity08(capacity), m_count0c(0) {}
        ~EntryList() {
            Clear();
            if (m_entries00) {
                delete[] m_entries00;
            }
        }
        void Clear() { m_count0c = 0; }
        int GetCount() const { return m_count0c; }

    private:
        Entry* m_entries00;
        int m_capacity08;
        int m_count0c;  // GUESS: entries in use; IsReady needs 0
    };

    EntryList m_entries08;
};
static_assert(sizeof(QuestInfomationWindow) == 0x18, "last member");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
