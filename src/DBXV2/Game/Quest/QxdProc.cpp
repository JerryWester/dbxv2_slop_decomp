#include "Game/Quest/QxdProc.h"

#include <string.h>

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

int sub_140819690();

namespace {

// GUESS: the quest system (dat_1415681b8) as these lookups see it.
struct QxdQuestSystem {
    QxdFile* GetQxdFile(int type);  // sub_14080e340
    unsigned char m_unknown000[0x928];
    QxdProc* m_qxd928;
};

}  // namespace

extern QxdQuestSystem* g_1415681b8;

// GUESS: two tables of 0x10 bytes; the second follows the first.
struct QxdTable {
    unsigned char m_unknown00[8];
    unsigned char m_entries08[8];
};

QxdProc::QxdProc() { m_state08.Clear(); }



void* QxdProc::GetTable(int type, int second, int part) {
    QxdFile* file = g_1415681b8->GetQxdFile(type);
    QxdTable* tables = file ? reinterpret_cast<QxdTable*>(reinterpret_cast<char*>(file) +
                                                           file->m_tableOffset2c)
                            : nullptr;
    if (tables) {
        QxdTable* table = second ? tables + 1 : tables;
        if (table) {
            if (part == 1) {
                return table->m_entries08;
            }
            if (part == 2) {
                return table;
            }
        }
    }
    return nullptr;
}

QxdQuest::Item* QxdProc::GetItem(int type, int id, int index) {
    QxdQuest* quest = FindQuest(type, id);
    if (quest && quest->m_itemCountb8 > index) {
        return &quest->GetItems()[index];
    }
    return nullptr;
}

int QxdProc::GetItemCount(int type, int id) {
    QxdQuest* quest = FindQuest(type, id);
    if (quest) {
        return quest->m_itemCountb8;
    }
    return 0;
}

int QxdProc::GetItemValue04(int type, int id, int index) {
    QxdQuest* quest = FindQuest(type, id);
    if (quest && quest->m_itemCountb8 > index) {
        return quest->GetItem(index)->m_value04;
    }
    return -1;
}

int QxdProc::GetItemValue06(int type, int id, int index) {
    QxdQuest* quest = FindQuest(type, id);
    if (quest && quest->m_itemCountb8 > index) {
        return quest->GetItem(index)->m_value06;
    }
    return -1;
}

int QxdProc::TestQuestFlags(int type, int id, int flags) {
    QxdQuest* quest = g_1415681b8->m_qxd928->FindQuest(type, id);
    if (quest) {
        return quest->TestFlags(flags);
    }
    return 0;
}

QxdQuest* QxdProc::FindQuest(int type, int id) {
    if (type < 0 || id < 0 || static_cast<unsigned int>(type) >= 0x13) {
        return nullptr;
    }
    QxdFile* file = g_1415681b8->GetQxdFile(type);
    if (!file) {
        return nullptr;
    }
    int count = file->m_questCount08;
    for (int i = 0; i < count; ++i) {
        QxdQuest* quest = file->GetQuest(i);
        if (quest->m_id10 == id) {
            return quest;
        }
    }
    return nullptr;
}

void QxdProc::ResetPlayerState() {
    m_state08.Clear();
    if (sub_140819690()) {
        memcpy(m_state08.m_chara04, "FIG", 4);
    }
}

void QxdPlayerState::Clear() {
    memcpy(m_chara04, "GOK", 4);
    m_unk08 = 0;
    memset(m_chara0c, 0, 4);
    m_unk00 = -1;
    m_unk74 = 0;
    m_unk78 = 0;
    m_unk10 = 1;
    for (int i = 0; i < 17; ++i) {
        m_values14[i] = -1.0f;
    }
    m_unk58 = -1;
    m_unk5c = -1;
    m_unk60 = -1;
    m_unk64 = -1;
    m_unk68 = -1;
    m_unk6c = 0xffff;
    m_unk70 = 0;
    m_unk7c = -1;
    m_unk80 = 0xffff;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
