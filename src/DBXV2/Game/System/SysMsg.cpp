#include "Game/System/SysMsg.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

// The game calls this member (0x140158980) instead of expanding it.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Game {
namespace System {

// External helper at 0x14057f900 (resets std::wstring via swap with empty).
extern void ClearWString(std::wstring& str);

SysMsg* SysMsg::s_instance = nullptr;

inline SysMsg::SysMsg()
    : m_text(),
      m_type(6),
      m_result(6),
      m_is_closed(1),
      m_dialog(nullptr) {
    ao::SysMsg::GetInstance()->SetCallback(reinterpret_cast<ao::SysMsgCallback*>(this));
}

inline SysMsg::~SysMsg() {
    ao::SysMsg::GetInstance()->SetCallback(nullptr);
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
}

void SysMsg::Close() {
    if (m_is_closed == 0) {
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        ClearWString(m_text);
        m_type = 6;
        m_result = 4;
        m_is_closed = 1;
    }
}

void SysMsg::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW SysMsg();
}

void SysMsg::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

SysMsg* SysMsg::GetInstance() {
    return s_instance;
}

void SysMsg::Open(const wchar_t* text, unsigned int type) {
    m_is_closed = 0;
    m_result = 6;
    m_text = text;
    m_type = type;
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    m_dialog = XG_NEW Menu::CmnDialog();
    int default_btn = 0;
    int mode;
    switch (m_type) {
    case 0:
    case 1:
        mode = 1;
        break;
    case 4:
        mode = 2;
        default_btn = 1;
        break;
    default:
        mode = 2;
        break;
    }
    m_dialog->Open(mode, m_text.c_str(), 0, nullptr, nullptr, default_btn, -1, -1);
    m_dialog->SubmitDrawJob(0x17, 0xfffff);
}

void SysMsg::Update() {
    if (m_is_closed != 0) {
        return;
    }
    if (m_dialog != nullptr) {
        m_dialog->SetPad(-1);
        m_dialog->vf09(Common::GetFrameDelta());
        if (m_dialog->IsSuspended()) {
            if (m_dialog->GetMenuFlag2()) {
                m_result = (m_type > 1) ? 2 : 0;
            } else {
                m_result = (m_type <= 1) ? 1 : 3;
            }
            if (m_dialog != nullptr) {
                delete m_dialog;
                m_dialog = nullptr;
            }
            ClearWString(m_text);
            m_is_closed = 1;
            m_type = 6;
        }
    } else {
        m_result = (m_type > 1) ? 2 : 0;
        ClearWString(m_text);
        m_is_closed = 1;
    }
}

}  // namespace System
}  // namespace Game
}  // namespace XG
