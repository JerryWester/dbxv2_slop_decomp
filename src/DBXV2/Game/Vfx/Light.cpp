// XG::Game::Vfx::Light
#include "Game/Vfx/Light.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmLight.h"
#include "Eva/EmMotion.h"
#include "Eva/EmSprite.h"
#include "Game/Common/LightingInterface.h"

namespace XG {
namespace Game {
namespace Vfx {

struct GlobalPause1415681E0 {
    int IsStopped();  // sub_1403795a0
};

struct GlobalBattle1415681C0 {
    int IsActive();   // sub_140156310
    int GetFlagC0();  // XG::Game::Network::CLeaderboard::vf04 (0x140156190)
};

struct GlobalLobby1415886C8 {
    int GetFlag20();  // shared_vfunc_1402A6BB0 (0x1402a6bb0)
};

extern GlobalPause1415681E0* dat_1415681e0;
extern GlobalBattle1415681C0* dat_1415681c0;
extern GlobalLobby1415886C8* dat_1415886c8;

static inline unsigned int makeLightMask(unsigned int flags) {
    unsigned int mask = 0;
    if (flags & 0x10) {
        mask |= 1;
    }
    if (flags & 0x20) {
        mask |= 2;
    }
    if (flags & 0x40) {
        mask |= 4;
    }
    return mask;
}

static inline unsigned int floatChannelToByte(float v) {
    float scaled = v * 255.0f;
    if (scaled < 0.0f) {
        scaled = 0.0f;
    }
    unsigned int iv = static_cast<unsigned int>(scaled);
    return (iv < 0xffu) ? iv : 0xffu;
}

Light::Light()
    : m_light(nullptr),
      m_motion(nullptr),
      m_unk1a0(0),
      m_fix_frame(0) {}

Light::~Light() {
    Destroy();
}

void Light::Create(const LightDesc* desc) {
    Common::LightingInterface* lighting = Common::LightingInterface::GetInstancePtr();
    m_motion = desc->m_motion;
    InitFromDesc(desc);
    unsigned int param = (desc->m_flags & 0x10) ? desc->m_param6c : 0;
    unsigned int mask = makeLightMask(m_flags);
    m_light = lighting->AddLight(2, mask, param);
    if (m_light != nullptr) {
        m_light->m_type = 3;
        m_light->m_flag = 2;
        m_light->m_position = desc->m_position;
        m_light->AssignMotion(desc->m_motion);
        unsigned int enable_mask = makeLightMask(m_flags);
        if (enable_mask != 0) {
            m_light->m_enable_mask = enable_mask;
        }
    }
}

void Light::Release() {
    Common::LightingInterface::GetInstancePtr()->RemoveLight(m_light);
    m_light = nullptr;
    m_motion = nullptr;
    m_unk1a0 = 0;
    m_fix_frame = 0;
}

int Light::IsActive() const {
    return m_light != nullptr;
}

void Light::DebugDraw(Eva::EmDrawContext* context) {
    if (m_light == nullptr) {
        return;
    }
    context->GetShaderContext()->SetWorldMatrix(Eva::EmMathConst::mIdentity);
    context->SetMaterialEnable(0);
    context->SetMaterialContainer(nullptr);
    context->SetTextureEnable(0);
    context->SetTextureContainer(nullptr);

    Eva::EmVector pos = m_light->m_position;
    Eva::EmColor diffuse = m_light->m_diffuse;
    Eva::EmColor32 color(0);
    color.SetR(floatChannelToByte(diffuse.r));
    color.SetG(floatChannelToByte(diffuse.g));
    color.SetB(floatChannelToByte(diffuse.b));
    color.SetA(floatChannelToByte(diffuse.a));

    Eva::EmDrawUtil::DrawSphere(context, pos, 0.1f, color.value, 8);
}

void Light::SetMotion(unsigned int id, const EffectSfix32& frame) {
    if (m_motion != nullptr) {
        unsigned int count = static_cast<unsigned int>(m_motion->GetIdCount());
        m_motion->SetId(id < count ? id : 0);
        m_motion->SetFixFrame(static_cast<unsigned int>(frame.value));
    }
}

void Light::vf21(const Eva::EmMatrix& matrix, int) {
    if (m_light != nullptr) {
        m_light->m_position = matrix.Row(3);
    }
}

void Light::vf20(void* a, void* b) {
    Clear();
    Effect::vf20(a, b);
    IsActive();
}

static inline int isBattleFreeze() {
    GlobalBattle1415681C0* sys = dat_1415681c0;
    if (sys != nullptr && sys->IsActive() != 0 && sys->GetFlagC0() == 0) {
        return 1;
    }
    return 0;
}

static inline int isBattleActive() {
    GlobalBattle1415681C0* sys = dat_1415681c0;
    if (sys != nullptr && sys->IsActive() != 0) {
        return 1;
    }
    return 0;
}

void Light::Update() {
    Effect::Update();
    if (vf14() != 0 || m_light == nullptr || IsPaused() != 0 || dat_1415681e0->IsStopped() != 0) {
        return;
    }
    if (isBattleFreeze() != 0) {
        return;
    }
    if (dat_1415886c8 != nullptr && dat_1415886c8->GetFlag20() != 0) {
        return;
    }
    if (isBattleActive() == 0) {
        m_fix_frame += m_speed;
        if (m_motion != nullptr) {
            if (m_flags & 1) {
                EffectSfix32 end;
                EffectSfix32 start = GetLoopStart();
                end = GetLoopEnd();
                if (start.value == end.value) {
                    end.value = static_cast<int>(m_motion->GetFixFrameCount()) - 0x10000;
                }
                if (m_fix_frame > end.value) {
                    m_fix_frame = m_fix_frame - end.value + start.value;
                }
            } else {
                int max_frame = static_cast<int>(m_motion->GetFixFrameCount()) + 0x10000;
                if (m_fix_frame >= max_frame) {
                    Release();
                    return;
                }
            }
            m_motion->SetFixFrame(static_cast<unsigned int>(m_fix_frame));
        }
    }
    if (m_motion != nullptr) {
        m_motion->Calculate(static_cast<Eva::EmMotionConfig::CalcFlag>(0));
        m_light->AssignMotion(m_motion);
    }
    if (m_callback != nullptr) {
        m_callback->OnUpdate(this, m_owner);
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
