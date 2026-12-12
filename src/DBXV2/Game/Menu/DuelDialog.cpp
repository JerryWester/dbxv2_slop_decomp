#include "XG/Heap.h"
#include "Game/Menu/DuelDialog.h"
#include <cstddef>
#include <string>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d580(OggyBase* self);
int sub_14066d590(OggyBase* self);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
std::string sub_1402ab010(const char* text);                            // GUESS: display form of a name
int sub_1402aaf50(wchar_t* dst, int count, const char* src, int size);  // UTF-8 to wide
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402eeec0();
int sub_140619af0();
DuelPacket sub_140736450();

// GUESS: name. Same service as Present's gift service.
struct DuelService {
    void Send(DuelPacket* packet);  // sub_14077a7e0
};
DuelService* sub_14077a750();

namespace {
// GUESS: names.
enum MessageId {
    kMessage0, kMessage1, kMessage2, kMessage3, kMessage4,  // DUE_DLG
    kMessage5, kMessage6, kMessage7, kMessage8, kMessage9,  // TTL_MNU_DUL
    kMessageCount,
};
const int kDialogModes[kMessageCount] = {3, 1, 2, 3, 1, 3, 1, 2, 3, 1};
const wchar_t* s_message_keys[kMessageCount] = {
    L"DUE_DLG_00_101",     L"DUE_DLG_00_006",     L"DUE_DLG_00_005",     L"DUE_DLG_00_000",
    L"DUE_DLG_00_006",     L"TTL_MNU_DUL_00_007", L"TTL_MNU_DUL_00_003", L"TTL_MNU_DUL_00_002",
    L"TTL_MNU_DUL_00_006", L"TTL_MNU_DUL_00_003",
};
}  // namespace

DuelDialog::DuelDialog(int message, const char* name, const void* source, int number)
    : OggyBase(0, 0), m_message(message), m_name(name != nullptr ? name : ""), m_number(number), m_slot(source),
      m_dialog(nullptr) {
    sub_14066d620(this, "data/msg/duel_dialog_text", 1);
    OggyBase::vf05();
    if (m_slot.m_valid) {
        m_name = m_slot.m_opponent.GetText(1);
    }
}

inline DuelDialog::~DuelDialog() {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
}

void DuelDialog::vf11(Eva::EmDrawContext* ctx) {
    if (m_dialog != nullptr) {
        m_dialog->vf11(ctx);
    }
}

void DuelDialog::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_dialog == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        m_dialog = XG_NEW CmnDialog();
        if (m_dialog == nullptr) {
            return;
        }
        Open();
    }
    if (!m_dialog->vf07()) {
        return;
    }
    if (sub_14066d5a0(m_dialog)) {
        switch (m_message) {
        case kMessage0:
        case kMessage3:
        case kMessage5:
        case kMessage8:
            break;
        default:
            sub_14066d830(this, 4, sub_14066d580(m_dialog));
            break;
        }
        sub_14066d830(this, 1, 1);
        return;
    }
    if (!sub_14066d590(m_dialog)) {
        sub_1402eeec0();
        if (sub_140619af0() && m_slot.m_valid) {
            DuelPacket packet;
            packet = sub_140736450();
            if (m_slot.m_opponent.Export(&packet)) {
                sub_14077a750()->Send(&packet);
            }
        }
    }
    m_dialog->vf09(elapsed);
}

void DuelDialog::Open() {
    const wchar_t* text = sub_14066d170(this, s_message_keys[m_message], 0, 0);
    int uses_name;
    if (m_message == kMessage1 || m_message == kMessage2 || m_message == kMessage4 || m_message == kMessage6 ||
        m_message == kMessage7 || m_message == kMessage9) {
        uses_name = 1;
        if (m_name.empty()) {
            uses_name = 0;
        }
    } else {
        uses_name = 0;
    }
    int buttons = 0;
    if (m_message != kMessage0) {
        buttons = m_message != kMessage5;
    }
    int counting = m_message == kMessage2;
    if (!counting) {
        counting = m_message == kMessage7;
    }
    if (uses_name) {
        wchar_t name[0x81];
        wchar_t buffer[0x200];
        sub_1402aaf50(name, 0x81, sub_1402ab010(m_name.c_str()).c_str(), 0);
        if (m_message == kMessage2 || m_message == kMessage7) {
            sub_1402ab5d0(buffer, 0x200, text, name, m_number);
        } else {
            sub_1402ab5d0(buffer, 0x200, text, name);
        }
        m_dialog->Open(kDialogModes[m_message], buffer, buttons, nullptr, nullptr, counting, -1, -1);
    } else {
        m_dialog->Open(kDialogModes[m_message], text, buttons, nullptr, nullptr, counting, -1, -1);
    }
}
}}}  // namespace XG::Game::Menu
