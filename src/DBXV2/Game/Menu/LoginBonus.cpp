#include "XG/Heap.h"
#include "Game/Menu/LoginBonus.h"
#include "Game/Menu/CmnDialog.h"

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names; only game-side call contracts are represented here.
void sub_14066d620(OggyBase* self, const char* name, int flags);
int sub_14066d5a0(OggyBase* self);
int sub_14066d580(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
const wchar_t* sub_14066d170(OggyBase* self, const char* key,
                            std::uintptr_t first, std::uintptr_t second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
extern void* g_1415681d0;   // item data manager
extern void* g_141568310;   // player data manager
extern const char g_login_bonus_zeni_key[];      // 0x1410b7768
extern const char g_login_bonus_currency_key[];  // 0x1410b7790
extern const char g_login_bonus_message_key[];   // 0x1410bf620
void* sub_140668cb0(void* manager);
const wchar_t* sub_140678a00(void* items, int category, int item);
void sub_14053c060(int type, int id, int* category, int* item);
int sub_14053d480(const LoginBonusItemInfo* info);
int sub_140856d00(int category, int item, int argument);
void sub_140616b80(int category, int item, int count, int argument);
struct LoginBonusItemRecord {
    unsigned char unknown00[0x1c];
    int price;
};
const LoginBonusItemRecord* sub_14061aa00(int category, int item);
void* sub_14004b9b0(void* manager);
void sub_140831e50(void* wallet, int amount);
// GUESS: names. The original stores {4, 0} as one 64-bit write and a 16-bit 0.
struct LoginBonusCurrencySource {
    explicit LoginBonusCurrencySource(int source_type) : type(source_type), value(0), flags(0) {}
    int type;
    int value;
    unsigned short flags;
};
void sub_140831c30(void* wallet, int amount, int argument, const LoginBonusCurrencySource& source);
int sub_14057ddd0(int id);
std::wstring sub_140518200(int value);
void sub_140925b30();

LoginBonus::LoginBonus(const LoginBonusParameters& parameters)
    : OggyBase(0, 0), m_parameters(parameters),
      m_primary(nullptr), m_secondary(nullptr), m_text(nullptr) {
    sub_14066d620(this, "data/msg/login_bonus_text", 1);
    vf05();
    m_text = XG_NEW LoginBonusTextState(32, 4, 1.0f, 0);
}

LoginBonus::~LoginBonus() {
    if (m_primary != nullptr) {
        delete m_primary;
        m_primary = nullptr;
    }
    if (m_secondary != nullptr) {
        delete m_secondary;
        m_secondary = nullptr;
    }
    if (m_text != nullptr) {
        delete m_text;
        m_text = nullptr;
    }
}

void LoginBonus::vf11(Eva::EmDrawContext* context) {
    if (m_primary != nullptr) m_primary->vf11(context);
    if (m_secondary != nullptr) m_secondary->vf11(context);
}

void LoginBonus::vf09(float elapsed) {
    if (sub_14066d5a0(this)) return;
    if (m_primary == nullptr) {
        if (!OggyBase::vf07()) return;
        m_primary = XG_NEW CmnDialog;
        if (m_primary == nullptr) return;
        sub_14057e000();
    }
    if (m_secondary != nullptr) {
        if (!m_secondary->vf07()) return;
        if (sub_14066d5a0(m_secondary)) {
            sub_14066d830(this, 4, sub_14066d580(m_primary));
            sub_14066d830(this, 1, 1);
        }
        m_secondary->vf09(elapsed);
    } else {
        if (!m_primary->vf07()) return;
        if (sub_14066d5a0(m_primary)) {
            if (!sub_14057de30()) return;
            sub_14066d830(this, 4, sub_14066d580(m_primary));
            sub_14066d830(this, 1, 1);
        } else {
            m_primary->vf09(elapsed);
        }
    }
}

int LoginBonus::sub_14057de30() {
    int result = 1;
    unsigned short type = m_parameters.entries00[0].value00;
    if (static_cast<unsigned short>(type - 14) > 1) {
        int category;
        int item;
        sub_14053c060(type, m_parameters.entries00[0].value02, &category, &item);
        int owned = sub_140856d00(category, item, 0);
        int count = m_parameters.entries00[0].value06;
        int added = static_cast<unsigned int>(owned + count) >= 99 ? 99 - owned : count;
        if (added > 0) {
            sub_140616b80(category, item, count, 0);
        }
        int overflow = m_parameters.entries00[0].value06 - added;
        if (overflow > 0) {
            m_secondary = XG_NEW CSItemGetDialog;
            LoginBonusItemInfo info;
            info.value00 = 0;
            info.category = category;
            info.item = item;
            info.count = overflow;
            int price = 0;
            const LoginBonusItemRecord* record = sub_14061aa00(category, item);
            if (record) price = record->price;
            price *= overflow;
            static_cast<CSItemGetDialog*>(m_secondary)->Setup(&info, 1, price);
            void* wallet = sub_14004b9b0(g_141568310);
            sub_140831e50(wallet, price);
            result = 0;
        }
    } else {
        void* wallet = sub_14004b9b0(g_141568310);
        const LoginBonusEntry& entry = m_parameters.entries00[0];
        int count = entry.value06;
        if (entry.value00 == 14) {
            sub_140831e50(wallet, sub_14057ddd0(entry.value02) * count);
        } else {
            sub_140831c30(wallet, count, 0, LoginBonusCurrencySource(4));
        }
    }
    sub_140925b30();
    return result;
}

void LoginBonus::sub_14057e000() {
    LoginBonusItemInfo info;
    info.value00 = 0;
    info.count = 0;
    wchar_t first_line[0x80];
    wchar_t second_line[0x80];
    unsigned short type = m_parameters.entries00[0].value00;
    if (static_cast<unsigned short>(type - 14) > 1) {
        sub_14053c060(type, m_parameters.entries00[0].value02, &info.category, &info.item);
        const wchar_t* name =
            sub_140678a00(sub_140668cb0(g_1415681d0), info.category, info.item);
        sub_1402ab5d0(first_line, 0x80, L"%ls%ls",
                      m_text->sub_1406186b0(sub_14053d480(&info)), name);
    } else {
        std::wstring text(sub_14066d170(
            this, type == 14 ? g_login_bonus_zeni_key : g_login_bonus_currency_key, 0, 0));
        const wchar_t* prefix;
        if (type == 14) {
            text = sub_140518200(sub_14057ddd0(m_parameters.entries00[0].value02)) + text;
            prefix = m_text->sub_14061b020();
        } else {
            prefix = m_text->sub_14061b000();
        }
        sub_1402ab5d0(first_line, 0x80, L"%ls%ls", prefix, text.c_str());
    }
    type = m_parameters.entries18[0].value00;
    if (static_cast<unsigned short>(type - 14) > 1) {
        info.category = type;
        info.item = m_parameters.entries18[0].value02;
        const wchar_t* name =
            sub_140678a00(sub_140668cb0(g_1415681d0), info.category, info.item);
        sub_1402ab5d0(second_line, 0x80, L"%ls%ls",
                      m_text->sub_1406186b0(sub_14053d480(&info)), name);
    } else {
        std::wstring text(sub_14066d170(
            this, type == 14 ? g_login_bonus_zeni_key : g_login_bonus_currency_key, 0, 0));
        const wchar_t* prefix;
        if (type == 14) {
            text = sub_140518200(sub_14057ddd0(m_parameters.entries18[0].value02)) + text;
            prefix = m_text->sub_14061b020();
        } else {
            prefix = m_text->sub_14061b000();
        }
        sub_1402ab5d0(second_line, 0x80, L"%ls%ls", prefix, text.c_str());
    }
    const wchar_t* format = sub_14066d170(this, g_login_bonus_message_key, 0, 0);
    wchar_t message[0x200];
    sub_1402ab5d0(message, 0x200, format, m_parameters.value38, first_line, m_parameters.entries00[0].value06,
                  second_line, m_parameters.entries18[0].value06);
    // The dialog text is the wide message buffer; CmnDialog::Open's shared
    // declaration still names the parameter const char*.
    static_cast<CmnDialog*>(m_primary)->Open(1, reinterpret_cast<const char*>(message), 0,
                                             nullptr, nullptr, 0, -1, -1);
}
}  // namespace Menu
}  // namespace Game
}  // namespace XG
