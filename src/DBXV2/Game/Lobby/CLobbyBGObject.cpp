#include "Game/Lobby/CLobbyBGObject.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/JobManager.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Vfx/Manager.h"
#include "Job/Functor.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_140363bf0(void* handle);  // 0x140363bf0 stops and deletes a sound
}
namespace Lobby {

__forceinline void CLobbyBGObject::StopVfx() {
    if (m_vfx >= 0 && m_vfx_owner != nullptr) {
        Vfx::Manager::GetInstancePtr()->Func963930(m_vfx_owner, 0xffffffff, -1);
        if (m_vfx_owner != nullptr) {
            delete m_vfx_owner;
            m_vfx_owner = nullptr;
        }
    }
}

CLobbyBGObject::CLobbyBGObject() {
    sub_14017ab80(-1);
    SetState(1);
    const LobbyFloat4 start = {0.0f, 0.0f, 0.0f, 1.0f};
    m_unk3a0 = start;
    m_unk3b0 = nullptr;
    m_visible = 0;
    m_unk3c0 = nullptr;
    m_vfx = -1;
    m_unk3d0 = nullptr;
    m_vfx_owner = nullptr;
    m_unk3e0 = 0;
    m_sound = nullptr;
    m_muted = 0;
    Release();
}

void CLobbyBGObject::Release() {
    m_name.clear();
    StopVfx();
    if (m_vfx_owner != nullptr) {
        delete m_vfx_owner;
        m_vfx_owner = nullptr;
    }
    m_visible = 0;
    m_unk3c0 = nullptr;
    m_vfx = -1;
    m_unk3d0 = nullptr;
    m_unk3e0 = 0;
    ReleaseModel();
    if (m_sound != nullptr) {
        Menu::sub_140363bf0(m_sound);
        m_sound = nullptr;
    }
}

int CLobbyBGObject::PlayVfx(int id, const Eva::EmVector& position, int unused) {
    if (id < 0) {
        return 0;
    }
    if (m_vfx_owner == nullptr) {
        m_vfx_owner = XG_NEW BgObjVfxOwner(this);
    }
    MobVfxParam param;
    param.m_owner08 = m_vfx_owner;
    param.m_effectId00 = id;
    param.m_pos10 = position;
    Vfx::Manager::GetInstancePtr()->Play(&param, 0xb, -1, 0, -1, -1);
    return 1;
}

BgObjVfxOwner* CLobbyBGObject::GetVfxOwner() {
    return m_vfx_owner;
}

void CLobbyBGObject::Start(const LobbyBGObjectParam* param, const std::string& /*name*/) {
    Create(param);
    sub_140385160(param->m_id);
    m_visible = 1;
    RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(7)), this,
                    &CLobbyBGObject::UpdateJob, this);
}

int CLobbyBGObject::IsVisible() {
    if (m_unk3e0 != 0) {
        return 0;
    }
    if (m_visible == 0) {
        return 0;
    }
    return *GetMapId() == CMapAdaptor::GetInstance()->sub_1403b2b70();
}

int CLobbyBGObject::IsName(const std::string& name) {
    return name == m_name;
}

int CLobbyBGObject::IsLoaded() {
    return GetModel() != nullptr;
}

void CLobbyBGObject::vf05() {
    sub_14004b940();
}

void CLobbyBGObject::StopSound() {
    if (m_sound != nullptr) {
        Menu::sub_140363bf0(m_sound);
        m_sound = nullptr;
    }
}

void CLobbyBGObject::Show() {
    m_visible = 1;
}

void CLobbyBGObject::SetMuted(int muted) {
    if (m_muted != muted) {
        if (m_sound != nullptr) {
            m_sound->ApplyVolume(muted ? 0.0f : 1.0f);
            m_muted = muted;
        }
    }
}

void CLobbyBGObject::SetName(const std::string& name) {
    m_name = name;
}

void CLobbyBGObject::SetUnk3a0(const LobbyFloat4& value) {
    m_unk3a0 = value;
}

void CLobbyBGObject::SetUnk3b0(void* value) {
    m_unk3b0 = value;
}

void CLobbyBGObject::SetVfx(int id, void* arg) {
    m_vfx = id;
    m_unk3d0 = arg;
}

void CLobbyBGObject::Hide() {
    m_visible = 0;
    StopVfx();
}

void CLobbyBGObject::Update() {
    sub_14004b940();
    ILobbyObject::Update();
}

void CLobbyBGObject::UpdateJob(Job::HandlePrefix* job) {
    CLobbyBGObject* const object = static_cast<CLobbyBGObject*>(job->GetTarget());
    if (object == nullptr) {
        return;
    }
    if (m_visible != 0) {
        if (*object->GetMapId() == CMapAdaptor::GetInstance()->sub_1403b2b70()) {
            object->sub_140484a80();
        } else {
            object->StopVfx();
            object->ReleaseModel();
        }
        object->sub_140484030();
        object->sub_14001f580();
    }
    object->SetMuted(m_visible == 0);
}

void BgObjVfxOwner::vf10(Eva::EmVector& out) {
    out = Eva::EmMathConst::vZ;
}

int BgObjVfxOwner::vf14() {
    if (m_object != nullptr) {
        return m_object->sub_1400431a0();
    }
    return -1;
}

int BgObjVfxOwner::IsVisible() {
    return m_object->IsVisible() != 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
