#pragma once
#include <cstddef>
#include <cstring>
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestInfomationWindow (vtable 0x141109988, one slot: the deleting
// destructor). The messages the game shows during a quest beside the
// conversations: it keeps the messages that wait, puts the names of fighters
// into the text and hands one after the other to the panel of the battle
// display (Menu::Infomation).
// GUESS: method and member names.
}  // namespace Quest
namespace Menu {
class Infomation;
}
namespace Quest {

class QuestInfomationWindow {
public:
    enum { kEntryCount = 30 };  // to begin with, the list grows
    // What a mark in a text stands for.
    enum Mark { kMarkChara, kMarkTarget, kMarkLastHit, kMarkCount };

    QuestInfomationWindow();           // 0x1407bd3c0
    virtual ~QuestInfomationWindow();  // inlined into the deleting destructor 0x1407bd5d0
    int IsReady();                     // 0x1407bd630
    // Puts text with the first mark of this kind replaced by name into out.
    void ReplaceMark(std::wstring& out, int mark, const wchar_t* text, const wchar_t* name);  // 0x1407bd680
    // Returns the text of out, or null when a name is missing.
    const wchar_t* ReplaceNames(std::wstring& out, const wchar_t* text, int player);  // 0x1407bdc90
    void Close();                                    // 0x1407be1e0
    // message: number of a talk of kind kSpecial. cast: who speaks, or -1.
    void Add(int type, int message, int cast);       // 0x1407be210
    void Update();                                   // 0x1407be360, shows the next message

private:
    struct Entry {
        Entry() : type(0), message(-1), cast(-1) {}
        int type;  // for Menu::Infomation
        int message;
        int cast;
    };

    // Owns its entries.
    class EntryList {
    public:
        explicit EntryList(unsigned int capacity)
            : m_entries00(new (nullptr, -1, nullptr) Entry[capacity]), m_capacity08(capacity), m_count0c(0) {}
        ~EntryList() {
            Clear();
            if (m_entries00) {
                delete[] m_entries00;
            }
        }
        void Clear() { m_count0c = 0; }
        unsigned int GetCount() const { return m_count0c; }
        void Add(const Entry& entry) {
            if (m_count0c == m_capacity08) {
                Reserve(m_capacity08 * 2);
            }
            m_entries00[m_count0c] = entry;
            ++m_count0c;
        }
        // The last one added comes first.
        Entry& Pop() {
            if (m_count0c == 0) {
                return m_entries00[0];
            }
            --m_count0c;
            return m_entries00[m_count0c];
        }

    private:
        void Reserve(unsigned int capacity) {
            Entry* entries = new (nullptr, -1, nullptr) Entry[capacity];
            m_capacity08 = capacity;
            m_count0c = m_count0c < capacity ? m_count0c : capacity;
            memcpy(entries, m_entries00, m_count0c * sizeof(Entry));
            delete[] m_entries00;
            m_entries00 = entries;
        }

        Entry* m_entries00;
        unsigned int m_capacity08;
        unsigned int m_count0c;
    };

    static Menu::Infomation* GetWindow();

    EntryList m_entries08;
};
static_assert(sizeof(QuestInfomationWindow) == 0x18, "last member");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
