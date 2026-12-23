#include "XG/Heap.h"
#include "Game/Menu/OsqArchiveBack.h"
#include "Eva/EmSprite.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteAction.h"
#include "Eva/IEmSpriteBatch.h"
#include "Eva/IEmSpriteNode.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG { namespace Game { namespace Menu {
// View of EMS_ACTION (xgcore Eva/EmSpriteAction.h). GUESS: next, the offset of
// the action that follows when this one has ended.
struct SpriteActionRecord {
    unsigned int unk00[6];
    int index;                 // +0x18
    unsigned int next_offset;  // +0x1c
    int frame_count;           // +0x20
};

OsqArchiveBack::OsqArchiveBack()
    : m_sprite_file08(nullptr), m_texture_file10(nullptr), m_textures18(nullptr), m_node20(nullptr),
      m_batch28(nullptr) {}

OsqArchiveBack::~OsqArchiveBack() { ReleaseAll(); }

void OsqArchiveBack::Animate(Eva::IEmSpriteNode* node) {
    typedef Eva::IEmSpriteNode::Fix Fix;
    enum { kControlCount = 9 };
    if (!node) return;
    const Eva::EMS_HEADER* header = static_cast<const Eva::EMS_HEADER*>(m_sprite_file08->GetData());
    Eva::IEmSpriteAction* action = node->GetAction();
    if (action && action->GetRecord()) {
        const SpriteActionRecord* record = static_cast<const SpriteActionRecord*>(action->GetRecord());
        if (record->next_offset) {
            Fix frame = Fix::FromInt(0);
            for (unsigned int i = 0; i < kControlCount; ++i) {
                const Eva::EmSpriteControl* control = action->GetControl(i);
                if (control && control->GetFrameFix().value > frame.value) frame = control->GetFrameFix();
            }
            if (frame.ToInt() >= record->frame_count) {
                const SpriteActionRecord* next = reinterpret_cast<const SpriteActionRecord*>(
                    reinterpret_cast<const char*>(header) + record->next_offset);
                action->Initialize(next->index, header);
                action->SetFrameFix(frame - Fix::FromInt(record->frame_count));
                Animate(node);
            }
        }
    }
    for (unsigned int i = 0; i < static_cast<unsigned int>(node->GetChildCount()); ++i) Animate(node->GetChild(i));
    Animate(node->GetNext());
}

void OsqArchiveBack::Create() {
    Release();
    m_textures18 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    m_textures18->Create(m_texture_file10->GetData(), 0, 0);
    const Eva::EMS_HEADER* header = static_cast<const Eva::EMS_HEADER*>(m_sprite_file08->GetData());
    m_node20 = Eva::IEmSpriteNode::Instantiate(nullptr, -1, nullptr, header, 0, m_textures18);
    m_batch28 = Eva::IEmSpriteBatch::Instantiate(nullptr, -1, nullptr, nullptr);
    m_batch28->SetNode(m_node20, -1, 0, 0.0f);
    m_node20->SetFrameInt(1000);
    m_node20->Update();
    Animate(m_node20);
}

int OsqArchiveBack::IsCreated() { return m_textures18 != nullptr; }

void OsqArchiveBack::Release() {
    if (m_batch28) {
        m_batch28->Uninstantiate();
        m_batch28 = nullptr;
    }
    if (m_node20) {
        m_node20->Uninstantiate();
        m_node20 = nullptr;
    }
    if (m_textures18) {
        m_textures18->Uninstantiate();
        m_textures18 = nullptr;
    }
}

void OsqArchiveBack::Draw(Eva::EmDrawContext* context) {
    if (m_textures18) m_batch28->Draw(context, -1, 0, 1);
}

void OsqArchiveBack::Request() {
    ReleaseAll();
    m_sprite_file08 = Common::RequestFile("data/ui/sprite/OSQ_BG.ems", 1, 0x80);
    m_texture_file10 = Common::RequestFile("data/ui/sprite/OSQ_BG.emb", 1, 0x80);
}

void OsqArchiveBack::ReleaseAll() {
    Release();
    if (m_texture_file10) {
        Common::ReleaseFile(m_texture_file10);
        m_texture_file10 = nullptr;
    }
    if (m_sprite_file08) {
        Common::ReleaseFile(m_sprite_file08);
        m_sprite_file08 = nullptr;
    }
}

void OsqArchiveBack::Update(float) {
    if (m_textures18) {
        m_node20->Update();
        Animate(m_node20);
    }
}
}}}  // namespace XG::Game::Menu
