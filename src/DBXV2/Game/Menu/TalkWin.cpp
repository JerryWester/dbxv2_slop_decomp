#include "XG/Heap.h"
#include "Game/Menu/TalkWin.h"
#include "Game/Menu/Talk.h"
#include "Drv/Drv.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/InputMgr.h"
#include "Game/Common/Message/TextDrawManager.h"

namespace std {
extern template basic_string<wchar_t>::~basic_string();  // 0x140049330
}
namespace XG { namespace Game { namespace Menu {
extern Common::InputMgr* g_141568158;
// Reads the keyboard keys of a player from key_config.ini.
void sub_1402f22b0(Common::InputMgr* input, int player, Common::InputMgr::KeyConfig& out);
int sub_14066d5d0(OggyBase* self);
// Pressed in this frame, on the pad or on the keyboard. GUESS: the meanings
// follow from the requests they cause here.
int sub_1406195a0();  // cancel
int sub_1406195d0();  // decide
int sub_1406196d0();  // down
int sub_140619a90();  // up

TalkWin::TalkWin() {
    m_texture_file60 = nullptr;
    m_sprite_file68 = nullptr;
    m_sprites70 = nullptr;
    m_textures78 = nullptr;
    m_talkd0 = nullptr;
    m_paged8 = 0;
    m_selecteddc = -1;
}

void TalkWin::DrawMessage(Eva::EmDrawContext* context) {
    if (m_talkd0) m_talkd0->DrawMessage(context);
}

void TalkWin::DrawSprites(Eva::EmDrawContext* context) {
    if (m_talkd0) m_talkd0->DrawSprites(context);
}

void TalkWin::Close() {
    if (m_talkd0) m_talkd0->Close();
}

int TalkWin::IsLoaded() const {
    if (m_sprites70 && m_textures78) return 1;
    return 0;
}

void TalkWin::Load() {
    Release();
    m_texture_file60 = Common::RequestFile("data/ui/sprite/TALK.emb", 0, 0x80);
    m_sprite_file68 = Common::RequestFile("data/ui/sprite/TALK.ems", 0, 0x80);
    SetProc(&TalkWin::StateLoad);
}

void TalkWin::Release() {
    Func5f7500();
    if (m_textures78) {
        m_textures78->Uninstantiate();
        m_textures78 = nullptr;
    }
    if (m_sprites70) {
        m_sprites70->Uninstantiate();
        m_sprites70 = nullptr;
    }
    if (m_sprite_file68) {
        Common::ReleaseFile(m_sprite_file68);
        m_sprite_file68 = nullptr;
    }
    if (m_texture_file60) {
        Common::ReleaseFile(m_texture_file60);
        m_texture_file60 = nullptr;
    }
    m_selecteddc = -1;
    SetProc(nullptr);
}

int TalkWin::IsClosed() const { return m_talkd0 == nullptr; }

void TalkWin::StateLoad(int) {
    if (!m_texture_file60->IsLoaded()) return;
    if (!m_sprite_file68->IsLoaded()) return;
    m_textures78 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    m_textures78->Create(m_texture_file60->GetData(), 0, 0);
    Common::ReleaseFile(m_texture_file60);
    m_texture_file60 = nullptr;
    const Eva::EMS_HEADER* sprites = static_cast<const Eva::EMS_HEADER*>(m_sprite_file68->GetData());
    m_sprites70 = Eva::IEmSpriteContainer::Instantiate(nullptr, -1, nullptr, sprites, m_textures78);
    SetProc(nullptr);
}

void TalkWin::StateTalk(int) {
    if (GetCount() == 0) Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 1);
    if (m_talkd0->GetPage() >= 0 && m_talkd0->GetPage() != m_paged8) {
        m_paged8 = m_talkd0->GetPage();
        const unsigned int page = m_paged8;
        if (page < static_cast<unsigned int>(m_pages80.size())) {
            m_talkd0->SetText(m_pages80[page].c_str());
            Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 0);
            for (unsigned int i = 0; i < Talk::kTextCount; ++i) {
                if (i) m_talkd0->CallTextCb5c0(i);
            }
        }
    }
    Common::InputMgr::KeyConfig keys;
    sub_1402f22b0(g_141568158, 0, keys);
    if (sub_14066d5d0(m_talkd0)) {
        if (sub_1406195d0()) {
            m_talkd0->SetState(Talk::kMaskDecide, 1);
        } else if (sub_1406195a0()) {
            m_talkd0->SetState(Talk::kMaskCancel, 1);
        } else if (Drv::Keybd::GetKeyState(keys.keys[6])) {
            m_talkd0->SetState(Talk::kMaskDecide, 1);
        } else if (sub_140619a90()) {
            m_talkd0->SetState(Talk::kMaskPrevious, 1);
        } else if (sub_1406196d0()) {
            m_talkd0->SetState(Talk::kMaskNext, 1);
        }
    }
    m_talkd0->vf09(33.3f);
    if (m_talkd0->IsSuspended()) {
        m_selecteddc = -1;
        if (m_talkd0->GetMenuFlag2() && static_cast<int>(m_choices98.size())) {
            m_selecteddc = m_talkd0->GetSelected();
            if (static_cast<unsigned int>(m_selecteddc) >= static_cast<unsigned int>(m_choices98.size())) {
                m_selecteddc = -1;
            }
        }
        Func5f7500();
        SetProc(nullptr);
    }
}
}}}  // namespace XG::Game::Menu
