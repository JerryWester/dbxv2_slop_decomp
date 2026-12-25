#include "Game/Menu/OggyBaseSe.h"
#include "Game/Lobby/LobbyPhotoArt.h"

#include "Eva/EmDrawContext.h"
#include "Game/Lobby/ILobbyCharaManager.h"
#include "Game/Menu/PopupPause.h"

namespace XG {
namespace Game {
namespace Lobby {

// Only how the instance is found is known here.
class CLobbyCharaManager : public ILobbyCharaManager {
public:
    static CLobbyCharaManager* GetInstance();  // 0x1403bc240
};

namespace {
enum { PHOTO_SCENE = 3, PHOTO_SUB_SCENE = 0x2c, PHOTO_PASS = 0xd, PHOTO_USER = 1 };
const unsigned int CHARA_HIDDEN_FOR_PHOTO = 0x400;  // ILobbyChara::m_flags3c4
}  // namespace

LobbyPhotoArt::LobbyPhotoArt()
    : m_unk20(nullptr), m_unk28(nullptr), m_unk30(nullptr), m_unk38(nullptr), m_unk40(1), m_unk48(nullptr),
      m_unk50(nullptr), m_unk58(nullptr), m_unk60(nullptr), m_unk68(nullptr), m_unk70(), m_unk80(nullptr),
      m_unk88(nullptr), m_unk90(nullptr), m_menu98(nullptr), m_pausea0(nullptr), m_dialoga8(nullptr), m_unk120(),
      m_step144(STEP_NONE), m_state148(0), m_unk17c(0), m_unk180(1) {}

void LobbyPhotoArt::Draw(Eva::EmDrawContext* context) {
    if (m_unk48 == nullptr || m_step144 == STEP_NONE) {
        return;
    }
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(PHOTO_SCENE));
    device->SetPrioritySubScene(PHOTO_SUB_SCENE);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(PHOTO_PASS));
    device->SetPriorityUser(PHOTO_USER);
    device->ApplyPriority();
    if (m_pausea0 != nullptr && !m_pausea0->IsSuspended()) {
        m_pausea0->vf11(context);
    }
    if (m_dialoga8 != nullptr && !m_dialoga8->IsSuspended()) {
        m_dialoga8->vf11(context);
    }
    device->PopPriority();
    if (m_menu98 != nullptr && !m_menu98->IsSuspended()) {
        m_menu98->vf11(context);
    }
}

int LobbyPhotoArt::IsLoading() { return m_unk48 != nullptr && m_step144 <= 1; }

int LobbyPhotoArt::sub_14040da40() { return m_unk48 != nullptr && m_step144 >= STEP_RUN; }

int LobbyPhotoArt::IsStep4() { return m_unk48 != nullptr && m_step144 == STEP_4; }

int LobbyPhotoArt::IsReady() { return m_unk48 != nullptr && m_step144 == STEP_READY; }

int LobbyPhotoArt::HasDialog() {
    if (m_pausea0 != nullptr || (m_menu98 != nullptr && (m_state148 == 2 || m_state148 == 3)) || m_dialoga8 != nullptr) {
        return 1;
    }
    return 0;
}

void LobbyPhotoArt::ClosePause() {
    if (m_pausea0 != nullptr && !m_pausea0->IsDecided() && !m_pausea0->IsSuspended()) {
        m_pausea0->RaiseSlot13();
    }
}

void LobbyPhotoArt::SetUnk40(int value) { m_unk40 = value; }

void LobbyPhotoArt::SetUnk180(int value) {
    if (m_unk50 != nullptr && m_step144 == STEP_READY) {
        m_unk180 = value;
    }
}

void LobbyPhotoArt::ShowCharas() {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    for (unsigned int i = 0, count = manager->GetCount(); i < count; ++i) {
        manager->GetChara(manager->GetId(i))->m_flags3c4 &= ~CHARA_HIDDEN_FOR_PHOTO;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
