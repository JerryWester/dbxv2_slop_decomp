#pragma once
#include <cstddef>

namespace XG {
namespace Game {
namespace Quest {

// The conversation file of a quest (.qbt). It holds talks of three kinds, then
// the entries of all talks, then the names of their messages. GUESS: all names.
class QuestTalkFile {
public:
    enum Kind { kNormal, kChoice, kSpecial, kKindCount };

    // One message of a talk.
    struct Entry {
        short m_unknown00;
        unsigned short m_otherTalk02;  // the choice that follows when the talk is broken off
        int m_nextTalk04;              // the choice that follows
        unsigned short m_state08;      // state of QuestBattleTalk
        short m_speaker0a;             // character id
        short m_costume0c;
        short m_face0e;
        short m_unknown10;
        short m_text12;                // -1: none
    };

    struct Talk {
        int m_id00;
        unsigned int m_firstEntry04;
        unsigned short m_entryCount08;
        int m_event0c;                 // these three go to the object at quest global +0x918
        int m_value10;
        int m_value14;
        unsigned char m_unknown18[0x28];
    };

    // A talk of kind kSpecial starts by itself when its condition holds
    // (QuestAutoTalk); the same size and first fields as Talk.
    struct AutoTalk {
        int m_id00;
        unsigned int m_firstEntry04;
        unsigned short m_entryCount08;
        int m_action0c;     // QuestAutoTalk::Action
        int m_times10;      // the condition acts when it holds for this time, 0: always
        int m_condition14;  // QuestAutoTalk::ConditionKind
        int m_test18;       // QuestAutoTalk::Test
        int m_number1c;     // of members, for the tests that count
        int m_stage20;      // for kOnStage
        int m_group24;      // QuestAutoTalk::Group
        int m_cast28;       // for kGroupOne
        int m_delay2c;      // in frames
        int m_flags30;      // 1: not twice in a row
        unsigned char m_unknown34[0xc];
    };

    struct Text {
        char m_name[0x20];
    };

    const Talk* GetTalk(unsigned int index) const {
        if (index < m_talkCount0c) {
            return GetTalks(m_normal18) + index;
        }
        return nullptr;
    }
    const Talk* GetChoice(unsigned int index) const {
        if (index < m_talkCount0c && index < m_choiceCount12) {
            return GetTalks(m_choice1c) + index;
        }
        return nullptr;
    }
    const AutoTalk* GetAutoTalk(unsigned int index) const {
        if (index < m_talkCount0c && index < m_specialCount14) {
            return reinterpret_cast<const AutoTalk*>(GetTalks(m_special20) + index);
        }
        return nullptr;
    }
    unsigned int GetAutoTalkCount() const { return m_specialCount14; }
    // Number of an auto talk among the talks of all kinds.
    int GetAutoTalkNumber(int index) const { return index + (m_choiceCount12 + m_kindCount10); }
    const Entry* GetAutoTalkEntry(unsigned int index) const {
        const AutoTalk* talk = GetAutoTalk(index);
        if (talk) {
            return GetEntries() + talk->m_firstEntry04;
        }
        return nullptr;
    }
    const Talk* GetTalkOfKind(int kind, unsigned int index) const;               // 0x1407b6190
    const Entry* GetEntry(unsigned int index, unsigned int entry) const;         // 0x1407b6140
    const Entry* GetEntryOfKind(int kind, unsigned int index, unsigned int entry) const;  // 0x1407b60e0
    const Entry* GetChoiceEntry(unsigned int index) const {
        const Talk* talk = GetChoice(index);
        if (talk) {
            return GetEntries() + talk->m_firstEntry04;
        }
        return nullptr;
    }
    const char* GetTextName(const Entry* entry) const {
        if (!entry || entry->m_text12 < 0) {
            return nullptr;
        }
        return reinterpret_cast<const Text*>(GetEntries() + m_entryCount0e)[entry->m_text12].m_name;
    }
    const Entry* GetEntries() const {
        return reinterpret_cast<const Entry*>(
            reinterpret_cast<const unsigned char*>(this) + sizeof(QuestTalkFile) +
            m_talkCount0c * sizeof(Talk));
    }

private:
    const Talk* GetTalks(unsigned int offset) const {
        return reinterpret_cast<const Talk*>(reinterpret_cast<const unsigned char*>(this) + offset);
    }

    unsigned char m_unknown00[0xc];
    unsigned short m_talkCount0c;
    unsigned short m_entryCount0e;
    unsigned short m_kindCount10;
    unsigned short m_choiceCount12;
    unsigned short m_specialCount14;
    unsigned int m_normal18;           // offsets of the talks of each kind
    unsigned int m_choice1c;
    unsigned int m_special20;
};
static_assert(sizeof(QuestTalkFile) == 0x24, "size of the header");
static_assert(sizeof(QuestTalkFile::Entry) == 0x14, "size of an entry");
static_assert(sizeof(QuestTalkFile::Talk) == 0x40, "size of a talk");
static_assert(sizeof(QuestTalkFile::AutoTalk) == 0x40, "size of a talk");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
