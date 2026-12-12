#pragma once
#include "Game/Menu/CmnDialog.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Record exchanged with the network services; only the size of
// the copy is known.
struct DuelPacket {
    unsigned short m_data[0x49];
};
static_assert(sizeof(DuelPacket) == 0x92, "observed copy size");

// GUESS: names. Opponent record kept by the dialog. Present uses the same three
// functions on its selected item (PresentDetail, PresentGiftInfo).
struct DuelOpponent {
    DuelOpponent();                                      // sub_14071e830
    explicit DuelOpponent(const void* source);           // sub_14071e740
    DuelOpponent& operator=(const DuelOpponent& other);  // sub_140721b60
    const char* GetText(int index);                      // sub_140726a10
    int Export(DuelPacket* packet);                      // sub_140723f20

    void* m_unknown00;  // GUESS: the record is 8-aligned
    unsigned char m_unknown08[0xc0];
};

// GUESS: names. Optional opponent record.
struct DuelOpponentSlot {
    explicit DuelOpponentSlot(const void* source) : m_valid(0) {
        if (source != nullptr) {
            m_opponent = DuelOpponent(source);
            m_valid = 1;
        }
    }

    int m_valid;
    DuelOpponent m_opponent;  // +0x8
};

// Message box of the duel invitation flow. RTTI names Menu::OggyBase as the only
// parent; own virtuals are ??_G, vf09 and vf11. Owners allocate 0x2f0 bytes.
// GUESS: method and member names.
class DuelDialog : public OggyBase {
public:
    // name is inserted into the message; a nonnull source replaces it with the
    // name of the opponent record. number is used by the two counting messages.
    DuelDialog(int message, const char* name, const void* source, int number);  // 0x1404f6a10
    ~DuelDialog() override;                       // inlined in ??_G 0x1404f6b90
    void vf09(float elapsed) override;            // 0x1404f6c30
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1404f6c10

private:
    void Open();  // 0x1404f6e50

    unsigned char m_unknown1d8[8];
    int m_message;            // +0x1e0, index of the message tables
    std::string m_name;       // +0x1e8
    int m_number;             // +0x208
    DuelOpponentSlot m_slot;  // +0x210
    CmnDialog* m_dialog;      // +0x2e0
    unsigned char m_unknown2e8[8];
};
static_assert(sizeof(DuelDialog) == 0x2f0, "observed dialog allocation");
}}}  // namespace XG::Game::Menu
