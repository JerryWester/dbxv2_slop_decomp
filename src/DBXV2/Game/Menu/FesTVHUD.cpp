#include "XG/Heap.h"
#include "Game/Menu/FesTVHUD.h"
#include "Game/Lobby/CControlAdaptor.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Menu/ButtonGuide.h"
#include "XG/Singleton.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Lobby {

// Only what this file uses. GUESS: method and member names.
class FesTVManager : public Singleton<FesTVManager> {
public:
    // Whether the current map (13 to 15) has the screen; it uses no member.
    int IsScreenMap();  // 0x1403ee750
};

class CControl : public CSingleton<CControl> {
public:
    CControl();  // 0x1403d1a40

    unsigned char m_pad008[0x168];
    int m_unk170;  // +0x170
    unsigned char m_pad174[0x710 - 0x174];
};
static_assert(sizeof(CControl) == 0x710, "allocation size");

class CLobbyPlayer : public ILobbyChara, public CSingleton<CLobbyPlayer> {
public:
    int sub_1404b0930() const;  // meaning open
};
CLobbyPlayer* sub_1402f9d10();  // CSingleton<CLobbyPlayer>::GetInstance out of line

}  // namespace Lobby

namespace Menu {
namespace {

float g_zoom_distance = 30.0f;
const int kGuideZoom = 206;

}  // namespace

FesTVHUD::FesTVHUD() : m_guide8(nullptr) {
    m_guide8 = XG_NEW ButtonGuide();
    m_guide8->SetGuide(0, 0, 0);
}

FesTVHUD::~FesTVHUD() {
    if (m_guide8 != nullptr) {
        delete m_guide8;
        m_guide8 = nullptr;
    }
}

void FesTVHUD::Update(float elapsed) {
    if (m_guide8 != nullptr) {
        m_guide8->SetGuide(CanZoom() ? kGuideZoom : 0, 0, 0);
        m_guide8->vf09(elapsed);
    }
}

void FesTVHUD::Draw(Eva::EmDrawContext* context) {
    if (m_guide8 != nullptr) {
        m_guide8->vf11(context);
    }
}

int FesTVHUD::CanZoom() {
    if (!Lobby::FesTVManager::GetInstancePtr()->IsScreenMap()) {
        return 0;
    }
    Lobby::CMapAdaptor* map = Lobby::CMapAdaptor::GetInstance();
    int map_id = map->sub_1403b2b70();
    if (map->sub_1403b2c30() == nullptr) {
        return 0;
    }
    Eva::EmVector place;
    memset(&place, 0, sizeof(place));
    float angle = 0.0f;
    map->GetPlace(map_id, "POINT_ZOOM", &place, &angle, 1);
    if (!Lobby::CLobbyPlayer::HasInstance()) {
        return 0;
    }
    const Eva::EmVector position = Lobby::CLobbyPlayer::GetInstance()->m_position7f0;
    const float z = position.z - place.z;
    const float x = position.x - place.x;
    if (x * x + z * z > g_zoom_distance * g_zoom_distance) {
        return 0;
    }
    return Lobby::CControlAdaptor::GetInstance()->sub_1403b0f70() == 2 &&
           Lobby::CControl::GetInstance()->m_unk170 == 0 &&
           Lobby::sub_1402f9d10()->sub_1404b0930() == 1;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
