#include "Game/Lobby/CLobbyHologramChara.h"

#include <string>

#include "Eva/Skeleton.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {

// 0x1404a7110. In the game a pointer to a member of this class has 16 bytes,
// because Job::Helper is a second base (+0x360); ILobbyChara.h does not show
// that base yet, so here the pointer has 8 bytes and the body differs.
template HandlePrefix* Helper::RegisterJob<Game::Lobby::CLobbyHologramChara>(
    QueuePrefix* queue, Game::Lobby::CLobbyHologramChara* receiver,
    void (Game::Lobby::CLobbyHologramChara::*callback)(HandlePrefix*), void* owner);

}  // namespace Job

namespace Game {
namespace Lobby {

// XG::Game::Lobby::LobbyPhotoArt.
class LobbyPhotoArt : public CSingleton<LobbyPhotoArt> {
public:
    LobbyPhotoArt();       // 0x14040d0a0
    int sub_1402b53c0();   // 0x1402b53c0 (folded) +0x20 GUESS: whether the menu is open

    unsigned char m_pad08[0x180];
};
static_assert(sizeof(LobbyPhotoArt) == 0x188, "LobbyPhotoArt size");

// The slots of Common::IChara whose arguments its header does not give.
struct CharaModelSlots {
    void* m_unk000[56];
    int (*vf56)(Common::IChara* model);
    void* m_unk1c8[76];
    void (*vf133)(Common::IChara* model, int arg1, const int* arg2);
    void* m_unk430[17];
    void (*vf151)(Common::IChara* model, const char* node, const Eva::EmVector* scale);
};
static inline const CharaModelSlots* GetSlots(Common::IChara* model) {
    return *reinterpret_cast<const CharaModelSlots**>(model);
}

// The motions a hologram can stand in.
extern const int dat_1410a0a50[3];

CLobbyHologramChara::CLobbyHologramChara()
    : m_flagsbe0(0), m_scalebe4(1.0f), m_unkbe8(1.0f), m_unkbec() {}

void CLobbyHologramChara::vf35(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0) {
        model->vf09(context);
    }
}

void CLobbyHologramChara::vf20() {
    sub_14048f1f0();
    if (m_unk5a8 != nullptr) {
        int index = static_cast<int>(m_random3e0.GetInt() % (sizeof(dat_1410a0a50) / sizeof(dat_1410a0a50[0])));
        int motion = dat_1410a0a50[index];
        if ((m_flagsbe0 & 8) != 0) motion = 500;
        PlayAction(motion, 1, 0);
        m_action630.sub_1404914e0();
        sub_140487330(LOBBY_STATE_SCRIPT);
    }
    m_unkbe8 = 1.0f;
    LobbyCharaBounds* bounds = sub_1404aaa80();
    float scale = m_scalebe4;
    bounds->m_center = Eva::EmMathConst::vW;
    bounds->m_center.y += *sub_1404aaa70() * 0.5f * scale;
    bounds->m_center.w = *sub_140458c50() * scale;
    bounds->m_min = bounds->m_center;
    bounds->m_min.x -= *sub_140458c50() * scale;
    bounds->m_min.y -= *sub_1404aaa70() * 0.5f * scale;
    bounds->m_min.z -= *sub_140458c50() * scale;
    bounds->m_max = bounds->m_center;
    bounds->m_max.x += *sub_140458c50() * scale;
    bounds->m_max.y += *sub_1404aaa70() * 0.5f * scale;
    bounds->m_max.z += *sub_140458c50() * scale;
    m_flagsbe0 &= ~0x15u;
}

void CLobbyHologramChara::sub_1404a79a0() {
    if (m_unk5a8 != nullptr) {
        m_unk5a8->vf01(0.0f, 0);
    }
}

void CLobbyHologramChara::UpdateJob(Job::HandlePrefix* job) {
    if (sub_14001f590() == 0) {
        LobbyPhotoArt* art = LobbyPhotoArt::GetInstance();
        if (art != nullptr && art->sub_1402b53c0() != 0) {
            return;
        }
        CLobbyHologramChara* chara = static_cast<CLobbyHologramChara*>(job->GetTarget());
        if (chara != nullptr) {
            chara->Update();
        }
    }
}

void CLobbyHologramChara::Update() {
    float elapsed = sub_14004b940();
    sub_14048fbd0(elapsed);
    sub_14048fbb0(elapsed);
    sub_1404908b0();
    sub_14048fbf0();
    Common::IChara* model = m_unk5a8;
    if (model != nullptr) {
        if (m_scalebe4 > 0.0f && (m_flagsbe0 & 4) == 0) {
            m_flagsbe0 |= 4;
            Eva::Skeleton* skeleton = model->vf166();
            if (skeleton != nullptr) {
                std::string name("B_C_Base");
                int node = skeleton->FindNodeIndex(name.c_str());
                Eva::EmVector scale;
                model->vf70(scale, node);
                float old = m_unkbe8;
                m_unkbe8 = m_scalebe4;
                scale.v = _mm_div_ps(scale.v, _mm_set1_ps(old));
                scale.v = _mm_mul_ps(scale.v, _mm_set1_ps(m_unkbe8));
                GetSlots(model)->vf151(model, name.c_str(), &scale);
            }
        }
        if ((m_flagsbe0 & 1) == 0) {
            m_flagsbe0 |= 1;
            int value = 15;
            GetSlots(m_unk5a8)->vf133(m_unk5a8, 2, &value);
        }
        if ((m_flagsbe0 & 0x20) == 0) {
            Common::IChara* shown = m_unk5a8;
            if (GetSlots(shown)->vf56(shown) != 0) {
                shown->vf149();
                shown->vf54(0x19, 0);
                m_flagsbe0 |= 0x20;
            }
        }
        if ((m_flagsbe0 & 0x10) == 0) {
            m_flagsbe0 |= 0x10;
            ILobbyChara::vf30(0.0f);
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
