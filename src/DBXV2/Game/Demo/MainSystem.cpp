#include "Game/Demo/MainSystem.h"
#include "Game/Common/Scene.h"

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {

extern void* g_1415681c0;  // the system of the battle; there is one while a battle runs
int sub_1403c2b90();       // GUESS: whether the player is in the lobby

namespace Demo {

MainSystem::MainSystem()
    : m_active08(0), m_isPlaying0c(0), m_place10(0), m_player18(nullptr), m_state20(STATE_NONE), m_unk24(0),
      m_unk28(nullptr) {
}

void MainSystem::CreatePlayer(const PlayParam& param) {
    if (m_player18) {
        delete m_player18;
        m_player18 = nullptr;
    }
    if (m_active08) m_player18 = new (nullptr, -1, nullptr) Player(param);
}

void MainSystem::End() { m_state20 = STATE_END; }

void MainSystem::Update() {
    switch (m_state20) {
    case STATE_REQUEST_FILE:
        if (m_player18 && m_player18->RequestFile()) m_state20 = STATE_LOAD;
        break;
    case STATE_LOAD:
        if (m_player18 && m_player18->sub_14037d890()) m_state20 = STATE_WAIT_LOADED;
        break;
    case STATE_WAIT_LOADED:
        if (m_player18 && m_player18->sub_14037d710()) m_state20 = STATE_READY;
        break;
    case STATE_PLAY:
        if (!sub_140379600()) m_state20 = STATE_END;
        break;
    case STATE_END:
        if (m_player18) m_player18->Stop();
        m_isPlaying0c = 0;
        m_state20 = STATE_READY;
        break;
    }
}

void MainSystem::Finalize() {
    if (m_active08 == 0) return;
    if (m_player18) {
        delete m_player18;
        m_player18 = nullptr;
    }
    m_isPlaying0c = 0;
    m_place10 = 0;
    m_active08 = 0;
    m_state20 = STATE_NONE;
    m_unk24 = 0;
    m_unk28 = nullptr;
}

int MainSystem::GetPlace() const {
    if (m_place10) return PLACE_GIVEN;
    if (g_1415681c0) return PLACE_BATTLE;
    return sub_1403c2b90() ? PLACE_LOBBY : PLACE_OTHER;
}

void MainSystem::Initialize(int place) {
    if (m_active08) return;
    m_place10 = place;
    if (place == 0 && g_1415681c0 == nullptr && !sub_1403c2b90()) {
        Common::Scene::GetInstancePtr()->Initialize();
    }
    m_active08 = 1;
    m_isPlaying0c = 0;
    m_state20 = STATE_NONE;
}

int MainSystem::IsFinished() const { return m_isPlaying0c == 0; }

int MainSystem::IsReady() const {
    if (m_player18 == nullptr) return 1;
    if (!Common::Scene::GetInstancePtr()->IsInitCompleted()) return 0;
    return m_state20 == STATE_READY;
}

int MainSystem::IsPaused() const { return m_player18 ? m_player18->IsPaused() : 0; }

void MainSystem::SetPaused(int paused) {
    if (m_player18) m_player18->SetPaused(paused);
}

void MainSystem::Start() {
    if (m_player18 && m_player18->IsStopped()) m_player18->Start();
    m_state20 = STATE_PLAY;
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
