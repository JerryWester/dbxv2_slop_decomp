#include "XG/Heap.h"
#include "Game/Menu/TvHud.h"
#include "Game/Common/Message/File.h"

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
extern const char* g_tv_hud_files_1414becf0[2];  // movie and textures

std::wstring sub_1402e4830(int button);            // markup of a button
std::wstring sub_1402e4870(int button, int flags);  // the same for a menu action

// GUESS: names. Views of the lobby objects the guide depends on.
struct LobbyTvJob {
    LobbyTvJob();       // 0x140446900
    int IsBusy() const;  // folded, 0x1402d6ff0
    static LobbyTvJob* GetInstance();
    unsigned char unknown00[0xf0];
};
extern LobbyTvJob* g_141588680;
struct LobbyResourceHolder {
    LobbyResourceHolder();                           // 0x1403b3d80
    const Common::Message::File* GetMessageFile();  // 0x1403b49e0
    static LobbyResourceHolder* GetInstance();
    void* unknown00;
};
extern LobbyResourceHolder* g_141582a40;
extern void* g_1415880d8;  // exists while the lobby is loaded

inline LobbyTvJob* LobbyTvJob::GetInstance() {
    if (!g_141588680) g_141588680 = new (nullptr, -1, nullptr) LobbyTvJob();
    return g_141588680;
}

inline LobbyResourceHolder* LobbyResourceHolder::GetInstance() {
    if (!g_141582a40) g_141582a40 = new (nullptr, -1, nullptr) LobbyResourceHolder();
    return g_141582a40;
}

TvHud::TvHud()
    : OggyBaseSe(2, 3), m_is_ready1f0(0), m_state1f4(kStateNone), m_shown_mode218(-1), m_mode21c(0) {
    Common::OggyBase::vf03();
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_tv_hud_files_1414becf0[i], 1, 0);
    SetFileIndices(0, 1);
    OggyBase::vf05();
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(2, 0);
}

TvHud::~TvHud() { Common::OggyBase::vf04(); }

void TvHud::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_is_ready1f0 = 1;
        break;
    case 1:
        m_state1f4 = kStateOpened;
        break;
    case 2:
        m_state1f4 = kStateClosed;
        break;
    }
}

void TvHud::Close() {
    SetIntegerSlotValue(2, 1);
    m_state1f4 = kStateClosing;
}

void TvHud::Open() {
    SetIntegerSlotValue(1, 1);
    m_state1f4 = kStateOpening;
}

void TvHud::vf09(float elapsed) {
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        OggyBase::vf08(1, -1, -1);
    } else if ((m_shown_mode218 != m_mode21c || LobbyTvJob::GetInstance()->IsBusy()) && g_1415880d8) {
        const Common::Message::File* file = LobbyResourceHolder::GetInstance()->GetMessageFile();
        if (file) {
            m_guide1f8 = L"";
            if (m_mode21c == 1) {
                m_guide1f8.assign(sub_1402e4830(6));
                const unsigned int entry = file->FindEntryA("NAV_SIG_00_059_QLOC");
                if (entry != -1) m_guide1f8 += static_cast<const wchar_t*>(file->GetText(entry, 0));
                m_guide1f8 += L"";
            }
            m_guide1f8 += sub_1402e4870(24, 1);
            const unsigned int entry = file->FindEntryA("SYS_BUTTONNAVI_001");
            if (entry != -1) m_guide1f8 += static_cast<const wchar_t*>(file->GetText(entry, 0));
            SetWideStringSlotValue(0, m_guide1f8.c_str());
            m_shown_mode218 = m_mode21c;
        }
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
