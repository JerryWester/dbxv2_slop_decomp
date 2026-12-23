#include "Game/Lobby/CLobbyStatueManager.h"

#include "DynToon/DynToonUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/Scene.h"
#include "Game/Lobby/CControlAdaptor.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Vfx/Manager.h"
#include "XG/DateTime.h"

int sub_1402dca90(const char* path);  // 0x1402dca90 nonzero when the file exists

namespace XG {
namespace Game {
namespace Lobby {

extern const char* dat_1414b94d0[4];  // "TOP_PLAYER", "SUPERIOR_PLAYER_01" to "SUPERIOR_PLAYER_03"
extern const char* dat_1414b94f0;     // "EFCT_abt_01_02"
extern const char* dat_1414b94f8;     // "data/stage/PLBY/TOON_Au_stt.emb"
extern const char* dat_1414b9500;     // "data/stage/PLBY/PLBY_stt.gsp"
extern unsigned char dat_1414b9514;   // set by Restart
extern int dat_14158b834;             // the phase
extern DateTime dat_14158b838;        // when the manager was started

// The three maps that have statues.
static inline int IsStatueMap() {
    if (CMapAdaptor::HasInstance() && CControlAdaptor::HasInstance()) {
        switch (CMapAdaptor::GetInstance()->sub_1403b2b70()) {
        case 13:
        case 14:
        case 15:
            return 1;
        }
    }
    return 0;
}

CLobbyStatueManager::CLobbyStatueManager()
    : m_places5a0(), m_toonFile6a0(1), m_toon6c0(nullptr), m_hasParamFile6c8(sub_1402dca90(dat_1414b9500)),
      m_paramFile6d0(1), m_unk6f0(1), m_params700(), m_unk730(600), m_unk734(0) {
    for (int i = 0; i < 4; ++i) {
        m_places5a0[i] = LobbyStatuePlace();
        m_effects600[i] = 0;
    }
    m_scale598[0] = 0.0f;
    m_scale598[1] = 0.0f;
    for (int i = 0; i < 18; ++i) {
        m_entries610[i].m_entry = nullptr;
    }
}

void CLobbyStatueManager::ReleaseEntries() {
    for (int i = 0; i < sizeof(m_entries610) / sizeof(m_entries610[0]); ++i) {
        if (m_entries610[i].m_entry != nullptr) {
            delete m_entries610[i].m_entry;
        }
        m_entries610[i].m_entry = nullptr;
    }
}

void CLobbyStatueManager::vf03() {
    Battle::ClearCharacterFiles(&m_toonFile6a0);
    if (m_toon6c0 != nullptr) {
        DynToon::DynToonUtil::ReleasePropertyBundle(m_toon6c0);
        m_toon6c0 = nullptr;
    }
    // GUESS: written out here; a call of ReleaseEntries expands to another loop.
    for (unsigned int i = 0; i < 18; ++i) {
        if (m_entries610[i].m_entry != nullptr) {
            delete m_entries610[i].m_entry;
        }
        m_entries610[i].m_entry = nullptr;
    }
    Clear();
    ILobbyCharaManager::vf03();
}

const char* CLobbyStatueManager::GetPlaceName(int index) {
    const char* name = nullptr;
    if (index >= 0 && index <= 3) {
        name = dat_1414b94d0[index];
    } else if (index == -1) {
        name = dat_1414b94f0;
    }
    return name;
}

void CLobbyStatueManager::Initialize(unsigned int capacity) {
    ILobbyCharaManager::Initialize(capacity);
    m_params700.m_scale00[0] = 5.0f;
    m_params700.m_scale00[1] = 3.0f;
    for (int i = 0; i < 4; ++i) {
        (&m_params700.m_unk10.x)[i] = 0.0f;
    }
    for (int i = 0; i < 2; ++i) {
        m_scale598[i] = m_params700.m_scale00[i];
    }
    {
        Common::CharaSubBufferDrawParam param;
        Common::Scene::GetInstancePtr()->SetCharaSubBufferDrawType(param, static_cast<Common::Scene::CharaSubBufferDrawType>(6));
    }
    for (int i = 0; i < 18; ++i) {
        m_entries610[i].m_entry = nullptr;
    }
    {
        _FILETIME now;
        GetTickTimeUTC(now);
        ConvertDateTime(now, dat_14158b838);
    }
    SetProc(&CLobbyStatueManager::ProcWaitForMap);
}

void CLobbyStatueManager::ReleaseStatue(int index) {
    ILobbyChara* chara = m_places5a0[index].m_chara00;
    if (chara == nullptr) {
        m_places5a0[index].m_id08 = -1;
    } else {
        ILobbyCharaManager::Remove(m_places5a0[index].m_id08);
        delete chara;
        m_places5a0[index] = LobbyStatuePlace();
        m_effects600[index] = 0;
    }
}

void CLobbyStatueManager::Clear() {
    for (int i = 0; i < 4; ++i) {
        ReleaseStatue(i);
    }
}

void CLobbyStatueManager::Restart() {
    _FILETIME now;
    GetTickTimeUTC(now);
    ConvertDateTime(now, dat_14158b838);
    for (int i = 0; i < 4; ++i) {
        m_places5a0[i].m_state10 = i == 1 ? 5 : 6;
        m_effects600[i] = 0;
    }
    dat_1414b9514 = 1;
    dat_14158b834 = 0;
}

void CLobbyStatueManager::RemoveFinished() {
    CProc<CLobbyStatueManager>::sub_1404115d0();
    sub_1404b2f80();
    ILobbyCharaManager::RemoveFinished();
}

int CLobbyStatueManager::GetNextPhase() {
    if (dat_14158b834 >= 1 && dat_14158b834 <= 3) {
        return dat_14158b834 % 3 + 1;
    }
    return 1;
}

void CLobbyStatueManager::ProcReleaseFiles() {
    Battle::ClearCharacterFiles(&m_toonFile6a0);
    Battle::ClearCharacterFiles(&m_paramFile6d0);
    DynToon::DynToonUtil::ReleasePropertyBundle(m_toon6c0);
    m_toon6c0 = nullptr;
    SetProc(&CLobbyStatueManager::ProcWaitForMap);
}

void CLobbyStatueManager::ProcWaitForLeaving() {
    if (!IsStatueMap()) {
        SetProc(&CLobbyStatueManager::ProcReleaseFiles);
    }
}

void CLobbyStatueManager::ProcRequestFiles() {
    Battle::SetCharacterFile(&m_toonFile6a0, 0, dat_1414b94f8, 1, 0x80);
    Battle::RequestCharacterFiles(&m_toonFile6a0);
    if (m_hasParamFile6c8 != 0) {
        Battle::SetCharacterFile(&m_paramFile6d0, 0, dat_1414b9500, 1, 0x80);
        Battle::RequestCharacterFiles(&m_paramFile6d0);
    }
    SetProc(&CLobbyStatueManager::ProcLoadToon);
}

void CLobbyStatueManager::ProcLoadParams() {
    if (m_hasParamFile6c8 == 0) {
        SetProc(&CLobbyStatueManager::ProcWaitForLeaving);
        return;
    }
    if (Battle::AreCharacterFilesReady(&m_paramFile6d0)) {
        if (Battle::GetLoadedCharacterFileSize(&m_paramFile6d0, 0) == 0x20) {
            const LobbyStatueParams* params = static_cast<const LobbyStatueParams*>(Battle::GetLoadedCharacterFile(&m_paramFile6d0, 0));
            m_params700.m_scale00[0] = params->m_scale00[0];
            m_params700.m_scale00[1] = params->m_scale00[1];
            m_params700.m_unk10 = params->m_unk10;
        } else if (Battle::GetLoadedCharacterFileSize(&m_paramFile6d0, 0) == 0x30) {
            const LobbyStatueParams* params = static_cast<const LobbyStatueParams*>(Battle::GetLoadedCharacterFile(&m_paramFile6d0, 0));
            m_params700.m_scale00[0] = params->m_scale00[0];
            m_params700.m_scale00[1] = params->m_scale00[1];
            m_params700.m_unk10 = params->m_unk10;
            m_params700.m_unk20 = params->m_unk20;
        }
        Battle::ResetCharacterFile(&m_paramFile6d0, 0);
        Battle::SetCharacterFile(&m_paramFile6d0, 0, nullptr, 0, 0x80);
        m_unk6f0 = 1;
        for (int i = 0; i < 4; ++i) {
            if (i < 2) {
                m_scale598[i] = m_params700.m_scale00[i];
            }
            m_places5a0[i].m_changed0c = 1;
        }
        SetProc(&CLobbyStatueManager::ProcWaitForLeaving);
    }
}

void CLobbyStatueManager::ProcLoadToon() {
    if (Battle::AreCharacterFilesReady(&m_toonFile6a0)) {
        if (m_toon6c0 != nullptr) {
            DynToon::DynToonUtil::ReleasePropertyBundle(m_toon6c0);
        }
        m_toon6c0 = DynToon::DynToonUtil::CreateDynTRUCFromEmb(Battle::GetLoadedCharacterFile(&m_toonFile6a0, 0), 0, 0);
        Battle::ResetCharacterFile(&m_toonFile6a0, 0);
        Battle::SetCharacterFile(&m_toonFile6a0, 0, nullptr, 0, 0x80);
        SetProc(&CLobbyStatueManager::ProcLoadParams);
    }
}

void CLobbyStatueManager::ProcWaitForMap() {
    if (IsStatueMap()) {
        SetProc(&CLobbyStatueManager::ProcRequestFiles);
    }
}

void CLobbyStatueManager::ShowEffect(int show, int index) {
    if (index < 0 || index > 3) return;
    if (!IsStatueMap()) return;
    if (m_effects600[index] != 1 && m_effects600[index] != 3) return;
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    const int kind = m_effects600[index];
    if (m_places5a0[index].m_chara00 == nullptr) return;
    Vfx::Manager* vfx = Vfx::Manager::GetInstancePtr();
    if (show != 0) {
        if (map->sub_1403b37d0() == 0) return;
        MobVfxParam param;
        param.m_effectId00 = kind == 1 ? 10 : 11;
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(m_places5a0[index].m_chara00->m_vfxOwner5c8);
        float angle = 0.0f;
        if (map->sub_1403b3140(map->sub_1403b2b70(), dat_1414b94d0[index], &param.m_pos10, &angle, 1) != 0) {
            vfx->Play(&param, 0xb, -1, 0, -1, -1);
        }
    } else {
        vfx->Func963930(reinterpret_cast<Vfx::IVfxOwner*>(m_places5a0[index].m_chara00->m_vfxOwner5c8), 0xffffffff, -1);
        m_effects600[index] = 0;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
