#include "XG/Heap.h"
#include "Game/Menu/PartyDialog.h"
#include "Game/Common/FrameTiming.h"
#include <cstddef>
#include <cstring>
#include <string>

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::operator+=(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d580(OggyBase* self);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_1404e94c0(CmnDialog* dialog);
float sub_1404e94d0(CmnDialog* dialog);                                 // GUESS: time since opening
std::string sub_1402ab010(const char* text);                            // GUESS: display form of a name
int sub_1402aaf50(wchar_t* dst, int count, const char* src, int size);  // UTF-8 to wide
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1403638f0(int first, int second, int third, int fourth, void* fifth, void* sixth, void* seventh,
                   float eighth, int ninth, int tenth, int eleventh);
int sub_140619af0();
DuelPacket sub_140736450();

// GUESS: name. Same service as Present's gift service.
struct DuelService {
    void Send(DuelPacket* packet);  // sub_14077a7e0
};
DuelService* sub_14077a750();

// GUESS: names. Session data at dat_14158d110; only the members read here.
struct PartySession {
    unsigned char unknown0000[0x65e6];
    unsigned char level65e6;
    unsigned char unknown65e7[0x6b90 - 0x65e7];
    DuelOpponent opponent6b90;
    unsigned char unknown6c58[0x6cee - 0x6c58];
    unsigned char level6cee;
};
extern PartySession* g_14158d110;
int sub_140730e80(PartySession* session);
int sub_140730d10(PartySession* session);

extern void* g_141568310;  // save data system
void* sub_140828ca0(void* saves, int index);
void* sub_14004b9b0(void* saves);
int sub_140833ff0(void* state);               // GUESS: current Zeny
void sub_140837620(void* state, int amount);  // GUESS: sets it

namespace {
enum { kMessageCount = 30, kRuleCount = 2, kDetailCount = 0x1a };

// Lowest level difference, highest level difference, fee. The flat index is
// needed for the 32-bit index arithmetic of the constructor.
const int kFees[22 * 3] = {
    -255, -1, 0,          0, 4, 500,            5, 9, 1000,
    10, 19, 2000,         20, 29, 5000,         30, 39, 10000,
    40, 49, 20000,        50, 59, 30000,        60, 69, 60000,
    70, 79, 100000,       80, 89, 150000,       90, 99, 200000,
    100, 109, 300000,     110, 119, 400000,     120, 129, 500000,
    130, 139, 600000,     140, 149, 700000,     150, 159, 800000,
    160, 169, 900000,     170, 179, 1000000,    180, 189, 1100000,
    190, 199, 1200000,
};
const int kDialogModes[kMessageCount] = {2, 1, 3, 1, 1, 2, 1, 3, 1, 1, 2, 1, 1, 2, 3,
                                         1, 1, 3, 1, 1, 2, 3, 1, 1, 2, 3, 1, 2, 1, 1};
const wchar_t* s_message_keys[kMessageCount] = {
    L"PTY_DLG_01_000", L"PTY_DLG_01_008", L"PTY_DLG_01_103", L"PTY_DLG_01_002",
    L"PTY_DLG_01_008", L"PTY_DLG_01_001", L"PTY_DLG_01_007", L"PTY_DLG_01_003",
    L"PTY_DLG_04_002", L"PTY_DLG_01_007", L"PTY_DLG_04_000", L"PTY_DLG_04_003",
    L"PTY_DLG_04_001", L"PTY_DLG_01_005", L"PTY_DLG_06_000", nullptr,
    L"PTY_DLG_06_001", L"PTY_DLG_07_000", nullptr, L"PTY_DLG_07_001",
    L"PTY_DLG_05_000", L"PTY_DLG_08_000", L"PTY_DLG_05_001", L"PTY_DLG_05_002",
    L"PTY_DLG_02_000", L"PTY_DLG_08_000", L"PTY_DLG_02_001", L"PTY_DLG_03_000",
    L"PTY_DLG_02_002", L"PTY_DLG_03_001",
};
const wchar_t* s_rule_keys[kRuleCount] = {
    L"MCH_CMN_09_001", L"MCH_CMN_09_002",
};
const wchar_t* s_detail_keys[kDetailCount] = {
    L"MCH_CMN_10_000", L"MCH_CMN_10_001", L"MCH_CMN_10_002", L"MCH_CMN_10_003",
    L"MCH_CMN_10_004", L"MCH_CMN_10_200", L"MCH_CMN_10_201", L"MCH_CMN_10_217",
    L"MCH_CMN_10_202", L"MCH_CMN_10_203", L"MCH_CMN_10_205", L"MCH_CMN_10_206",
    L"MCH_CMN_10_207", L"MCH_CMN_10_208", L"MCH_CMN_10_209", L"MCH_CMN_10_210",
    L"MCH_CMN_10_211", L"MCH_CMN_10_212", L"MCH_CMN_10_226", L"MCH_CMN_10_228",
    L"MCH_CMN_10_229", L"MCH_CMN_10_230", L"MCH_CMN_10_231", L"MCH_CMN_10_227",
    L"MCH_CMN_10_218", L"MCH_CMN_10_224",
};
}  // namespace

inline int PartyDialog::HasFee() {
    return !sub_140730e80(g_14158d110) && m_message >= 0 && m_message <= 4;
}

inline int PartyDialog::IsWaitMessage() {
    return m_message == 14 || m_message == 17 || m_message == 21 || m_message == 25;
}

inline void PartyDialog::PlayMessageSound(int message) {
    if (message == 15) {
        sub_1403638f0(0x20, 4, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
    } else if (message == 22 || message == 23 || message == 26) {
        sub_1403638f0(0x20, 5, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
    }
}

PartyDialog::PartyDialog(int message, const char* name, const PartyMatchInfo* match, DuelOpponent* source)
    : OggyBase(0, 0), m_message(message), m_dialog(nullptr), m_zeny(nullptr), m_text(name), m_fee(-1),
      m_state(kStateLoad), m_time(0.0f), m_delay(0.0f), m_has_packet(0) {
    m_packet = sub_140736450();
    sub_14066d620(this, "data/msg/party_dialog_text", 1);
    OggyBase::vf05();
    m_text.match.rule = match->rule;
    m_text.match.detail = match->detail;
    if (source != nullptr) {
        m_has_packet = 1;
        source->Export(&m_packet);
        m_text.name = source->GetText(1);
    }
}

PartyDialog::PartyDialog(int message, const char* name, DuelOpponent* source)
    : OggyBase(0, 0), m_message(message), m_dialog(nullptr), m_zeny(nullptr), m_text(name), m_fee(-1),
      m_state(kStateLoad), m_time(0.0f), m_delay(0.0f), m_has_packet(0) {
    m_packet = sub_140736450();
    sub_14066d620(this, "data/msg/party_dialog_text", 1);
    OggyBase::vf05();
    if (HasFee()) {
        const PartySession* session = g_14158d110;
        int difference = session->level6cee - session->level65e6;
        for (int i = 0; i < sizeof(kFees) / sizeof(kFees[0]) / 3; ++i) {
            if (kFees[i * 3] <= difference && difference <= kFees[i * 3 + 1]) {
                m_fee = kFees[i * 3 + 2];
                break;
            }
        }
    }
    if (message == 28 && name == nullptr) {
        // Retail discards the result.
        PartySession* session = g_14158d110;
        if (session != nullptr) {
            name = session->opponent6b90.GetText(1);
        }
    }
    if (source != nullptr) {
        m_has_packet = 1;
        if (message == 0) {
            m_has_packet = 0;
        }
        source->Export(&m_packet);
        m_text.name = source->GetText(1);
    }
    PlayMessageSound(message);
}

inline PartyDialog::~PartyDialog() {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    if (m_zeny != nullptr) {
        delete m_zeny;
        m_zeny = nullptr;
    }
}

void PartyDialog::vf11(Eva::EmDrawContext* ctx) {
    if (m_dialog != nullptr) {
        m_dialog->vf11(ctx);
    }
    if (m_zeny != nullptr) {
        m_zeny->vf11(ctx);
    }
}

int PartyDialog::CanClose() {
    if (kDialogModes[m_message] == 2) {
        return 0;
    }
    if (IsWaitMessage() && m_dialog != nullptr && sub_1404e94d0(m_dialog) > 0.0f) {
        return 0;
    }
    return 1;
}

int PartyDialog::NeedsNoReply() {
    switch (kDialogModes[m_message]) {
    case 2:
    case 3:
        return 1;
    }
    if (m_message == 4 || m_message == 9 || m_message == 12 || m_message == 22 || m_message == 26) {
        return 1;
    }
    return UsesName();
}

int PartyDialog::ChangeMessage(int message) {
    if (!IsWaitMessage()) {
        return 0;
    }
    m_message = message;
    if (m_dialog == nullptr) {
        return 1;
    }
    if (sub_1404e94d0(m_dialog) <= 0.0f) {
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        m_state = kStateLoad;
        return 1;
    }
    m_delay = 1.0f;
    return 1;
}

void PartyDialog::Cancel() {
    if (m_message == 2 || m_message == 7) {
        if (m_dialog != nullptr) {
            sub_1404e94c0(m_dialog);
        }
        sub_14066d830(this, 4, 1);
    }
}

void PartyDialog::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    switch (m_state) {
    case kStateLoad:
        if (m_dialog == nullptr) {
            if (!OggyBase::vf07()) {
                break;
            }
            m_dialog = XG_NEW CmnDialog();
            Open(m_text.name.c_str(), m_fee);
        }
        m_state = kStateOpening;
        break;
    case kStateOpening:
        if (m_dialog->vf07()) {
            m_state = kStateShown;
        }
        break;
    case kStateShown:
        if (m_delay > 0.0f) {
            if (sub_1404e94d0(m_dialog) >= m_delay) {
                if (GetMessageText(0) != nullptr) {
                    if (m_dialog != nullptr) {
                        delete m_dialog;
                        m_dialog = nullptr;
                    }
                    m_state = kStateLoad;
                } else {
                    sub_1404e94c0(m_dialog);
                    sub_14066d830(this, 4, 1);
                    m_state = kStateDone;
                }
                PlayMessageSound(m_message);
                m_delay = 0.0f;
            }
            break;
        }
        if (m_has_packet && sub_140619af0() && sub_140730d10(g_14158d110)) {
            sub_14077a750()->Send(&m_packet);
        }
        if (!sub_14066d5a0(m_dialog)) {
            break;
        }
        if (m_zeny != nullptr) {
            if (sub_14066d580(m_dialog)) {
                void* state = sub_14004b9b0(g_141568310);
                int rest = sub_140833ff0(state) - m_fee;
                if (rest < 0) {
                    if (m_dialog != nullptr) {
                        delete m_dialog;
                        m_dialog = nullptr;
                    }
                    m_dialog = XG_NEW CmnDialog();
                    m_dialog->Open(1, sub_14066d170(this, L"PTY_DLG_01_006", 0, 0), 0, nullptr, nullptr, 0, -1, -1);
                    m_state = kStateNoMoney;
                } else {
                    sub_140837620(state, rest);
                    m_zeny->UpdateAmounts();
                    m_state = kStatePayment;
                    m_time = 0.0f;
                }
            } else {
                m_zeny->vf12();
                m_state = kStateClosingZeny;
            }
        } else {
            m_state = kStateDone;
        }
        break;
    case kStatePayment:
        m_time += elapsed;
        if (m_time >= Common::GetNominalFrameDelta() * 30.0f) {
            m_zeny->vf12();
            m_state = kStateClosingZeny;
        }
        break;
    case kStateClosingZeny:
        if (sub_14066d5a0(m_zeny)) {
            m_state = kStateDone;
        }
        break;
    case kStateNoMoney:
        if (sub_14066d5a0(m_dialog)) {
            sub_14066d830(this, 4, 0);
            sub_14066d830(this, 1, 1);
        }
        break;
    case kStateDone:
        if (m_message != 2 && m_message != 7) {
            sub_14066d830(this, 4, sub_14066d580(m_dialog));
        }
        sub_14066d830(this, 1, 1);
        break;
    }
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
    }
    if (m_zeny != nullptr) {
        m_zeny->vf09(elapsed);
    }
}

const wchar_t* PartyDialog::GetMessageText(int fee) {
    const wchar_t* key = s_message_keys[m_message];
    if (key == nullptr) {
        return nullptr;
    }
    if (HasFee()) {
        if (m_message == 0) {
            key = fee > 0 ? L"PTY_DLG_01_004" : L"PTY_DLG_01_000";
        } else if (m_message == 3) {
            key = L"PTY_DLG_01_002";
        } else if (m_message == 4) {
            key = L"PTY_DLG_01_006";
        }
    }
    return sub_14066d170(this, key, 1, 0);
}

inline int PartyDialog::UsesName() {
    if (HasFee() && m_message == 0) {
        return 1;
    }
    if (m_message == 3) {
        return 1;
    }
    if (m_message == 5) {
        return 1;
    }
    if (m_message == 13) {
        return 1;
    }
    if (m_message == 28) {
        return 1;
    }
    return 0;
}

void PartyDialog::Open(const char* name, int fee) {
    sub_140828ca0(g_141568310, -1);
    const wchar_t* text = GetMessageText(fee);
    if (text == nullptr) {
        sub_14066d830(this, 4, 1);
        sub_14066d830(this, 1, 1);
        return;
    }
    int has_name = 0;
    if (name != nullptr && std::strlen(name) != 0) {
        has_name = 1;
    }
    int buttons = m_message != 2;
    if (UsesName() && has_name) {
        wchar_t wide_name[0x81];
        wchar_t buffer[0x200];
        sub_1402aaf50(wide_name, 0x81, sub_1402ab010(name).c_str(), 0);
        int formatted = 0;
        if (HasFee() && m_message == 0) {
            if (fee > 0) {
                sub_1402ab5d0(buffer, 0x200, text, fee, wide_name);
                formatted = 1;
            }
            m_zeny = XG_NEW CSZenyWindow(1, 0, -1);
        }
        if (!formatted) {
            if (m_message == 5) {
                const wchar_t* rule = sub_14066d170(this, s_rule_keys[m_text.match.rule], 0, 0);
                const wchar_t* detail = sub_14066d170(this, s_detail_keys[m_text.match.detail], 0, 0);
                std::wstring match;
                match.clear();
                match += rule;
                match += L"\n";
                match += detail;
                sub_1402ab5d0(buffer, 0x200, text, wide_name, match.c_str());
            } else {
                sub_1402ab5d0(buffer, 0x200, text, wide_name);
            }
        }
        m_dialog->Open(kDialogModes[m_message], buffer, buttons, nullptr, nullptr, 0, -1, -1);
    } else {
        m_dialog->Open(kDialogModes[m_message], text, buttons, nullptr, nullptr, 0, -1, -1);
    }
}
}}}  // namespace XG::Game::Menu
