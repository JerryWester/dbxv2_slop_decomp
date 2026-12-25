#include <math.h>
#include "Game/Menu/OggyBase.h"
#include "Game/Menu/TalkWin.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"
#include "Game/Lobby/CConfig.h"
#include "Game/Lobby/CLobbyFrame.h"
#include "Game/Lobby/CLobbyScript.h"
#include "Game/Lobby/CLobbySound.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Eva/EmDrawContext.h"
#include "XG/OggyManager.h"

// Out of line in retail: the destructor of the wide strings (0x140049330).
namespace std {
extern template basic_string<wchar_t>::~basic_string();
extern template vector<XG::Game::Lobby::LobbyScriptLine>::~vector();              // 0x1403bc580
extern template void vector<XG::Game::Lobby::LobbyScriptLine>::_Assign_range<XG::Game::Lobby::LobbyScriptLine*>(
    XG::Game::Lobby::LobbyScriptLine*, XG::Game::Lobby::LobbyScriptLine*, forward_iterator_tag);  // 0x140418e00
}

namespace XG {
namespace Game {
namespace Battle {
Eva::EmQuat* MultiplyQuat(Eva::EmQuat* a, const Eva::EmQuat* b);  // 0x140098350, in CameraBase.cpp
}

namespace Lobby {

// Only the slot that is used here.
class CLobbyCharaManager {
public:
    virtual ~CLobbyCharaManager();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual ILobbyChara* vf11(int id);

    static CLobbyCharaManager* GetInstance();  // 0x1403bc240
};

// ILobbyObject::SetVelocity, 0x1404ab090. The two headers cannot be used together.
void LobbyScriptSetVelocity(ILobbyChara* chara, const Eva::EmVector& velocity);
// 0x1404a51a0, not reviewed. GUESS: the angles of a direction, either may be missing.
void sub_1404a51a0(const Eva::EmVector* direction, float* pitch, float* yaw);
// 0x1403d04a0, not reviewed. Finds the control place of a curve and the ratio of its two parts.
void sub_1403d04a0(Eva::EmVector* control, float* unk, float* ratio, const Eva::EmVector* from,
                   const Eva::EmVector* to, const Eva::EmVector* next);
// 0x1403d0d00, not reviewed. A place of a data->m_curve.
void sub_1403d0d00(const float* t, const float* from_x, const float* from_z, const float* to_x, const float* to_z,
                   const float* control_x, const float* control_z, float* x, float* z);

namespace {

const float kPi = 3.14159265f;

// The character of a task.
inline ILobbyChara* FindChara(int id) {
    return CLobbyCharaManager::GetInstance()->vf11(id);
}

inline Eva::EmVector Add(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_add_ps(a.v, b.v);
    return a;
}

inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}

inline void SetSpeed(ILobbyChara* chara, float speed, const Eva::EmVector& direction) {
    LobbyScriptSetVelocity(chara, Eva::EmVector(speed, speed, speed, speed) * direction);
}

inline float GetLength(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return sqrtf(y * y + x * x + z * z);
}

inline float Normalize(Eva::EmVector& v) {
    const float length = GetLength(v);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
    return length;
}

inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.y * b.y + a.x * b.x + a.z * b.z;
}

inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

inline float ClampCosine(float value) {
    return value < -1.0f ? -1.0f : value > 1.0f ? 1.0f : value;
}

inline float QuantizeAngle(float angle) {
    float scaled = angle * 10430.378f;
    float rounded = static_cast<float>(static_cast<int>(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.49999994f));
    return static_cast<float>(static_cast<unsigned short>(static_cast<int>(rounded))) * 9.58738019e-05f;
}

inline Eva::EmQuat QuatFromAxis(const Eva::EmVector& axis, float angle) {
    const float s = sinf(angle * 0.5f);
    const float c = cosf(angle * 0.5f);
    Eva::EmQuat q;
    q.v = _mm_setr_ps(axis.x * s, axis.y * s, axis.z * s, c);
    return q;
}

// Turns a direction about an axis.
inline Eva::EmVector Turn(const Eva::EmVector& direction, const Eva::EmVector& axis, float angle) {
    const Eva::EmQuat turn = QuatFromAxis(axis, angle);
    Eva::EmQuat inverse;
    inverse.v = _mm_setr_ps(-turn.x, -turn.y, -turn.z, turn.w);
    Eva::EmQuat point;
    point.v = _mm_setr_ps(direction.x, direction.y, direction.z, 0.0f);
    Eva::EmQuat q = turn;
    q = *Battle::MultiplyQuat(&q, &point);
    q = *Battle::MultiplyQuat(&q, &inverse);
    Eva::EmVector r;
    r.v = q.v;
    return r;
}

inline void PlayMoveAction(ILobbyChara* chara, int action, int air_action) {
    if (chara->vf27() == 0) {
        if (!chara->IsAirborne()) {
            if (chara->m_action630.m_id != action) {
                chara->PlayAction(action, 1, 0);
            }
        } else if (chara->m_action630.m_id != air_action) {
            chara->PlayAction(air_action, 1, 0);
        }
    }
}

inline void PlayWalk(ILobbyChara* chara) {
    PlayMoveAction(chara, 2, 4);
}

inline void PlayRun(ILobbyChara* chara) {
    PlayMoveAction(chara, 6, 8);
}

}  // namespace

CLobbyScript::CLobbyScript() {
    m_camera130 = nullptr;
    m_menu_d0 = nullptr;
    m_talk_window_d8 = nullptr;
    m_data_mgr = nullptr;
    m_unk1c0 = nullptr;
    m_unk770 = nullptr;
    m_lists778 = nullptr;
    m_unk780 = nullptr;
    m_unk788 = nullptr;
    m_unk790 = nullptr;
    m_unk798 = nullptr;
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

// Not exact: retail does not clear the first pointer of m_commands10 a second time and does not keep the
// new task on the stack.
void CLobbyScript::CreateTask(unsigned char index, int id) {
    DeleteTask(index);
    LobbyScriptTask* task = new (nullptr, -1, nullptr) LobbyScriptTask();
    task->m_id00 = id;
    m_tasksa0[index] = task;
    task->m_commands10.clear();
    task->m_places60.clear();
    task->m_is_joining78 = 0;
    task->m_joint80.v = _mm_setzero_ps();
    task->m_unk90.v = _mm_setzero_ps();
    task->m_controla0.v = _mm_setzero_ps();
    task->m_ratiob0 = 0.0f;
    ILobbyChara* chara = FindChara(m_tasksa0[index]->m_id00);
    task->m_position40.v = chara->m_position7f0.v;
    task->m_last_position50.v = chara->m_position7f0.v;
}

// Not exact: DeleteTask, which is expanded here, has one register less.
void CLobbyScript::Finalize() {
    m_unk88 = 0;
    m_unk94 = 0;
    m_line98 = 0;
    m_unk138 = 0;
    m_str140.clear();
    m_unk9c = -1;
    m_str7f0.clear();
    if (m_camera130 != nullptr) {
        m_camera130->Uninstantiate();
        m_camera130 = nullptr;
    }
    ClearCommands();
    for (int i = 0; i < sizeof(m_variables1c8) / sizeof(m_variables1c8[0]); ++i) {
        m_variables1c8[i].m_kind08 = -1;
        m_variables1c8[i].m_int0c = 0;
        m_variables1c8[i].m_str.clear();
    }
    m_map7a0.clear();
    for (unsigned int i = 0; i < m_tasksa0.size(); ++i) {
        DeleteTask(static_cast<unsigned char>(i));
    }
    m_tasksa0.clear();
    delete m_lists778;
    m_camera130 = nullptr;
    m_menu_d0 = nullptr;
    m_talk_window_d8 = nullptr;
    m_data_mgr = nullptr;
    m_unk1c0 = nullptr;
    m_unk770 = nullptr;
    m_lists778 = nullptr;
    m_unk780 = nullptr;
    m_unk788 = nullptr;
    m_unk790 = nullptr;
    m_unk798 = nullptr;
    m_unk7e0 = nullptr;
    m_script_id = -1;
    m_unk7ec = -1;
}

// Drops the commands of a task and its way.
void CLobbyScript::ClearTask(unsigned char index) {
    LobbyScriptTask* task = m_tasksa0[index];
    if (task != nullptr) {
        for (unsigned int i = 0; i < task->m_commands10.size();) {
            std::vector<LobbyScriptCommand*>::iterator it = task->m_commands10.begin() + i;
            delete *it;
            task->m_commands10.erase(it);
        }
        for (std::vector<LobbyScriptPlace*>::iterator it = task->m_places60.begin(); it != task->m_places60.end();) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
            it = task->m_places60.erase(it);
        }
        std::vector<LobbyScriptPlace*>().swap(task->m_places60);
        std::vector<LobbyScriptCommand*>().swap(task->m_commands10);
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

void CLobbyScript::SetData(const LobbyScriptData08& data, unsigned char task_count) {
    m_camera130 = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, nullptr);
    m_data08 = data;
    m_tasksa0.resize(task_count);
}

// Not exact: retail keeps the index, the task and the script in three registers, ours reuses that of the index.
inline void CLobbyScript::DeleteTask(unsigned char index) {
    ClearTask(index);
    LobbyScriptTask* task = m_tasksa0[index];
    if (task != nullptr) {
        delete task;
        m_tasksa0[index] = nullptr;
    }
}

void CLobbyScript::SetUnk790(void* owner, void* unk790, void* unk798) {
    m_unk7e0 = owner;
    m_unk790 = unk790;
    m_unk798 = unk798;
}

void CLobbyScript::SetUnk780(void* owner, void* unk780, Callback unk788) {
    m_unk7e0 = owner;
    m_unk780 = unk780;
    m_unk788 = unk788;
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

// The kind of a quest from the letters its name starts with. GUESS: name.
int CLobbyScript::GetQuestKind(std::string name) {
    int kind = 0;
    if (name.compare("TMQ") == 0) {
        kind = 1;
    } else if (name.compare("BAQ") == 0) {
        kind = 2;
    } else if (name.compare("TCQ") == 0) {
        kind = 3;
    } else if (name.compare("HLQ") == 0) {
        kind = 4;
    } else if (name.compare("RBQ") == 0) {
        kind = 5;
    } else if (name.compare("CHQ") == 0) {
        kind = 6;
    } else if (name.compare("MOQ") == 0) {
        kind = 3;
    } else if (name.compare("LEQ") == 0) {
        kind = 7;
    } else if (name.compare("OSQ") == 0) {
        kind = 11;
    } else if (name.compare("PRB") == 0) {
        kind = 12;
    } else if (name.compare("PRD") == 0) {
        kind = 13;
    } else if (name.compare("RBD") == 0) {
        kind = 14;
    } else if (name.compare("RBS") == 0) {
        kind = 15;
    } else if (name.compare("GBB") == 0) {
        kind = 16;
    } else if (name.compare("EVT") == 0) {
        kind = 17;
    } else if (name.compare("CBF") == 0) {
        kind = 18;
    }
    return kind;
}

int CLobbyScript::IsAtLastLine() const {
    return m_line98 >= m_data08.m_lines.size() ? 1 : 0;
}

// The script has no lines left and no task does anything but play an action.
int CLobbyScript::IsIdle() const {
    if (m_line98 < m_data08.m_lines.size() || m_unkb8.size() != 0) {
        return 0;
    }
    for (unsigned char i = 0; i < m_tasksa0.size(); ++i) {
        LobbyScriptTask* task = m_tasksa0[i];
        int count = static_cast<int>(task->m_commands10.size());
        if (count == 0) {
            continue;
        }
        if (count != 1 || task->m_commands10[0]->m_data10.m_kind != kLobbyCommandPlayAction || m_data08.m_unk20 == 1) {
            return 0;
        }
    }
    return 1;
}

void CLobbyScript::CreateLists() {
    if (m_lists778 != nullptr) {
        delete m_lists778;
        m_lists778 = nullptr;
    }
    m_lists778 = new (nullptr, -1, nullptr) std::unordered_map<std::string, LobbyScriptNameLists>;
}

// Drops the commands whose sound has ended.
void CLobbyScript::UpdateSounds() {
    for (std::vector<LobbyScriptCommand*>::iterator it = m_sounds100.begin(); it != m_sounds100.end();) {
        LobbyScriptCommand* command = *it;
        if (!CLobbySound::GetInstance()->IsPlaying(command->m_sound_name14c) &&
            !CLobbySound::GetInstance()->IsRequested(command->m_sound_name14c)) {
            if (command->m_is_waited04 != 0) {
                for (std::vector<LobbyScriptWait*>::iterator wait_it = m_waits118.begin(); wait_it != m_waits118.end(); ++wait_it) {
                    LobbyScriptWait* wait = *wait_it;
                    if (wait->m_command08 == command) {
                        m_waits118.erase(wait_it);
                        delete wait;
                        break;
                    }
                }
            }
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
            it = m_sounds100.erase(it);
        } else {
            ++it;
        }
    }
}

void CLobbyScript::AddDataRef(int id, int kind) {
    LobbyScriptDataMgrRef* mgr = m_data_mgr;
    if (mgr != nullptr) {
        std::unordered_map<int, LobbyScriptRefEntry>& ref_map = mgr->GetRefMap();
        MonitorLock lock(mgr->m_monitor);
        const int key = id;
        std::unordered_map<int, LobbyScriptRefEntry>::iterator it = ref_map.find(key);
        if (it == ref_map.end()) {
            LobbyScriptRefEntry entry;
            entry.kind = kind;
            entry.ref_count = 0;
            entry.is_loaded = 0;
            it = ref_map.insert(std::unordered_map<int, LobbyScriptRefEntry>::value_type(key, entry)).first;
        }
        ++it->second.ref_count;
    }
}

void CLobbyScript::AddWait(LobbyScriptCommand* command, unsigned short id) {
    if (command->m_is_waited04 != 0) {
        LobbyScriptWait* wait = new (nullptr, -1, nullptr) LobbyScriptWait;
        wait->m_command08 = command;
        wait->m_id00 = id;
        m_waits118.push_back(wait);
    }
}

inline int CLobbyScript::FaceTask(const int& task_index, LobbyScriptCommandData* data) {
    int result = 1;
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    const LobbyScriptTask* other_task = m_tasksa0[data->m_task_index10];
    ILobbyChara* other = FindChara(other_task != nullptr ? other_task->m_id00 : -1);
    const Eva::EmVector way = Subtract(other->m_position7f0, chara->m_position7f0);
    Eva::EmVector direction;
    direction.x = way.x;
    direction.y = 0.0f;
    direction.z = way.z;
    direction.w = way.w;
    Normalize(direction);
    chara->sub_14048bf70(direction, 0);
    const float current = chara->m_yaw910;
    float yaw = 0.0f;
    sub_1404a51a0(&direction, nullptr, &yaw);
    const float difference = fabsf(yaw - current);
    if (difference <= 0.0125f || difference >= 2.0f * kPi - 0.0125f) {
        result = 0;
    }
    return result;
}

inline int CLobbyScript::TurnTo(const int& task_index, LobbyScriptCommandData* data) {
    int result = 1;
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    const float yaw = QuantizeAngle(data->m_angle10 + kPi);
    chara->sub_14048c0f0(yaw, 0);
    const float difference = fabsf(chara->m_yaw910 - yaw);
    if (difference <= 0.0125f || difference >= 2.0f * kPi - 0.0125f) {
        result = 0;
    }
    chara->sub_1404aae80();
    return result;
}

int CLobbyScript::RunMoveCommand(int unk1, const int& task_index, LobbyScriptCommand* command, void* unk) {
    LobbyScriptCommandData* data = &command->m_data10;
    int result = 0;
    switch (data->m_kind) {
    case kLobbyCommandWalkB9:
    case kLobbyCommandWalkBa:
    case kLobbyCommandWalkBb:
    case kLobbyCommandWalkC0:
        result = Walk(task_index, data, command->m_is_started0c, unk);
        break;
    case kLobbyCommandWalkCurveBc:
    case kLobbyCommandWalkCurveBd:
    case kLobbyCommandRunCurve:
        result = MoveOnCurve(task_index, data, command->m_is_started0c, unk);
        break;
    case kLobbyCommandWalkCircle:
    case kLobbyCommandRunCircle:
        result = MoveOnCircle(task_index, data, command->m_is_started0c, unk);
        break;
    case kLobbyCommandWalkArc:
    case kLobbyCommandRunArc:
        result = MoveOnArc(task_index, data, command->m_is_started0c, unk);
        break;
    case kLobbyCommandRunC1:
    case kLobbyCommandRunC2:
        result = Run(task_index, data, command->m_is_started0c, unk);
        break;
    case kLobbyCommandMoveVertically:
        result = MoveVertically(task_index, data, command->m_is_started0c, unk);
        break;
    case kLobbyCommandPlayAction:
        result = PlayAction(task_index, data, command->m_is_started0c, unk);
        break;
    case kLobbyCommandFaceTask:
        result = FaceTask(task_index, data);
        break;
    case kLobbyCommandTurnCa:
    case kLobbyCommandTurnCb:
    case kLobbyCommandTurnCc:
    case kLobbyCommandTurnCd:
        result = TurnTo(task_index, data);
        break;
    case kLobbyCommandUnkC8:
    case kLobbyCommandUnkCe:
    case kLobbyCommandUnkCf:
    case kLobbyCommandUnkD0:
        result = 0;
        break;
    }
    return result;
}

// Not exact: retail takes the length of the direction, here it is the distance again.
int CLobbyScript::MoveVertically(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk) {
    int result = 1;
    CConfig* config = CConfig::GetInstance();
    LobbyScriptTask* task = m_tasksa0[task_index];
    Eva::EmVector step = Subtract(task->m_position40, task->m_last_position50);
    Eva::EmVector moved(task->m_position40.x - task->m_start30.x, task->m_position40.y - task->m_start30.y,
                        task->m_position40.z - task->m_start30.z, 0.0f);
    const float way = Subtract(task->m_places60[0]->m_position00, task->m_position40).y;
    const float distance = fabsf(way);
    Eva::EmVector direction(0.0f, -1.0f, 0.0f, 0.0f);
    if (distance > 0.0f) {
        direction.x = 0.0f;
        direction.y = way;
        direction.z = 0.0f;
        direction.w = 0.0f;
        const float length =
            sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
        if (length != 0.0f) {
            direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / length));
        }
    }
    if (distance < fabsf(step.y) + 0.01f) {
        result = 0;
    } else if (data->m_move.m_max_distance > 0.0f && GetLength(moved) >= data->m_move.m_max_distance) {
        result = 0;
    }
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    if (chara->vf27() == 0) {
        const float rise = chara->GetVelocity().y;
        if (0.0f > rise) {
            if (chara->m_action630.m_id != 14) {
                chara->PlayAction(14, 1, 0);
            }
        } else if (chara->m_action630.m_id != 13) {
            chara->PlayAction(13, 1, 0);
        }
    }
    if (result != 0) {
        chara->sub_14048bf70(direction, 0);
    }
    SetSpeed(chara, config->GetVerticalSpeed(), direction);
    return result;
}

int CLobbyScript::PlayAction(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk) {
    int result = 1;
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    if (chara->m_unk5a8 == nullptr) {
        return result;
    }
    const int current = chara->GetActionId();
    LobbyScriptCommandData::Action& action = data->m_action;
    if (action.m_is_ended20 != 0) {
        return 0;
    }
    if (action.m_is_ending1c != 0) {
        if (sub_1404a5a80(current)) {
            if (chara->m_action630.sub_140491630(current + 1)) {
                chara->PlayAction(current + 1, 1, 0);
                return result;
            }
        } else if (sub_1404a5ba0(current)) {
            if (!chara->m_action630.sub_140491590()) {
                return result;
            }
        }
        chara->sub_1404871e0(1);
        return 0;
    }
    if (current != action.m_id10) {
        action.m_is_started18 = 0;
    }
    if (action.m_is_started18 == 0) {
        if (chara->m_action630.m_id != action.m_id10) {
            chara->PlayAction(action.m_id10, 1, 0);
        }
        action.m_is_started18 = 1;
    } else {
        LobbyCharaAction& motion = chara->m_action630;
        const int is_once = action.m_is_once14;
        const int is_over = motion.sub_140491590();
        if (is_once != 0) {
            if (is_over) {
                result = 0;
            }
        } else if (is_over) {
            result = 0;
        } else if (motion.IsFinished() && motion.IsRepeating()) {
            action.m_is_ending1c = 1;
        }
    }
    return result;
}

int CLobbyScript::Run(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk) {
    int result = 1;
    LobbyScriptTask* task = m_tasksa0[task_index];
    Eva::EmVector step = Subtract(task->m_position40, task->m_last_position50);
    const Eva::EmVector way = Subtract(task->m_places60[0]->m_position00, task->m_position40);
    const float distance = GetLength(way);
    Eva::EmVector direction = way;
    Normalize(direction);
    if (distance < GetLength(step) + 0.01f) {
        result = 0;
    }
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    PlayRun(chara);
    if (result != 0) {
        chara->sub_14048bf70(direction, 0);
    }
    SetSpeed(chara, CConfig::GetInstance()->GetRunSpeed(), direction);
    return result;
}

int CLobbyScript::Walk(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk) {
    int result = 1;
    CConfig* config = CConfig::GetInstance();
    LobbyScriptTask* task = m_tasksa0[task_index];
    Eva::EmVector step = Subtract(task->m_position40, task->m_last_position50);
    Eva::EmVector moved(task->m_position40.x - task->m_start30.x, task->m_position40.y - task->m_start30.y,
                        task->m_position40.z - task->m_start30.z, 0.0f);
    const Eva::EmVector way = Subtract(task->m_places60[0]->m_position00, task->m_position40);
    const float distance = GetLength(way);
    Eva::EmVector direction;
    direction.x = way.x;
    direction.y = way.y;
    direction.z = way.z;
    direction.w = 0.0f;
    Normalize(direction);
    if (distance < GetLength(step) + 0.01f) {
        result = 0;
    } else if (data->m_move.m_max_distance > 0.0f && GetLength(moved) >= data->m_move.m_max_distance) {
        result = 0;
    }
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    PlayWalk(chara);
    if (result != 0) {
        chara->sub_14048bf70(direction, 0);
    }
    SetSpeed(chara, config->GetWalkSpeed(), direction);
    return result;
}

// Not exact. Goes around the first place until it is on the side of the second; the height of the third
// place tells the way around.
int CLobbyScript::MoveOnArc(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk) {
    int result = 1;
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    LobbyScriptTask* task = m_tasksa0[task_index];
    LobbyScriptPlace** places = &task->m_places60[0];
    const Eva::EmVector position(task->m_position40.x, 0.0f, task->m_position40.z, 0.0f);
    const Eva::EmVector last(task->m_last_position50.x, 0.0f, task->m_last_position50.z, 0.0f);
    const float step = GetLength(Subtract(position, last));
    float speed = data->m_kind == kLobbyCommandRunArc ? CConfig::GetInstance()->GetRunSpeed()
                                                      : CConfig::GetInstance()->GetWalkSpeed();
    if (is_started == 0) {
        const Eva::EmVector from = task->m_position40;
        data->m_curve.m_distance28 = 0.0f;
        Eva::EmVector center = places[0]->m_position00;
        center.y = 0.0f;
        Eva::EmVector to = places[1]->m_position00;
        to.y = 0.0f;
        Eva::EmVector to_end = Subtract(to, center);
        const float radius = GetLength(to_end);
        if (radius != 0.0f) {
            const float scale = 1.0f / radius;
            to_end = Eva::EmVector(scale, scale, scale, scale) * to_end;
        }
        Eva::EmVector to_start(from.x - center.x, 0.0f, from.z - center.z, 0.0f);
        const float length = GetLength(to_start);
        if (length != 0.0f) {
            const float scale = 1.0f / length;
            to_start = Eva::EmVector(scale, scale, scale, scale) * to_start;
        }
        Eva::EmVector start;
        start.x = center.x;
        start.y = 0.0f;
        start.z = center.z;
        start.w = center.w;
        start.v = _mm_add_ps(start.v, _mm_mul_ps(_mm_set1_ps(radius), to_start.v));
        task->m_pointsb4[0].m_x = start.x;
        task->m_pointsb4[0].m_z = start.z;
        task->m_pointsb4[0].m_length = 0.0f;
        const float cosine = ClampCosine(Dot(to_start, to_end));
        float angle = 0.0f;
        if (cosine < 0.999847710f) {
            angle = acosf(cosine);
        }
        const Eva::EmVector axis(0.0f, places[2]->m_position00.y, 0.0f, 0.0f);
        if (Dot(Turn(to_start, axis, angle), to_end) < 0.999847710f) {
            angle = 2.0f * kPi - angle;
        }
        for (int i = 1; i <= 64; ++i) {
            const Eva::EmVector r = Turn(to_start, axis, static_cast<float>(i) * (1.0f / 64.0f) * angle);
            LobbyScriptCurvePoint& point = task->m_pointsb4[i];
            const LobbyScriptCurvePoint& previous = task->m_pointsb4[i - 1];
            point.m_x = radius * r.x + center.x;
            point.m_z = radius * r.z + center.z;
            const float x = point.m_x - previous.m_x;
            const float z = point.m_z - previous.m_z;
            point.m_length = sqrtf(x * x + z * z) + previous.m_length;
        }
        task->m_is_joining78 = 1;
    }
    if (task->m_is_joining78 != 0) {
        const float x = task->m_pointsb4[0].m_x - task->m_position40.x;
        const float z = task->m_pointsb4[0].m_z - task->m_position40.z;
        if (speed * speed > x * x + z * z) {
            task->m_is_joining78 = 0;
        }
    } else {
        data->m_curve.m_distance28 += step;
    }
    if (data->m_kind == kLobbyCommandRunArc) {
        PlayRun(chara);
    } else {
        PlayWalk(chara);
    }
    float distance = step + data->m_curve.m_distance28;
    if (distance <= 0.0f) {
        distance = step;
    }
    Eva::EmVector target(task->m_pointsb4[0].m_x, 0.0f, task->m_pointsb4[0].m_z, 0.0f);
    if (task->m_is_joining78 == 0) {
        if (distance >= task->m_pointsb4[64].m_length) {
            target.v = _mm_setr_ps(task->m_pointsb4[64].m_x, 0.0f, task->m_pointsb4[64].m_z, 0.0f);
            const float rest = GetLength(Subtract(target, position));
            result = speed < rest ? 1 : 0;
            speed = rest < speed ? rest : speed;
        } else {
            if (distance <= 0.0f) {
                distance = 0.03f;
            }
            for (int i = 64; i >= 0; --i) {
                if (distance >= task->m_pointsb4[i].m_length) {
                    if (i < 64) {
                        target.x = task->m_pointsb4[i + 1].m_x;
                        target.z = task->m_pointsb4[i + 1].m_z;
                    }
                    break;
                }
                if (i == 0) {
                    target.x = task->m_pointsb4[1].m_x;
                    target.z = task->m_pointsb4[1].m_z;
                }
            }
        }
    }
    Eva::EmVector direction = Subtract(target, position);
    Normalize(direction);
    if (result != 0) {
        chara->sub_14048bf70(direction, 0);
    }
    SetSpeed(chara, speed, direction);
    return result;
}

// Not exact. Goes around the middle between the character and the second place; the first place gives
// the plane of the circle, and the way begins at the third.
int CLobbyScript::MoveOnCircle(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk) {
    int result = 1;
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    LobbyScriptTask* task = m_tasksa0[task_index];
    LobbyScriptPlace** places = &task->m_places60[0];
    const Eva::EmVector position(task->m_position40.x, 0.0f, task->m_position40.z, 0.0f);
    const Eva::EmVector last(task->m_last_position50.x, 0.0f, task->m_last_position50.z, 0.0f);
    const float step = GetLength(Subtract(position, last));
    float speed = data->m_kind == kLobbyCommandRunCircle ? CConfig::GetInstance()->GetRunSpeed()
                                                         : CConfig::GetInstance()->GetWalkSpeed();
    const LobbyScriptPlace* end = places[2];
    if (is_started == 0) {
        data->m_curve.m_distance28 = 0.0f;
        Eva::EmVector center;
        center.v = _mm_mul_ps(Add(position, places[1]->m_position00).v, _mm_set1_ps(0.5f));
        Eva::EmVector to_start = Subtract(position, center);
        const float radius = Normalize(to_start);
        Eva::EmVector axis = Cross(Subtract(places[0]->m_position00, center), Subtract(places[1]->m_position00, center));
        Normalize(axis);
        task->m_pointsb4[0].m_x = end->m_position00.x;
        task->m_pointsb4[0].m_z = end->m_position00.z;
        task->m_pointsb4[0].m_length = 0.0f;
        for (int i = 1; i <= 64; ++i) {
            const Eva::EmVector r = Turn(to_start, axis, static_cast<float>(i) * (1.0f / 64.0f) * (2.0f * kPi));
            LobbyScriptCurvePoint& point = task->m_pointsb4[i];
            const LobbyScriptCurvePoint& previous = task->m_pointsb4[i - 1];
            point.m_x = radius * r.x + center.x;
            point.m_z = radius * r.z + center.z;
            const float x = point.m_x - previous.m_x;
            const float z = point.m_z - previous.m_z;
            point.m_length = sqrtf(x * x + z * z) + previous.m_length;
        }
        task->m_is_joining78 = 1;
    }
    if (task->m_is_joining78 != 0) {
        const float x = task->m_pointsb4[0].m_x - task->m_position40.x;
        const float z = task->m_pointsb4[0].m_z - task->m_position40.z;
        if (speed * speed > x * x + z * z) {
            task->m_is_joining78 = 0;
        }
    } else {
        data->m_curve.m_distance28 += step;
    }
    if (data->m_kind == kLobbyCommandRunCircle) {
        PlayRun(chara);
    } else {
        PlayWalk(chara);
    }
    float distance = step + data->m_curve.m_distance28;
    if (distance <= 0.0f) {
        distance = step;
    }
    Eva::EmVector target(task->m_pointsb4[0].m_x, 0.0f, task->m_pointsb4[0].m_z, 0.0f);
    if (distance > task->m_pointsb4[63].m_length) {
        const float rest = GetLength(Subtract(target, position));
        result = speed < rest ? 1 : 0;
        speed = rest < speed ? rest : speed;
    } else {
        if (distance <= 0.0f) {
            distance = 0.03f;
        }
        for (unsigned int i = 64; i >= 1; --i) {
            if (distance >= task->m_pointsb4[i].m_length) {
                if (i < 64) {
                    target.x = task->m_pointsb4[i + 1].m_x;
                    target.z = task->m_pointsb4[i + 1].m_z;
                }
                break;
            }
            if (i == 1) {
                target.x = task->m_pointsb4[1].m_x;
                target.z = task->m_pointsb4[1].m_z;
            }
        }
    }
    Eva::EmVector direction = Subtract(target, position);
    Normalize(direction);
    if (result != 0) {
        chara->sub_14048bf70(direction, 0);
    }
    SetSpeed(chara, speed, direction);
    return result;
}

// Not exact. Goes to the second place on a curve that leads on to the third one, if there is one.
int CLobbyScript::MoveOnCurve(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk) {
    int result = 1;
    ILobbyChara* chara = FindChara(m_tasksa0[task_index]->m_id00);
    LobbyScriptTask* task = m_tasksa0[task_index];
    std::vector<LobbyScriptPlace*>::iterator it = task->m_places60.begin();
    const Eva::EmVector& from = it[0]->m_position00;
    const Eva::EmVector& to = it[1]->m_position00;
    Eva::EmVector& control = data->m_curve.m_control;
    float& ratio = data->m_curve.m_ratio20;
    const Eva::EmVector position(task->m_position40.x, 0.0f, task->m_position40.z, 0.0f);
    const Eva::EmVector last(task->m_last_position50.x, 0.0f, task->m_last_position50.z, 0.0f);
    const float step = GetLength(Subtract(position, last));
    if (is_started == 0) {
        data->m_curve.m_distance28 = 0.0f;
        sub_1403d04a0(&control, &data->m_curve.m_ratio24, &ratio, &task->m_position40, &to, &from);
        task->m_pointsb4[0].m_x = task->m_position40.x;
        task->m_pointsb4[0].m_z = task->m_position40.z;
        task->m_pointsb4[0].m_length = 0.0f;
        float from_x = 0.0f;
        float from_z = 0.0f;
        float to_x = 0.0f;
        float to_z = 0.0f;
        float control_x = 0.0f;
        float control_z = 0.0f;
        for (int i = 1; i <= 64; ++i) {
            float t = static_cast<float>(i) * (1.0f / 64.0f);
            float x;
            float z;
            sub_1403d0d00(&t, &task->m_position40.x, &task->m_position40.z, &to.x, &to.z, &control.x,
                          &control.z, &x, &z);
            float weight = 1.0f;
            float other_weight = 0.0f;
            float other_x = 0.0f;
            float other_z = 0.0f;
            float other_t = 0.0f;
            if (t < ratio) {
                if (i == 1) {
                    from_x = task->m_joint80.x;
                    from_z = task->m_joint80.z;
                    to_x = from.x;
                    to_z = from.z;
                    control_x = task->m_controla0.x;
                    control_z = task->m_controla0.z;
                }
                if (task->m_is_joining78 != 0) {
                    weight = t / ratio;
                    other_t = (1.0f - task->m_ratiob0) * weight + task->m_ratiob0;
                    other_weight = 1.0f - weight;
                }
            } else {
                if (t - 1.0f / 64.0f < ratio) {
                    task->m_is_joining78 = 0;
                    if (it + 2 != task->m_places60.end()) {
                        LobbyScriptPlace* next = it[2];
                        const int kind = next->m_command10->m_data10.m_kind;
                        if (kind == kLobbyCommandWalkCurveBc || kind == kLobbyCommandWalkCurveBd ||
                            kind == kLobbyCommandRunCurve) {
                            float unk50;
                            sub_1403d04a0(&task->m_controla0, &unk50, &task->m_ratiob0, &from, &next->m_position00, &to);
                            task->m_joint80 = from;
                            task->m_is_joining78 = 1;
                        }
                        from_x = task->m_joint80.x;
                        from_z = task->m_joint80.z;
                        to_x = next->m_position00.x;
                        to_z = next->m_position00.z;
                        control_x = task->m_controla0.x;
                        control_z = task->m_controla0.z;
                    }
                }
                if (task->m_is_joining78 != 0) {
                    const float part = (t - ratio) / (1.0f - ratio);
                    weight = 1.0f - part;
                    other_t = part * task->m_ratiob0;
                    other_weight = 1.0f - weight;
                }
            }
            sub_1403d0d00(&other_t, &from_x, &from_z, &to_x, &to_z, &control_x, &control_z, &other_x, &other_z);
            LobbyScriptCurvePoint& point = task->m_pointsb4[i];
            const LobbyScriptCurvePoint& previous = task->m_pointsb4[i - 1];
            point.m_x = other_x * other_weight + weight * x;
            point.m_z = other_z * other_weight + weight * z;
            const float dx = point.m_x - previous.m_x;
            const float dz = point.m_z - previous.m_z;
            point.m_length = sqrtf(dx * dx + dz * dz) + previous.m_length;
        }
    } else {
        data->m_curve.m_distance28 += step;
    }
    if (data->m_kind == kLobbyCommandRunCurve) {
        PlayRun(chara);
    } else {
        PlayWalk(chara);
    }
    float distance = step + data->m_curve.m_distance28;
    if (distance <= 0.0f) {
        distance = step;
    }
    Eva::EmVector target = to;
    if (distance > task->m_pointsb4[63].m_length) {
        if (step > GetLength(Subtract(target, position))) {
            result = 0;
        }
    } else {
        if (distance <= 0.0f) {
            distance = 0.03f;
        }
        for (unsigned int i = 64; i >= 1; --i) {
            if (distance >= task->m_pointsb4[i].m_length) {
                if (i < 64) {
                    target.x = task->m_pointsb4[i + 1].m_x;
                    target.z = task->m_pointsb4[i + 1].m_z;
                }
                break;
            }
            if (i == 1) {
                target.x = task->m_pointsb4[1].m_x;
                target.z = task->m_pointsb4[1].m_z;
            }
        }
    }
    Eva::EmVector direction = Subtract(target, position);
    Normalize(direction);
    if (result != 0) {
        chara->sub_14048bf70(direction, 0);
    }
    const float speed = data->m_kind == kLobbyCommandRunCurve ? CConfig::GetInstance()->GetRunSpeed()
                                                              : CConfig::GetInstance()->GetWalkSpeed();
    SetSpeed(chara, speed, direction);
    return result;
}

int CLobbyScript::IsUnk88() const {
    return m_unk88 != 0;
}

void CLobbyScript::SetUnk1c0(void* value) {
    m_unk1c0 = value;
}

void CLobbyScript::RemoveWait(LobbyScriptCommand* command) {
    for (std::vector<LobbyScriptWait*>::iterator it = m_waits118.begin(); it != m_waits118.end(); ++it) {
        LobbyScriptWait* wait = *it;
        if (wait->m_command08 == command) {
            m_waits118.erase(it);
            delete wait;
            break;
        }
    }
}

// Drops every command of the script and what they show.
void CLobbyScript::ClearCommands() {
    for (unsigned int i = 0; i < m_tasksa0.size(); ++i) {
        ClearTask(static_cast<unsigned char>(i));
    }
    for (unsigned int i = 0; i < m_waits118.size();) {
        std::vector<LobbyScriptWait*>::iterator it = m_waits118.begin() + i;
        if (*it != nullptr) {
            delete *it;
        }
        m_waits118.erase(it);
    }
    std::vector<LobbyScriptWait*>().swap(m_waits118);
    for (unsigned int i = 0; i < m_unkb8.size();) {
        std::vector<LobbyScriptCommand*>::iterator it = m_unkb8.begin() + i;
        if (*it != nullptr) {
            delete *it;
        }
        m_unkb8.erase(it);
    }
    if (m_menu_d0 != nullptr) {
        delete m_menu_d0;
        m_menu_d0 = nullptr;
    }
    if (m_talk_window_d8 != nullptr) {
        delete m_talk_window_d8;
        m_talk_window_d8 = nullptr;
    }
    m_unke0 = 0;
    for (unsigned int i = 0; i < m_unke8.size();) {
        std::vector<LobbyScriptCommand*>::iterator it = m_unke8.begin() + i;
        if (*it != nullptr) {
            delete *it;
        }
        m_unke8.erase(it);
    }
    m_map7a0.clear();
    m_sounds100.clear();
}

void CLobbyScript::Rewind() {
    m_line98 = 0;
}

// Goes to the line of a label; "-1" is the next line.
void CLobbyScript::GoToLabel(const std::string& label) {
    if (label.compare("-1") == 0) {
        ++m_line98;
        return;
    }
    std::unordered_map<std::string, unsigned short>::iterator it = m_data08.m_labels.find(label);
    if (it != m_data08.m_labels.end()) {
        m_line98 = it->second;
    }
}

int CLobbyScript::IsWaitOver() {
    int result = 1;
    for (LobbyScriptWait* wait : m_waits118) {
        if (wait->m_id00 == m_wait_id90) {
            result = 0;
            break;
        }
    }
    return result;
}

int CLobbyScript::IsUnk14041f6a0(LobbyScriptCamera* camera) {
    if (camera != nullptr && camera->sub_1403b5db0() == 0) {
        return 0;
    }
    return 1;
}

int CLobbyScript::CallUnk788() {
    return m_unk788(m_unk7e0);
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
