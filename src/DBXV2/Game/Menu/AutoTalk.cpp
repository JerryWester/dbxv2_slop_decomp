#include "XG/Heap.h"
#include "Game/Menu/AutoTalk.h"
#include "Game/Menu/Talk.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"

namespace XG { namespace Game { namespace Menu {
// Views of the character table; the same data as Quest/Cast/CastViews.h.
struct TalkCharaRecord {
    int id;
    char name[1];  // three letters
};
struct TalkFiles {
    const void* GetData(int index);  // 0x140113d60
};
extern TalkFiles* g_141568238;
const TalkCharaRecord* sub_1402c5560(const void* table, int chara);

enum { kSpriteCount = 19 };

AutoTalk::AutoTalk() {
    m_texture_file60 = nullptr;
    m_sprite_file68 = nullptr;
    m_face_file70 = nullptr;
    m_sprites78 = nullptr;
    m_textures80 = nullptr;
    m_face88 = nullptr;
    m_talka8 = nullptr;
    m_charab4 = -1;
    m_unknownb8 = 0;
    m_has_facebc = 0;
    m_is_text_changedb0 = 0;
}

void AutoTalk::DrawMessage(Eva::EmDrawContext* context) {
    if (m_talka8) {
        m_talka8->SetState(0x80, 1);
        m_talka8->DrawMessage(context);
    }
}

void AutoTalk::DrawSprites(Eva::EmDrawContext* context) {
    if (m_talka8) {
        m_talka8->SetState(0x80, 1);
        m_talka8->DrawSprites(context);
    }
}

void AutoTalk::Close() { m_talka8->SetState(1, 1); }

int AutoTalk::IsLoaded() const {
    if (m_sprites78 && m_textures80 && (!m_has_facebc || m_face88)) return 1;
    return 0;
}

void AutoTalk::Load(int chara, int unknown, int with_face) {
    Release();
    m_charab4 = chara;
    m_unknownb8 = unknown;
    m_texture_file60 = Common::RequestFile("data/ui/sprite/TALK.emb", 0, 0x80);
    m_sprite_file68 = Common::RequestFile("data/ui/sprite/TALK.ems", 0, 0x80);
    if (with_face) {
        std::string path("data/ui/texture/", 16);
        if (chara >= 0) {
            const void* table = g_141568238->GetData(0);
            const TalkCharaRecord* record = sub_1402c5560(table, chara);
            path += record->name;
            path += ".emb";
            m_face_file70 = Common::RequestFile(path.c_str(), 0, 0x80);
            m_has_facebc = 1;
        }
    }
    SetProc(&AutoTalk::StateLoad);
}

void AutoTalk::Release() {
    DeleteTalk();
    if (m_textures80) {
        m_textures80->Uninstantiate();
        m_textures80 = nullptr;
    }
    if (m_sprites78) {
        m_sprites78->Uninstantiate();
        m_sprites78 = nullptr;
    }
    if (m_face88) {
        m_face88->Uninstantiate();
        m_face88 = nullptr;
    }
    if (m_sprite_file68) {
        Common::ReleaseFile(m_sprite_file68);
        m_sprite_file68 = nullptr;
    }
    if (m_texture_file60) {
        Common::ReleaseFile(m_texture_file60);
        m_texture_file60 = nullptr;
    }
    if (m_face_file70) {
        Common::ReleaseFile(m_face_file70);
        m_face_file70 = nullptr;
    }
    SetProc(nullptr);
}

int AutoTalk::IsClosed() const { return m_talka8 == nullptr; }

void AutoTalk::StateLoad(int) {
    if (!m_texture_file60->IsLoaded()) return;
    if (!m_sprite_file68->IsLoaded()) return;
    if (m_has_facebc && !m_face_file70->IsLoaded()) return;
    m_textures80 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    m_textures80->Create(m_texture_file60->GetData(), 0, 0);
    Common::ReleaseFile(m_texture_file60);
    m_texture_file60 = nullptr;
    if (m_has_facebc) {
        m_face88 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
        m_face88->Create(m_face_file70->GetData(), 0, 0);
        Common::ReleaseFile(m_face_file70);
        m_face_file70 = nullptr;
    }
    const Eva::EMS_HEADER* sprites = static_cast<const Eva::EMS_HEADER*>(m_sprite_file68->GetData());
    m_sprites78 = Eva::IEmSpriteContainer::Instantiate(nullptr, -1, nullptr, sprites, m_textures80);
    SetProc(nullptr);
}

void AutoTalk::StateTalk(int) {
    if (m_is_text_changedb0) {
        m_talka8->SetText(m_texts90[0].c_str());
        m_talka8->Start(1, 3, m_charab4, m_unknownb8, 0, 0, nullptr, m_face88, 0, -1, 0, 0);
        m_is_text_changedb0 = 0;
    }
    m_talka8->vf09(Common::GetFrameDelta());
    if (m_talka8->IsSuspended()) {
        DeleteTalk();
        SetProc(nullptr);
    }
}

void AutoTalk::DeleteTalk() {
    if (m_talka8) {
        delete m_talka8;
        m_talka8 = nullptr;
    }
    std::vector<std::wstring> empty;
    m_texts90.swap(empty);
}

void AutoTalk::SetTextCount(unsigned int count) { m_texts90.resize(count); }

void AutoTalk::SetText(const wchar_t* text) {
    m_texts90[0] = text;
    m_is_text_changedb0 = 1;
}

void AutoTalk::Open() {
    if (!IsLoaded() || m_talka8) return;
    m_talka8 = XG_NEW Talk();
    m_talka8->vf03();
    for (unsigned int i = 0; i < kSpriteCount; ++i) m_talka8->BindSprite(i, m_sprites78, m_textures80);
    m_talka8->Start(1, 3, m_charab4, m_unknownb8, 0, 0, nullptr, m_face88, 0, -1, 0, 0);
    m_talka8->SetText(m_texts90[0].c_str());
    m_is_text_changedb0 = 0;
    SetProc(&AutoTalk::StateTalk);
}
}}}  // namespace XG::Game::Menu
