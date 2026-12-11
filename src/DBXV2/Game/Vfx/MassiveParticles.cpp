#include "Game/Vfx/MassiveParticles.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "MassPtcl/MassiveParticlesInterface.h"

namespace XG {
extern template class RENDERPASS_API Singleton<MassPtcl::MassiveParticlesInterface>;

namespace Game {
namespace Vfx {

static_assert(sizeof(MassiveParticles) == 0x1a0, "MassiveParticles size");

struct GlobalPause1415681E0 {
    int IsStopped();  // sub_1403795a0
};

struct GlobalBattle1415681C0 {
    int IsActive();  // sub_140156310
};

struct GlobalLobby1415886C8 {
    int GetFlag20();  // shared_vfunc_1402A6BB0
};

extern GlobalPause1415681E0* dat_1415681e0;
extern GlobalBattle1415681C0* dat_1415681c0;
extern GlobalLobby1415886C8* dat_1415886c8;

MassiveParticles::MassiveParticles()
    : m_client_handle(static_cast<unsigned __int64>(-1)),
      m_preset_index(0) {}

MassiveParticles::~MassiveParticles() {
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface != nullptr) {
        MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
        if (client != nullptr) {
            client->ResetParticles();
        }
    }
    Destroy();
}

void MassiveParticles::Create(const MassiveParticlesDesc* desc) {
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface == nullptr) {
        return;
    }
    m_client_handle = iface->CreateClient();
    m_preset_index = desc->m_preset_index;
    InitFromDesc(reinterpret_cast<const LightDesc*>(desc));
    MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
    if (client != nullptr) {
        if (!client->IsPresetUpdateActive() || client->GetPresetIndex() != m_preset_index) {
            client->SetPreset(1, m_preset_index);
        }
        client->RestartPreset();
        client->SetActivity(MassPtcl::MassiveParticlesInterface::ACTIVITY_HIGH);
    }
}

void MassiveParticles::Release() {
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface != nullptr) {
        MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
        if (client != nullptr) {
            client->SetActivity(MassPtcl::MassiveParticlesInterface::ACTIVITY_LOW);
            iface->ReleaseClient(m_client_handle);
            m_client_handle = static_cast<unsigned __int64>(-1);
        }
    }
}

void MassiveParticles::vf00() {
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface != nullptr) {
        MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
        if (client != nullptr) {
            client->ResetParticles();
        }
    }
    Destroy();
}

int MassiveParticles::IsActive() const {
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface != nullptr) {
        MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
        if (client != nullptr) {
            if (client->GetPresetIndex() == m_preset_index && !client->IsPresetEnd(m_preset_index)) {
                return 1;
            }
        }
    }
    return 0;
}

void MassiveParticles::DebugDraw(Eva::EmDrawContext* context) {
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface == nullptr) {
        return;
    }
    MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
    if (client == nullptr) {
        return;
    }
    context->GetShaderContext()->SetWorldMatrix(Eva::EmMathConst::mIdentity);
    context->SetMaterialEnable(0);
    context->SetMaterialContainer(nullptr);
    context->SetTextureEnable(0);
    context->SetTextureContainer(nullptr);

    const MassPtcl::PresetControlParam& param = client->GetPresetControlParam();
    Eva::EmVector pos(param.x, param.y, param.z, param.w);
    Eva::EmDrawUtil::DrawSphere(context, pos, 0.1f, 0xffff00ffu, 8);
}

void MassiveParticles::vf21(const Eva::EmMatrix& matrix, int) {
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface != nullptr) {
        MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
        if (client != nullptr) {
            MassPtcl::PresetControlParam param = client->GetPresetControlParam();
            param.v = matrix.Row(3).v;
            client->SetPresetControlParam(param);
        }
    }
}

void MassiveParticles::Update() {
    Effect::Update();
    if (vf14() != 0) {
        return;
    }
    MassPtcl::MassiveParticlesInterface* iface = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
    if (iface == nullptr) {
        return;
    }
    MassPtcl::MassiveParticlesClient* client = iface->GetClient(m_client_handle);
    if (client == nullptr) {
        return;
    }
    if (IsPaused() != 0) {
        return;
    }
    if (dat_1415681e0->IsStopped() != 0) {
        return;
    }
    if (dat_1415681c0 != nullptr && dat_1415681c0->IsActive() != 0) {
        return;
    }
    if (dat_1415886c8 != nullptr && dat_1415886c8->GetFlag20() != 0) {
        return;
    }
    iface->RequestUpdate();
    if (client->IsPresetEnd(m_preset_index) != 0) {
        Release();
        return;
    }
    if (m_callback != nullptr) {
        m_callback->OnUpdate(this, m_owner);
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
