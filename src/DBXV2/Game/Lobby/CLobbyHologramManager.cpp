#include "Game/Lobby/CLobbyHologramManager.h"

#include <string>

#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Lobby/CControlAdaptor.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {
namespace Lobby {

extern const char* dat_1414b9430;     // "./data/stage/LBY/"
extern const char* dat_1414b9438;     // "LBY.chp"
extern const char* dat_1414b9450[8];  // "name_9950" to "name_9957"

LobbyChpFile::~LobbyChpFile() {
    Common::ReleaseFile(m_file);
    m_file = nullptr;
}

void LobbyChpFile::Load() {
    Common::ReleaseFile(m_file);
    m_file = nullptr;
    std::string path = dat_1414b9430;
    path += dat_1414b9438;
    m_file = Common::RequestFile(path.c_str(), 1, 0x80);
}

LobbyHologramDraw::LobbyHologramDraw() {}

void LobbyHologramDraw::Apply(const LobbyHologramLook& look) {
    Common::CharaSubBufferDrawParam& param = m_paramc0;
    param.unk10.r = look.m_unk20.r;
    param.unk10.g = look.m_unk20.g;
    param.unk10.b = look.m_unk20.b;
    param.unk10.a = look.m_unk20.a;
    param.unk20.x = look.m_unk30.x;
    param.unk20.y = look.m_unk30.y;
    param.unk20.z = look.m_unk30.z;
    param.unk30.r = look.m_unk40.r;
    param.unk30.g = look.m_unk40.g;
    param.unk30.b = look.m_unk40.b;
    param.unk30.a = look.m_unk40.a;
    param.unk40.r = look.m_unk50.r;
    param.unk40.g = look.m_unk50.g;
    param.unk40.b = look.m_unk50.b;
    param.unk40.a = look.m_unk50.a;
    Common::Scene::GetInstancePtr()->SetCharaSubBufferDrawType(param, static_cast<Common::Scene::CharaSubBufferDrawType>(2));
}

CLobbyHologramManager::CLobbyHologramManager()
    : m_file558(nullptr), m_scaleChanged560(0), m_lookChanged564(0), m_look568(0), m_chara6c0(nullptr), m_effect6c8(0) {}

void CLobbyHologramManager::Initialize(unsigned int capacity) {
    ILobbyCharaManager::Initialize(capacity);
    if (m_file558 == nullptr) {
        m_file558 = XG_NEW LobbyChpFile();
        if (m_file558 != nullptr) {
            m_file558->Load();
        }
    }
    ResetLooks();
}

const char* CLobbyHologramManager::GetNameId(int index) {
    if (index >= 0 && index <= 7) {
        return dat_1414b9450[index];
    }
    return nullptr;
}

void CLobbyHologramManager::Remove(unsigned int id) {
    ILobbyChara* chara = GetChara(id);
    ILobbyCharaManager::Remove(id);
    if (m_chara6c0 == chara) {
        ShowEffect(0);
        m_chara6c0 = nullptr;
    }
    if (chara != nullptr) {
        delete chara;
    }
}

void CLobbyHologramManager::RemoveFinished() {
    if (m_scaleChanged560 != 0) {
        const LobbyHologramLook& look = GetLook();
        m_scaleChanged560 = 0;
        const unsigned int count = GetCount();
        for (unsigned int i = 0; i < count; ++i) {
            CLobbyHologramChara* chara = static_cast<CLobbyHologramChara*>(GetChara(GetId(i)));
            chara->m_scalebe4 = look.m_scale00;
            chara->m_flagsbe0 &= ~4u;
            chara->sub_1404a79a0();
        }
    }
    if (m_lookChanged564 != 0) {
        m_lookChanged564 = 0;
        m_draw570.Apply(GetLook());
        Common::Scene::GetInstancePtr()->SetCharaSubBufferDraw(15, m_draw570.m_paramc0);
    }
    switch (m_effect6c8) {
    case 1:
        ShowEffect(1);
        break;
    case 3:
        ShowEffect(0);
        break;
    }
    ILobbyCharaManager::RemoveFinished();
}

void CLobbyHologramManager::ResetLooks() {
    LobbyHologramLook* looks = m_draw570.m_looks00;
    for (unsigned int i = 0; i < 2; ++i) {
        LobbyHologramLook& look = *looks++;
        look.m_scale00 = 5.0f;
        look.m_unk20.r = i == 0 ? 0.4f : 0.87946f;
        look.m_unk20.g = i == 0 ? 1.0f : 0.53125f;
        look.m_unk20.b = i == 0 ? 0.66f : 1.0f;
        look.m_unk20.a = i == 0 ? 0.53571f : 0.55804f;
        look.m_unk30.x = i == 0 ? 0.45f : 0.558f;
        look.m_unk30.y = i == 0 ? 2.5f : 4.107f;
        look.m_unk30.z = i == 0 ? 2.7f : 3.215f;
        look.m_unk40.r = 0.0f;
        look.m_unk40.g = 2.0f;
        look.m_unk40.b = 1.0f;
        look.m_unk40.a = 3.0f;
        look.m_unk50.r = 1.0f;
        look.m_unk50.g = 0.0f;
        look.m_unk50.b = 10.0f;
        look.m_unk50.a = 0.5f;
    }
    m_draw570.Apply(m_draw570.m_looks00[0]);
}

void CLobbyHologramManager::ShowEffect(int show) {
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    if (m_chara6c0 == nullptr) return;
    Vfx::Manager* vfx = Vfx::Manager::GetInstancePtr();
    if (show != 0) {
        if (map->sub_1403b37d0() == 0) return;
        MobVfxParam param;
        float angle = 0.0f;
        param.m_effectId00 = 0x66;
        if (CControlAdaptor::HasInstance() && CControlAdaptor::GetInstance()->sub_1403b14c0() != 0) {
            param.m_effectId00 = 0x67;
        }
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(m_chara6c0->m_vfxOwner5e0);
        if (map->sub_1403b3140(map->sub_1403b2b70(), "Hologram", &param.m_pos10, &angle, 1) != 0) {
            vfx->Play(&param, 0xb, -1, 0, -1, -1);
            m_effect6c8 = 2;
        }
    } else {
        vfx->Func963930(reinterpret_cast<Vfx::IVfxOwner*>(m_chara6c0->m_vfxOwner5e0), 0xffffffff, -1);
        m_effect6c8 = 0;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
