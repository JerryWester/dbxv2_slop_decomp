#include "XG/Heap.h"
#include "Job/Functor.h"
#include "Game/Lobby/ILobbyNpc.h"

#include "Game/Common/JobManager.h"
#include "Game/Lobby/CLobbyScriptDataManager.h"

namespace XG {
namespace Job {

// 0x1404a8d10
template HandlePrefix* Helper::RegisterJob<Game::Lobby::CLobbyNpc>(
    QueuePrefix* queue, Game::Lobby::CLobbyNpc* receiver,
    void (Game::Lobby::CLobbyNpc::*callback)(HandlePrefix*), void* owner);

}  // namespace Job

namespace Game {
namespace Lobby {

ILobbyNpc::ILobbyNpc() {
    m_scriptStatebe0 = 6;
    m_unkbe4 = 10;
    m_loaderbe8 = nullptr;
    m_scriptbf0 = nullptr;
    m_scriptIdbf8 = -1;
    m_unkc00.clear();
}

ILobbyNpc::~ILobbyNpc() {
    if (m_scriptbf0) {
        delete m_scriptbf0;
        m_scriptbf0 = nullptr;
    }
    if (m_loaderbe8) {
        delete m_loaderbe8;
        m_loaderbe8 = nullptr;
    }
    ILobbyChara::vf19();
}

void ILobbyNpc::vf02() {
    if (m_scriptbf0) {
        delete m_scriptbf0;
        m_scriptbf0 = nullptr;
    }
    if (m_loaderbe8) {
        delete m_loaderbe8;
        m_loaderbe8 = nullptr;
    }
    ILobbyChara::vf19();
}

int ILobbyNpc::sub_1404a90c0() const { return m_unkbe4; }

int ILobbyNpc::GetScriptState() const { return m_scriptStatebe0; }

const std::string& ILobbyNpc::sub_1404a90f0() const { return m_unkc20; }

const std::string& ILobbyNpc::sub_1404a9100() const { return m_unkc00; }

void ILobbyNpc::LoadScript(int id) {
    m_scriptIdbf8 = id;
    const void* script = CLobbyScriptDataManager::GetInstance()->sub_14042d170(id);
    const void* unk08 = CLobbyScriptDataManager::GetInstance()->sub_14041a4f0();
    m_loaderbe8 = XG_NEW CLobbyScriptFileLoader(script, unk08);
    if (m_scriptbf0) {
        delete m_scriptbf0;
        m_scriptbf0 = nullptr;
    }
    m_scriptStatebe0 = 0;
}

int ILobbyNpc::HasScript() const { return m_scriptbf0 != nullptr; }

void ILobbyNpc::StopAi() {
    m_follow608->Reset(CharaAi::MODE_STOP);
    m_unkbe4 = 0;
    m_follow608->SetSpeedFactor(1.0f);
}

void ILobbyNpc::SetScriptState(int state) { m_scriptStatebe0 = state; }

void ILobbyNpc::sub_1404a97a0(const std::string& value) { m_unkc20 = value; }

void ILobbyNpc::sub_1404a97d0(const std::string& value) { m_unkc00 = value; }

CLobbyNpc::CLobbyNpc() : m_unkc60(-1) {}

const int& CLobbyNpc::sub_1404a90e0() const { return m_unkc60; }

namespace {
inline Job::QueuePrefix* GetSection(int section) {
    return reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(section));
}
}  // namespace

void CLobbyNpc::Create(int mapId, const int& id, const int& isCurrentMap, int arg4, int arg5, int arg6) {
    LobbyCharaCreateParam param;
    param.m_kind00 = 2;
    param.m_mapId0c = mapId;
    param.m_isCurrentMap10 = isCurrentMap;
    param.m_unk14 = 1;
    param.m_unk18 = arg6;
    param.m_id04 = id;
    m_unk3ac = arg4;
    m_unkc60 = arg5;
    ILobbyChara::vf18(param);
    if (param.m_unk18 != -1) {
        sub_1404873d0();
    }
    RegisterJob(GetSection(7), this, &CLobbyNpc::UpdateJob, this);
    RegisterJob(GetSection(9), this, &CLobbyNpc::sub_140489960, this);
    RegisterJob(GetSection(11), this, &CLobbyNpc::sub_140489910, this);
    RegisterJob(GetSection(12), this, &CLobbyNpc::sub_140489850, this);
    if (m_follow608 != nullptr) {
        RegisterJob(GetSection(2), this, &CLobbyNpc::sub_140489690, this);
    }
}

int CLobbyNpc::sub_1404a9420() const { return m_unkc60 != -1; }

void CLobbyNpc::sub_1404a9780(const Eva::EmVector& value) { m_unkc50 = value; }

void CLobbyNpc::sub_1404a9790(const Eva::EmVector& value) { m_unkc40 = value; }

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
