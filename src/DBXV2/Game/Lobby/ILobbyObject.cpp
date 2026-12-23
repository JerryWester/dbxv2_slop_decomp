#include "Game/Lobby/ILobbyObject.h"

#include <math.h>
#include <string.h>

#include "Afx/IFramework.h"
#include "Afx/Profile.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/Message/TextDraw.h"
#include "Game/Lobby/CMapAdaptor.h"

namespace std {
extern template wstring& wstring::assign(const wchar_t*);  // 0x140158980
}

// The base of everything that stands in the lobby map.

namespace XG {
namespace Game {

void sub_1402ab5d0(wchar_t* output, size_t count, const wchar_t* format, ...);  // 0x1402ab5d0
int sub_1402e42b0(int icon);  // 0x1402e42b0 GUESS: the size of an icon in a text
// 0x1402e48b0 GUESS: the tag that shows an icon in a text
std::wstring sub_1402e48b0(int icon, int size, int arg3, float scale, int arg5, int arg6);

namespace Lobby {

float sub_1404474e0(float angle, float target, float step);  // 0x1404474e0 turns an angle towards another

class CMap;

// XG::Game::Lobby::CConfig. GUESS: the meaning of the members.
class CConfig : public CSingleton<CConfig> {
public:
    CConfig();              // 0x1403d0da0
    int* sub_1403d0ed0();   // 0x1403d0ed0 whether names are shown

    unsigned char m_pad08[0x100];
    float m_view_distance;  // +0x108
    float m_view_cosine;    // +0x10c
    unsigned char m_pad110[0x20];
};
static_assert(sizeof(CConfig) == 0x130, "CConfig size");

// XG::Game::Lobby::CLobbyObjNameView, which draws the names.
class CLobbyObjNameView : public CSingleton<CLobbyObjNameView> {
public:
    CLobbyObjNameView();                                                // 0x140403b00
    void sub_1404047c0(Common::Message::TextDraw* text);                // 0x1404047c0 releases a text
    Common::Message::TextDraw* sub_140404860(int id, int arg);          // 0x140404860 makes one for an object
    void sub_140404a30(Common::Message::TextDraw* text, int arg);       // 0x140404a30

private:
    unsigned char m_pad08[0x4060];
};
static_assert(sizeof(CLobbyObjNameView) == 0x4068, "CLobbyObjNameView size");

// XG::Game::Lobby::CLobbyObjectManager, which numbers the objects.
class CLobbyObjectManager : public CSingleton<CLobbyObjectManager> {
public:
    CLobbyObjectManager();                       // 0x1404abdc0
    void sub_140499720(unsigned int id);         // 0x140499720 (folded) removes an object
    int sub_140497950(ILobbyObject* object);     // 0x140497950 (folded) adds an object

private:
    unsigned char m_pad08[0x60];
};
static_assert(sizeof(CLobbyObjectManager) == 0x68, "CLobbyObjectManager size");

// XG::Game::Lobby::CPhysicsManager.
class CPhysicsManager : public CSingleton<CPhysicsManager> {
public:
    CPhysicsManager();                    // 0x1404afeb0
    void sub_140499720(unsigned int id);  // 0x140499720 (folded) removes a body

private:
    unsigned char m_pad08[0x20];
};
static_assert(sizeof(CPhysicsManager) == 0x28, "CPhysicsManager size");

// XG::Game::Lobby::CIconNotifyEvent.
class CIconNotifyEvent : public CSingleton<CIconNotifyEvent> {
public:
    CIconNotifyEvent();                      // 0x1404079c0
    void sub_140407fa0(int id, int arg);     // 0x140407fa0 ends a notice

private:
    unsigned char m_pad08[0x68];
};
static_assert(sizeof(CIconNotifyEvent) == 0x70, "CIconNotifyEvent size");

ILobbyObject::ILobbyObject() {
    m_unk040 = 4;
    m_unk010 = 3;
    m_unk014 = 0;
    m_unk018 = -1;
    m_unk008 = 0;
    m_physics_id = -1;
    m_unk2ac = -1;
    m_unk260 = 0;
    m_id = -1;
    m_unk348 = 0;
    m_name_text = nullptr;
    m_flags = 0;
    m_unk248 = -1;
    m_unk24c = -1;
    m_unk34c = -1;
    m_notify_id = -1;
    Release();
}

ILobbyObject::~ILobbyObject() { Release(); }

void ILobbyObject::ShowNameText() {
    if (*CConfig::GetInstance()->sub_1403d0ed0() && m_name_text) {
        vf10();
    }
}

void ILobbyObject::Release() {
    ReleasePhysics();
    int id = m_id;
    if (id != -1) {
        CLobbyObjectManager::GetInstance()->sub_140499720(id);
        m_id = -1;
    }
    ReleaseNotify();
    ReleaseModel();
    m_unk040 = 4;
    m_unk010 = 3;
    m_unk014 = 0;
    m_map_id = -1;
    m_name.clear();
    m_unk008 = 0;
    m_physics_id = -1;
    m_unk2ac = -1;
    m_unk260 = 0;
    m_unk348 = 0;
    m_id = -1;
    m_flags = 0;
    m_unk248 = -1;
    m_unk250 = 700.0f;
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    if (framework) {
        float rate = static_cast<float>((*framework->DoGetProfile())["Graphics/Display/UpdateRate"].GetFloat());
        if (static_cast<int>(rate) == 2) {
            m_unk254 = 0.125f;
        } else {
            m_unk254 = 1.125f;
        }
    }
    m_unk258 = 0.5f;
    m_unk25c = 1.5f;
    m_velocity.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_position.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_unk2f4 = 0;
    m_unk2f8 = 0;
    m_unk2ec = 0;
    m_unk2f0 = 0;
    m_unk300 = 0;
    m_unk304 = 0;
    memset(m_text, 0, sizeof(m_text) + sizeof(m_second_text));
}

void ILobbyObject::ReleasePhysics() {
    if (m_physics_id != -1) {
        CPhysicsManager::GetInstance()->sub_140499720(m_physics_id);
        m_physics_id = -1;
        m_physics.sub_1404af950();
    }
}

void ILobbyObject::CreateNameText(const wchar_t* text, unsigned int kind, int arg) {
    if (!m_name_text) {
        const int id = m_id;
        m_name_text = CLobbyObjNameView::GetInstance()->sub_140404860(id, arg);
    } else {
        CLobbyObjNameView::GetInstance()->sub_140404a30(m_name_text, arg);
    }
    if (m_name_text) {
        std::wstring marked = GetMarkedText(text);
        m_name_text->ConfigureTextSlot(kind, marked.c_str(), 1, 1, 0, 0, 0);
        ShowNameText();
    }
}

int* ILobbyObject::GetMapId() { return &m_map_id; }

float* ILobbyObject::GetUnk25c() { return &m_unk25c; }

void* ILobbyObject::GetUnk310() { return m_unk310; }

int* ILobbyObject::GetUnk2fc() { return &m_unk2fc; }

int ILobbyObject::GetNotifyId() { return m_notify_id; }

int* ILobbyObject::GetUnk34c() { return &m_unk34c; }

int* ILobbyObject::GetUnk2f8() { return &m_unk2f8; }

Eva::EmVector* ILobbyObject::GetVelocity() { return &m_velocity; }

Common::Message::TextDraw* ILobbyObject::GetModel() { return m_name_text; }

Eva::EmVector* ILobbyObject::GetPosition() { return &m_position; }

wchar_t* ILobbyObject::GetText(int second) {
    if (second) {
        return m_second_text;
    }
    return m_text;
}

std::wstring ILobbyObject::GetNameText() { return m_text; }

float ILobbyObject::GetAngle() { return m_angle; }

int ILobbyObject::Create(const void* param) {
    m_id = CLobbyObjectManager::GetInstance()->sub_140497950(this);
    m_unk014 = 1;
    return m_id;
}

int ILobbyObject::TestFlags(const unsigned int& flags) { return (m_flags & flags) > 0; }

int ILobbyObject::vf01() { return m_unk014 != 0; }

int* ILobbyObject::GetUnk300() { return &m_unk300; }

namespace {

inline Eva::EmVector Add(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_add_ps(a.v, b.v);
    return a;
}

inline Eva::EmVector Scale(float scale, const Eva::EmVector& a) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(scale), a.v);
    return r;
}

inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }

inline float LengthOf(const Eva::EmVector& v) {
    const float x = v.x;
    const float y = v.y;
    const float z = v.z;
    return sqrtf(y * y + x * x + z * z);
}

}  // namespace

int ILobbyObject::IsInView(const Eva::EmVector& position, const Eva::EmVector& direction) {
    CConfig* config = CConfig::GetInstance();
    Eva::EmVector way;
    way.v = _mm_sub_ps(m_position.v, position.v);
    const float length = LengthOf(way);
    if (length < 3.0f) {
        return 1;
    }
    int result = 0;
    if (length < config->m_view_distance) {
        Eva::EmVector front = way;
        if (length != 0.0f) {
            front.v = _mm_mul_ps(front.v, _mm_set1_ps(1.0f / length));
        }
        if (Dot(front, direction) >= config->m_view_cosine) {
            result = 1;
        }
    }
    return result;
}

int* ILobbyObject::GetUnk304() { return &m_unk304; }

void ILobbyObject::ClearFlags(const unsigned int& flags) { m_flags &= ~flags; }

void ILobbyObject::SetFlags(const unsigned int& flags) { m_flags |= flags; }

void ILobbyObject::vf05() {
    Common::GetFrameDelta();
    vf14();
}

void ILobbyObject::ReleaseNotify() {
    if (m_notify_id >= 0) {
        CIconNotifyEvent::GetInstance()->sub_140407fa0(m_notify_id, 1);
        m_notify_id = -1;
    }
}

void ILobbyObject::ReleaseModel() {
    if (m_name_text) {
        CLobbyObjNameView::GetInstance()->sub_1404047c0(m_name_text);
        m_name_text = nullptr;
    }
}

void ILobbyObject::ResetVelocity() { m_velocity.Set(0.0f, 0.0f, 0.0f, 1.0f); }

void ILobbyObject::UpdateNameText() {
    if (m_name_text) {
        m_name_text->SetHtmlText(GetMarkedText(GetNameText().c_str()).c_str());
    }
}

void ILobbyObject::SetUnk2f0(const int& value) { m_unk2f0 = value; }

void ILobbyObject::SetUnk2ec(const int& value) { m_unk2ec = value; }

void ILobbyObject::SetUnk25c(float value) { m_unk25c = value; }

void ILobbyObject::SetUnk258(float value) { m_unk258 = value; }

void ILobbyObject::SetUnk2f4(const int& value) { m_unk2f4 = value; }

void ILobbyObject::SetName(const std::string& name) { m_name = name; }

void ILobbyObject::SetUnk2fc(const int& value) { m_unk2fc = value; }

void ILobbyObject::SetUnk34c(int value) { m_unk34c = value; }

void ILobbyObject::SetUnk300(const int& value) { m_unk300 = value; }

void ILobbyObject::SetUnk2f8(const int& value) { m_unk2f8 = value; }

void ILobbyObject::SetUnk250(const float& value) { m_unk250 = value; }

void ILobbyObject::SetVelocity(const Eva::EmVector& velocity) { m_velocity.v = velocity.v; }

void ILobbyObject::SetUnk304(const int& value) { m_unk304 = value; }

void ILobbyObject::SetPosition(const Eva::EmVector& position) { m_position.v = position.v; }

void ILobbyObject::SetUnk260(int value) { m_unk260 = value; }

void ILobbyObject::SetMark(unsigned char mark, int update) {
    unsigned int flag = 0;
    if (mark <= 20) {
        flag = 0x1000 << (mark - 1);
    }
    m_flags &= 0xfff;
    if (flag) {
        m_flags |= flag;
    }
    if (update) {
        UpdateNameText();
    }
}

void ILobbyObject::SetText(const wchar_t* text, int second) {
    sub_1402ab5d0(second ? m_second_text : m_text, 0x80, L"%ls", text);
}

void ILobbyObject::SetAngle(float angle, int now) {
    if (angle < 0.0f) {
        angle += 6.28318548f;
    }
    m_target_angle = angle;
    if (now) {
        m_angle = angle;
    }
}

void ILobbyObject::Update() {
    m_old_position = m_position;
    const float dt = Common::GetFrameDelta();
    if (m_physics_id != -1 && m_physics.sub_1404afa50()) {
        m_physics.sub_1404afa80(dt, &m_velocity);
        m_physics.sub_14001f580();
        Eva::EmVector position;
        m_physics.sub_1404afa00(&position);
        if (m_unk018 == 1) {
            Eva::EmVector start;
            start.x = position.x;
            start.y = position.y + 1.0f;
            start.z = position.z;
            start.w = position.w;
            Eva::EmVector end;
            end.x = position.x;
            end.y = position.y - 1.0f;
            end.z = position.z;
            end.w = position.w;
            CMapAdaptor::GetInstance()->CastRay(&start, &end, 0x1e, &position, nullptr, nullptr);
        }
        m_position.v = position.v;
    } else {
        m_position.v = Add(m_position, Scale(dt, m_velocity)).v;
    }
    UpdateAngle(dt);
    m_unk2ec = 1;
}

std::wstring ILobbyObject::GetMarkedText(const wchar_t* text) {
    std::wstring result = L"";
    if (TestFlags(1)) {
        result += sub_1402e48b0(0, sub_1402e42b0(0), 0, 1.0f, 0, -1);
    } else if (TestFlags(2)) {
        result += sub_1402e48b0(1, sub_1402e42b0(1), 0, 1.0f, 0, -1);
    } else if (TestFlags(4)) {
        result += sub_1402e48b0(0x77, sub_1402e42b0(0x77), 0, 1.0f, 0, -1);
    } else if (TestFlags(8)) {
        result += sub_1402e48b0(0x78, sub_1402e42b0(0x78), 0, 1.0f, 0, -1);
    } else if (TestFlags(0x10)) {
        result += sub_1402e48b0(0x70, 0x36, 0, 1.0f, 0, -1);
    } else if (TestFlags(0x20)) {
        result += sub_1402e48b0(0x71, 0x36, 0, 1.0f, 0, -1);
    } else if (TestFlags(0x40)) {
        result += sub_1402e48b0(0x3c, 0x24, 0, 1.0f, 0, -1);
    } else if (TestFlags(0x80)) {
        result += sub_1402e48b0(0x76, 0x24, 0, 1.0f, 0, -1);
    }
    const unsigned char mark = GetMark();
    if (mark >= 1 && mark <= 12) {
        result += sub_1402e48b0(mark + 0x7b, sub_1402e42b0(mark + 0x7b), 0, 1.0f, 0, -1);
    }
    result += text;
    return result;
}

int ILobbyObject::IsOnCurrentMap() {
    if (!CSingleton<CMap>::HasInstance()) {
        return 0;
    }
    return CMapAdaptor::GetInstance()->sub_1403b2b70() == m_map_id;
}

void ILobbyObject::UpdateAngle(float dt) {
    float step = 6.28318548f;
    if (m_turn_time > 0.0f) {
        step = 6.28318548f / m_turn_time * dt;
    }
    m_angle = sub_1404474e0(m_angle, m_target_angle, step);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
