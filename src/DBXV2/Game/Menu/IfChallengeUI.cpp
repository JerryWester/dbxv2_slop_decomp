#include "XG/Heap.h"
#include "Game/Menu/IfChallengeUI.h"
#include "Game/Common/Message/File.h"

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG { namespace Game { namespace Menu {
extern const char* g_if_challenge_files_1414bb9f0[2];  // movie and textures

const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

// GUESS: names. View of the lobby object that owns the message file.
struct LobbyResourceHolder {
    LobbyResourceHolder();                          // 0x1403b3d80
    const Common::Message::File* GetMessageFile();  // 0x1403b49e0
    static LobbyResourceHolder* GetInstance();
    void* unknown00;
};
extern LobbyResourceHolder* g_141582a40;

inline LobbyResourceHolder* LobbyResourceHolder::GetInstance() {
    if (!g_141582a40) g_141582a40 = new (nullptr, -1, nullptr) LobbyResourceHolder();
    return g_141582a40;
}

IfChallengeUI::IfChallengeUI(const Data& data) : OggyBaseSe(2, 28), m_data1f0(data) {
    Common::OggyBase::vf03();
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_if_challenge_files_1414bb9f0[i], 1, 1);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/breakers_text", 1);
    OggyBase::vf05();
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(2, 0);
}

IfChallengeUI::~IfChallengeUI() {
    sub_14066dbd0(this);
    Common::OggyBase::vf04();
}

// The movie asks for the four challenges from a position of the list on.
void IfChallengeUI::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    const int type = static_cast<int>(event->first_number);
    const int first = static_cast<int>(numbers->second_number);
    if (type != 0) return;
    LobbyResourceHolder::GetInstance()->GetMessageFile();
    for (int i = 0; i < 4; ++i) {
        if (i >= m_data1f0.items20.size() - first) return;
        SetWideStringSlotValue(1 + i * 5, m_data1f0.items20[first + i].name00.c_str());
        SetWideStringSlotValue(2 + i * 5, m_data1f0.items20[first + i].text20.c_str());
        SetWideStringSlotValue(3 + i * 5, m_data1f0.items20[first + i].progress_text50.c_str());
        SetIntegerSlotValue(4 + i * 5, m_data1f0.items20[first + i].progress44 * 100 / m_data1f0.items20[first + i].goal40);
        SetIntegerSlotValue(5 + i * 5, m_data1f0.items20[first + i].value48);
    }
}

void IfChallengeUI::Close() {
    if (GetMenuFlag1() || IsSuspended()) return;
    SetIntegerSlotValue(27, 1);
}

void IfChallengeUI::vf09(float elapsed) {
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 3, 0, 0);
        SetIntegerSlotValue(0, static_cast<int>(m_data1f0.items20.size()));
        SetWideStringSlotValue(21, m_data1f0.title00.c_str());
        SetWideStringSlotValue(22, L"BRK_TXT_03_002");
        SetWideStringSlotValue(23, L"BRK_TXT_03_000");
        SetWideStringSlotValue(24, L"BRK_TXT_01_001");
        SetIntegerSlotValue(25, m_data1f0.value38);
        SetIntegerSlotValue(26, m_data1f0.value3c);
        for (int i = 0; i < m_data1f0.items20.size(); ++i) {
            const Item& item = m_data1f0.items20[i];
            wchar_t text[0x40];
            sub_1402ab5d0(text, 0x40, sub_14066d170(this, L"BRK_TXT_03_001", 0, 0), item.progress44, item.goal40);
            m_data1f0.items20[i].progress_text50 = text;
        }
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
