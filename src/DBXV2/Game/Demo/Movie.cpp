#include "XG/Heap.h"

#include <sstream>
#include <string>

#include "Game/Demo/Movie.h"

#include "Game/Demo/FileName.h"
#include "Game/Demo/MainSystem.h"
#include "Game/Demo/Player.h"
#include "Game/Demo/Stage.h"
#include "Game/Movie/MainSystem.h"
#include "Game/Vfx/Manager.h"
#include "render_pass_x64/Game/Common/Scene.h"

namespace std {
extern template string& string::assign(const char*);  // 0x1400bcc50
}  // namespace std

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {
namespace Demo {
namespace {

enum {
    kAllPlayers = -1,
    kNotReady = -3
};

inline Stage* GetStage() {
    Player* player = Player::GetCurrent();
    return player != nullptr ? player->GetStage() : nullptr;
}

}  // namespace

CutMovie::CutMovie()
    : m_isRequested(0), m_isWaiting(0), m_isPlaying(0), m_isPaused(0), m_stageValue(0), m_mode(0), m_smallScene(-1),
      m_player(0) {}

CutMovie::~CutMovie() { Release(); }

void CutMovie::Draw(Eva::EmDrawContext* context) {
    if (m_isRequested && m_isPlaying && m_mode == MODE_FULL_SCREEN) {
        Movie::MainSystem::GetInstancePtr()->Draw(context);
    }
}

int CutMovie::IsLoaded() {
    Movie::MainSystem* movie = Movie::MainSystem::GetInstancePtr();
    if (!m_isRequested) {
        if (m_path.length() > 0) {
            const int state = movie->sub_1402ff920();
            if (state == kNotReady) return 0;
            if (state != 0) {
                m_path.clear();
                return 1;
            }
            movie->sub_1402fffa0(m_path.c_str(), kAllPlayers);
            m_isRequested = 1;
            m_isWaiting = 1;
            return 0;
        }
    } else if (m_isWaiting) {
        if (!movie->sub_1402ffb50(kAllPlayers)) return 0;
    }
    return 1;
}

void CutMovie::Load(const FileHeader* file) {
    if (file == nullptr) return;
    const FileRecord* record = static_cast<const FileRecord*>(file->GetSection30());
    if (record == nullptr) return;
    const char* names = GetName40(record, reinterpret_cast<const char*>(file));
    if (names == nullptr) return;
    {
        std::string text(names);
        std::istringstream stream(text);
        std::string name;
        while (std::getline(stream, name, ' ')) {
            m_names.push_back(name);
        }
    }
    m_path = "movie/";
    m_path += m_names.at(0);
    m_path += ".usm";
    Movie::MainSystem* movie = Movie::MainSystem::GetInstancePtr();
    if (movie->sub_1402ff920() == 0) {
        movie->sub_1402fffa0(m_path.c_str(), kAllPlayers);
        m_isRequested = 1;
        m_isWaiting = 1;
    }
}

void CutMovie::Pause(int pause) {
    Movie::MainSystem::GetInstancePtr()->sub_1402ffe40(pause, kAllPlayers);
    m_isPaused = pause;
}

void CutMovie::Play(int mode) {
    if (!m_isRequested) return;
    if (m_isPlaying) Stop();
    if (m_isWaiting) {
        Movie::MainSystem::GetInstancePtr()->sub_1402ffe80(kAllPlayers);
        m_isPlaying = 1;
        m_isWaiting = 0;
        SetMode(mode);
    }
}

void CutMovie::LoadPlayer(int player, int index) {
    if (index < 0) return;
    if (static_cast<size_t>(index) < m_names.size()) {
        std::string path("movie/", 6);
        path += m_names.at(index);
        path += ".usm";
        Movie::MainSystem* movie = Movie::MainSystem::GetInstancePtr();
        movie->sub_1403001a0(player);
        movie->sub_1402fffa0(path.c_str(), player);
    }
}

void CutMovie::PlayPlayer(int player, int mode) {
    Movie::MainSystem* movie = Movie::MainSystem::GetInstancePtr();
    if (movie->sub_1402ffb50(player)) {
        movie->sub_1402ffe80(player);
        m_player = player;
        m_isPlaying = 1;
        m_isWaiting = 0;
        SetMode(mode);
    }
}

void CutMovie::Release() {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (m_smallScene >= 0) {
        scene->SetSmallSceneType(static_cast<Common::Scene::SmallSceneType>(m_smallScene));
        m_smallScene = -1;
    }
    Movie::MainSystem::GetInstancePtr()->sub_140300140();
    m_isRequested = 0;
    m_isWaiting = 0;
    m_isPlaying = 0;
    m_isPaused = 0;
    m_path.clear();
    m_names.clear();
    m_player = 0;
}

void CutMovie::Stop() {
    if (!m_isRequested) return;
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Movie::MainSystem::GetInstancePtr()->sub_1403001a0(m_player);
    if (m_isPlaying) {
        m_isPlaying = 0;
        if (m_smallScene >= 0) {
            scene->SetSmallSceneType(static_cast<Common::Scene::SmallSceneType>(m_smallScene));
        }
    }
}

void CutMovie::Update(float seconds) {
    if (!m_isRequested) return;
    Movie::MainSystem* movie = Movie::MainSystem::GetInstancePtr();
    if (!m_isPaused) {
        movie->sub_1402ffe40(seconds <= 0.0f, m_player);
        movie->sub_1402ff680();
        movie->sub_140300250();
    }
    if (movie->sub_1402ffc10(m_player) && m_isPlaying) Stop();
}

void CutMovie::SetMode(int mode) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    m_mode = mode;
    if (m_smallScene < 0) m_smallScene = scene->GetSmallSceneType();
    scene->SetSmallSceneType(static_cast<Common::Scene::SmallSceneType>(m_mode != MODE_SMALL ? 0 : 2));
    if (m_mode == MODE_FULL_SCREEN) {
        if (Stage* stage = GetStage()) {
            m_stageValue = stage->sub_1401131a0();
            stage->sub_140385160(0);
        }
        Vfx::Manager::GetInstancePtr()->Func39D0(0x802);
    }
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
