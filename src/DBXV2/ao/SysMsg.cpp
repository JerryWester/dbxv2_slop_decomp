#include "ao/SysMsg.h"
#include "Afx/IFramework.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

namespace XG {
namespace ao {

SysMsg* SysMsg::s_instance = nullptr;

CSysMsgListenerList::~CSysMsgListenerList() {
    for (std::list<SysMsgListener*>::iterator it = m_list.begin(); it != m_list.end(); ) {
        (*it)->OnDetach();
        it = m_list.erase(it);
    }
}

inline CSysMsg::CSysMsg() {
    m_msg_data = nullptr;
    m_result = 6;
    m_unk2c = 1;
    m_callback = nullptr;
    m_is_open = 0;
    m_dialog = nullptr;
    m_dialog_opened = 0;
    m_text = nullptr;
    m_type = 6;
}

inline CSysMsg::~CSysMsg() {
    if (m_dialog) {
        delete m_dialog;
        m_dialog = nullptr;
    }
}

void SysMsg::Create() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW CSysMsg();
}

void SysMsg::Destroy() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}

SysMsg* SysMsg::GetInstance() {
    return s_instance;
}

int SysMsg::IsValid() {
    return s_instance != nullptr;
}

void CSysMsg::Close() {
    if (m_callback) {
        m_callback->OnClose();
    }
    if (m_dialog) {
        m_dialog->ClearJob1();
        if (m_dialog) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        m_is_open = 0;
        m_dialog_opened = 0;
        m_text = nullptr;
        m_result = 6;
        Afx::IFramework::GetInstance()->vf16(0);
    }
}

const char* CSysMsg::GetMessage(unsigned int index) const {
    if (m_msg_data && m_msg_data->GetStatus() == 1 && index < m_msg_data->GetCount()) {
        return m_msg_data->GetEntry(index, 0);
    }
    return nullptr;
}

int CSysMsg::GetResult() const {
    return m_result;
}

int CSysMsg::IsClosed() const {
    return m_is_open == 0;
}

int CSysMsg::IsShowing() const {
    if (m_dialog && !m_dialog->IsSuspended()) {
        return 1;
    }
    return 0;
}

void CSysMsg::SetMsgData(SysMsgData* data) {
    m_msg_data = data;
}

void CSysMsg::SetCallback(SysMsgCallback* cb) {
    m_callback = cb;
}

void CSysMsg::ShowById(unsigned int id, unsigned int type) {
    ShowFromData(m_msg_data, id, type);
}

void CSysMsg::ShowFromData(SysMsgData* data, unsigned int id, unsigned int type) {
    if (data && id < data->GetCount() && type < 5) {
        ShowText(data->GetEntry(id, 0), type);
    }
}

void CSysMsg::ShowText(const char* text, unsigned int type) {
    if (text && type < 5) {
        m_result = 6;
        m_is_open = 1;
        m_type = type;
        m_text = m_msg_data->ResolveText(text, 0);
        Afx::IFramework::GetInstance()->vf16(1);
        m_dialog = XG_NEW Game::Menu::CmnDialog();
        m_dialog_opened = 0;
    }
}

void CSysMsg::ShowPreset(int id) {
    if (id == 0) {
        ShowById(0x1c, 0);
    }
}

void CSysMsg::Update() {
    if (!m_dialog) {
        return;
    }
    if (m_dialog->vf07() && !m_dialog_opened) {
        m_dialog->Unk178() = 0;
        m_dialog->SubmitDrawJob(0x17, 0xfffff);
        int mode = (m_type >= 1 && m_type <= 3) ? 2 : 1;
        m_dialog->Open(mode, reinterpret_cast<const wchar_t*>(m_text), 0, nullptr, nullptr, 0, -1, -1);
        m_dialog_opened = 1;
    }
    if (m_dialog->IsSuspended()) {
        if (m_dialog->GetMenuFlag2()) {
            m_result = (m_type == 0 || m_type > 3) ? 0 : 2;
        } else {
            m_result = 3;
        }
        m_dialog->ClearJob1();
        if (m_dialog) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        m_is_open = 0;
        m_dialog_opened = 0;
        m_text = nullptr;
        Afx::IFramework::GetInstance()->vf16(0);
    } else {
        m_dialog->vf09(Game::Common::GetFrameDelta());
    }
}

}  // namespace ao
}  // namespace XG
