#include "Game/Lobby/CLobbyStatueChara.h"

#include <string>

#include "Eva/Skeleton.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaModelSlots.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/LobbyPhotoArt.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {

// 0x1404b0e10. In the game a pointer to a member of this class has 16 bytes,
// because Job::Helper is a second base (+0x360); ILobbyChara.h does not show
// that base yet, so here the pointer has 8 bytes and the body differs.
template HandlePrefix* Helper::RegisterJob<Game::Lobby::CLobbyStatueChara>(
    QueuePrefix* queue, Game::Lobby::CLobbyStatueChara* receiver,
    void (Game::Lobby::CLobbyStatueChara::*callback)(HandlePrefix*), void* owner);

}  // namespace Job

namespace Game {
namespace Lobby {

int sub_140290000(const char* code);  // 0x140290000 GUESS: the number of a character code

// The motions a statue can stand in.
static const int s_motions[] = {0};

CLobbyStatueChara::CLobbyStatueChara()
    : m_flagsbe0(0), m_scalebe4(1.0f), m_unkbe8(1.0f), m_unkbec(), m_unkc18(nullptr) {}

void CLobbyStatueChara::vf20() {
    if (m_unk5a8 != nullptr) {
        sub_14048f1f0();
        if (m_unk5a8 != nullptr && m_unk5a8->vf30() == sub_140290000("TOK")) {
            if (m_unk5a8 != nullptr) {
                PlayAction(0x74, 1, 0);
                m_action630.sub_1404914e0();
                sub_140487330(LOBBY_STATE_SCRIPT);
            }
        } else if (m_unk5a8 != nullptr) {
            PlayAction(s_motions[m_random3e0.GetInt() % (sizeof(s_motions) / sizeof(s_motions[0]))], 1, 0);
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
        m_flagsbe0 &= ~0x1du;
    }
}

void CLobbyStatueChara::sub_1404b1440(void* value) { m_unkc18 = value; }

void CLobbyStatueChara::SetScale(float scale) {
    m_flagsbe0 &= ~4u;
    m_scalebe4 = scale;
}

void CLobbyStatueChara::UpdateJob(Job::HandlePrefix* job) {
    if (sub_14001f590() == 0) {
        LobbyPhotoArt* art = LobbyPhotoArt::GetInstance();
        if (art != nullptr && art->sub_1402b53c0() != 0) {
            return;
        }
        CLobbyStatueChara* chara = static_cast<CLobbyStatueChara*>(job->GetTarget());
        if (chara != nullptr) {
            chara->Update();
        }
    }
}

void CLobbyStatueChara::Update() {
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
            GetSlots(m_unk5a8)->vf133(m_unk5a8, 6, &value);
        }
        if ((m_flagsbe0 & 0x40) == 0 && m_unk5a8 != nullptr && m_unkc18 != nullptr) {
            GetSlots(m_unk5a8)->vf47(m_unk5a8, m_unkc18);
            m_flagsbe0 |= 0x40;
        }
        if ((m_flagsbe0 & 0x20) == 0) {
            Common::IChara* shown = m_unk5a8;
            if (GetSlots(shown)->vf56(shown) != 0) {
                shown->vf149();
                shown->vf54(0x19, 0);
                m_flagsbe0 |= 0x20;
            }
        }
        if (m_unk5a8 != nullptr) {
            m_unk5a8->vf01(0.0f, 0);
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
