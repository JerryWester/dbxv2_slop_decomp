#include "Game/Menu/OggyBase.h"
#include "Game/Menu/TalkWin.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"
#include "Game/Lobby/CLobbyFrame.h"
#include "Game/Lobby/CLobbyScript.h"
#include "Eva/EmDrawContext.h"
#include "XG/OggyManager.h"

// Out of line in retail: the destructor of the wide strings (0x140049330).
namespace std {
extern template basic_string<wchar_t>::~basic_string();
extern template void list<pair<const string, int>>::clear() noexcept;  // sub_1402472c0
}

namespace XG {
namespace Game {
namespace Lobby {

CLobbyScript::CLobbyScript() {
    m_unk130 = nullptr;
    m_menu_d0 = nullptr;
    m_talk_window_d8 = nullptr;
    m_data_mgr = nullptr;
    m_unk1c0 = nullptr;
    for (int i = 0; i < 6; ++i) {
        m_unk770[i] = nullptr;
    }
    m_unk7e0 = nullptr;
    Finalize();
}

// Not exact: this and the data manager are in each other's register.
CLobbyScript::~CLobbyScript() {
    if (m_script_id >= 0) {
        LobbyScriptDataMgrRef* mgr = m_data_mgr;
        if (mgr != nullptr) {
            std::unordered_map<int, LobbyScriptRefEntry>& ref_map = mgr->GetRefMap();
            mgr->m_monitor.Lock();
            int key = m_script_id;
            std::unordered_map<int, LobbyScriptRefEntry>::iterator it = ref_map.find(key);
            if (it != ref_map.end()) {
                --it->second.ref_count;
                if (it->second.ref_count <= 0) {
                    ref_map.erase(it);
                }
            }
            mgr->m_monitor.Unlock();
        }
    }
    Finalize();
}

void CLobbyScript::vf01(Eva::EmDrawContext* ctx) {
    if (Menu::TalkWin* window = m_talk_window_d8) {
        window->DrawSprites(ctx);
        sub_140790710()->BeginDraw(ctx->GetGeDevice());
        window->DrawMessage(ctx);
        sub_140790710()->SetDevice(ctx->GetGeDevice());
    }
    if (Menu::OggyBase* menu = m_menu_d0) {
        sub_140790710()->BeginDraw(ctx->GetGeDevice());
        menu->vf11(ctx);
        sub_140790710()->SetDevice(ctx->GetGeDevice());
    }
}

int CLobbyScript::GetVariableKind(unsigned char index) const {
    if (index < kVariableCount) {
        return m_variables1c8[index].m_kind08;
    }
    return -1;
}

const std::string& CLobbyScript::GetUnk7f0() const {
    return m_str7f0;
}

const std::string& CLobbyScript::GetUnk140() const {
    return m_str140;
}

float CLobbyScript::GetFloatVariable(unsigned char index) const {
    if (index < kVariableCount) {
        return m_variables1c8[index].m_float0c;
    }
    return -1.0f;
}

int CLobbyScript::GetIntVariable(unsigned char index) const {
    if (index < kVariableCount) {
        return m_variables1c8[index].m_int0c;
    }
    return -1;
}

const char* CLobbyScript::GetStringVariable(unsigned char index) const {
    if (index < kVariableCount) {
        return m_variables1c8[index].m_str.c_str();
    }
    return nullptr;
}

void CLobbyScript::SetUnk790(void* owner, void* unk790, void* unk798) {
    m_unk7e0 = owner;
    m_unk770[4] = unk790;
    m_unk770[5] = unk798;
}

void CLobbyScript::SetUnk780(void* owner, void* unk780, void* unk788) {
    m_unk7e0 = owner;
    m_unk770[2] = unk780;
    m_unk770[3] = unk788;
}

void CLobbyScript::SetUnk9c(const int& value) {
    m_unk9c = value;
}

void CLobbyScript::SetDataManager(LobbyScriptDataMgrRef* manager) {
    m_data_mgr = manager;
}

void CLobbyScript::SetFloatVariable(unsigned char index, float value) {
    if (index < kVariableCount) {
        m_variables1c8[index].m_float0c = value;
        m_variables1c8[index].m_kind08 = CUniValue::kFloat;
    }
}

void CLobbyScript::SetIntVariable(unsigned char index, int value) {
    if (index < kVariableCount) {
        m_variables1c8[index].m_kind08 = CUniValue::kInt;
        m_variables1c8[index].m_int0c = value;
    }
}

void CLobbyScript::SetStringVariable(unsigned char index, const char* value) {
    if (index < kVariableCount) {
        m_variables1c8[index].m_kind08 = CUniValue::kString;
        m_variables1c8[index].m_str = value;
    }
}

void CLobbyScript::SetVariables(const CUniValue* values) {
    for (int i = 0; i < kVariableCount; ++i) {
        const CUniValue& value = values[i];
        CUniValue& variable = m_variables1c8[i];
        variable.m_kind08 = value.m_kind08;
        variable.m_int0c = value.m_int0c;
        variable.m_str = value.m_str.c_str();
    }
}

void CLobbyScript::SetVariables(const std::unordered_map<unsigned char, CUniValue>& values) {
    for (const std::pair<const unsigned char, CUniValue>& entry : values) {
        CUniValue& variable = m_variables1c8[entry.first];
        variable.m_kind08 = entry.second.m_kind08;
        variable.m_int0c = entry.second.m_int0c;
        variable.m_str = entry.second.m_str.c_str();
    }
}

void CLobbyScript::StartFadeIn(int unused, float seconds) {
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    fade->SetDuration(Common::GetNominalFrameRate() * seconds);
    fade->StartFadeIn();
}

void CLobbyScript::StartFadeOut(int is_white, float seconds) {
    Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
    fade->SetDuration(Common::GetNominalFrameRate() * seconds);
    {
        Common::ScrFade::Color color;
        color.rgba = is_white == 0 ? 0xff000000 : 0xffffffff;
        fade->SetColor(color);
    }
    fade->StartFadeOut();
    fade->SetEnable(1);
}

void CLobbyScript::CloseFrame() {
    CLobbyFrame::GetInstance()->Close();
}

void CLobbyScript::OpenFrame() {
    CLobbyFrame::GetInstance()->Open();
}

int CLobbyScript::GetTaskId(unsigned char index) const {
    LobbyScriptTask* task = m_tasksa0[index];
    if (task != nullptr) {
        return task->m_id00;
    }
    return -1;
}

unsigned char CLobbyScript::GetTaskCount() const {
    return static_cast<unsigned char>(m_tasksa0.size());
}

int CLobbyScript::IsAtLastLine() const {
    return m_line98 >= m_data08.m_values.GetSize() ? 1 : 0;
}

// The script has no lines left and no task does anything but wait.
int CLobbyScript::IsIdle() const {
    if (m_line98 < m_data08.m_values.GetSize() || m_unkb8.size() != 0) {
        return 0;
    }
    for (unsigned char i = 0; i < m_tasksa0.size(); ++i) {
        LobbyScriptTask* task = m_tasksa0[i];
        int count = static_cast<int>(task->m_commands10.size());
        if (count == 0) {
            continue;
        }
        if (count != 1 || task->m_commands10[0]->m_kind10 != 0xc7 || m_data08.m_unk20 == 1) {
            return 0;
        }
    }
    return 1;
}

int CLobbyScript::IsUnk88() const {
    return m_unk88 != 0;
}

void CLobbyScript::SetUnk1c0(void* value) {
    m_unk1c0 = value;
}

void CLobbyScript::Rewind() {
    m_line98 = 0;
}

// Gives the data of the script back; returns 0 without a manager or as long as the data is not loaded.
int CLobbyScript::ReleaseData() {
    LobbyScriptDataMgrRef* mgr = m_data_mgr;
    if (mgr != nullptr) {
        std::unordered_map<int, LobbyScriptRefEntry>& ref_map = mgr->GetRefMap();
        MonitorLock lock(mgr->m_monitor);
        int key = m_script_id;
        std::unordered_map<int, LobbyScriptRefEntry>::iterator it = ref_map.find(key);
        if (it == ref_map.end()) {
            m_script_id = -1;
            m_unk7ec = -1;
            return 1;
        }
        if (it->second.is_loaded != 0) {
            --it->second.ref_count;
            if (it->second.ref_count <= 0) {
                ref_map.erase(it);
            }
            m_script_id = -1;
            m_unk7ec = -1;
            return 1;
        }
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
