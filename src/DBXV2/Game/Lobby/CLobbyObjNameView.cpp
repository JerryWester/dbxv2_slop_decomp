#include "Game/Lobby/CLobbyObjNameView.h"

#include "Eva/EmDrawContext.h"
#include "Eva/EmSprite.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteNode.h"
#include "Game/Lobby/CLobbyObjectManager.h"
#include "Game/Lobby/ILobbyObject.h"
#include "XG/OggyManager.h"

namespace XG {
namespace Game {
namespace Lobby {

extern const int dat_14109dbb8;  // -1

// XG::Game::Lobby::CConfig. GUESS: the meaning of the members.
class CConfig : public CSingleton<CConfig> {
public:
    CConfig();             // 0x1403d0da0
    int* sub_1403d0ed0();  // 0x1403d0ed0 whether names are shown

    unsigned char m_pad08[0x54];
    unsigned int m_name_max;  // +0x5c, names drawn at once
    unsigned char m_pad60[0x70];
    int m_unkd0;              // +0xd0 whether the names of hidden characters are shown too
    unsigned char m_padd4[0x5c];
};
static_assert(sizeof(CConfig) == 0x130, "CConfig size");

// XG::Game::Lobby::CResourceAdaptor, vtable 0x141082800.
class CResourceAdaptor : public CSingleton<CResourceAdaptor> {
public:
    CResourceAdaptor();                            // 0x1403b3d80
    const void* GetSystemFile(unsigned int file);  // 0x1403b46d0
};

namespace {

// Slot 34 of ILobbyChara, whose header cannot be included next to ILobbyObject.h.
struct LobbyCharaSlots {
    void* m_unk000[34];
    int (*vf34)(ILobbyObject* chara, int arg);
};

inline int IsCharaShown(ILobbyObject* object) {
    return (*reinterpret_cast<const LobbyCharaSlots**>(object))->vf34(object, 1);
}

inline LobbyNameText* GetNameText(ILobbyObject* object) {
    return reinterpret_cast<LobbyNameText*>(object->GetModel());
}

}  // namespace

CLobbyObjNameView::CLobbyObjNameView() {
    m_text_kind = 1;
    for (int i = 0; i < NAME_MAX; ++i) {
        LobbyNameEntry& entry = m_names[i];
        entry.used = 0;
        entry.id = -1;
        entry.name.icon = nullptr;
    }
    for (int i = 0; i < UNK28B0_MAX; ++i) {
        LobbyNameUnk28b0& unk = m_unk28b0[i];
        unk.unk00 = 0;
        unk.unk04 = -1;
    }
    m_textures = nullptr;
    m_draw_list.reserve(NAME_MAX);
    m_unk4020.reserve(NAME_MAX);
    m_unk4060 = dat_14109dbb8;
    m_unk4064 = dat_14109dbb8;
}

void CLobbyObjNameView::Release() {
    std::vector<LobbyNameEntry*>().swap(m_draw_list);
    for (int i = 0; i < NAME_MAX; ++i) {
        LobbyNameEntry& entry = m_names[i];
        if (entry.name.text.HasSlot()) {
            entry.name.text.ReleaseSlot();
        }
        entry.used = 0;
        entry.id = -1;
        if (entry.name.icon != nullptr) {
            entry.name.icon->Uninstantiate();
            entry.name.icon = nullptr;
        }
    }
    if (m_textures != nullptr) {
        m_textures->Uninstantiate();
        m_textures = nullptr;
    }
}

void CLobbyObjNameView::Draw(Eva::EmDrawContext* context) {
    if (*CConfig::GetInstance()->sub_1403d0ed0() == 0) {
        return;
    }
    CConfig* config = CConfig::GetInstance();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(0);
    device->ApplyPriority();
    CLobbyObjectManager* objects = CLobbyObjectManager::GetInstance();
    const unsigned int size = static_cast<unsigned int>(m_draw_list.size());
    const unsigned int count = size > config->m_name_max ? config->m_name_max : size;
    unsigned int start = 0;
    if (count < size && count >= config->m_name_max) {
        start = size - count;
    }
    sub_140790710()->BeginDraw(context->GetGeDevice());
    for (unsigned int i = start; i < size; ++i) {
        const LobbyNameEntry* entry = m_draw_list[i];
        ILobbyObject* object = objects->Get(entry->id);
        if (object == nullptr) {
            continue;
        }
        int shown = 1;
        if (object->sub_1400433d0() == 0 && config->m_unkd0 == 0) {
            if (!IsCharaShown(object)) {
                shown = 0;
            }
        }
        if (object->GetModel() != nullptr && shown == 1) {
            if (GetNameText(object)->icon != nullptr) {
                Eva::EmSpriteAccum::Push(nullptr);
                Eva::EmSpriteAccum* accum = Eva::EmSpriteAccum::GetTop();
                Common::Message::TextParam* param = object->GetModel()->GetParam();
                accum->SetScale(param->GetFloat18(), param->GetFloat1c());
                const float y = param->GetHeight() * 0.5f;
                const float x = param->GetWidth() * 0.5f;
                accum->SetTranslate(param->GetFloat08() + x, param->GetFloat0c() + y, 0.0f);
                GetNameText(object)->icon->Update();
                Eva::EmSpriteAccum::Pop();
                GetNameText(object)->icon->Draw(context);
            }
            object->GetModel()->CallCb690(reinterpret_cast<std::uintptr_t>(context));
        }
    }
    sub_140790710()->SetDevice(context->GetGeDevice());
    device->PopPriority();
}

int CLobbyObjNameView::sub_140404690() { return m_unk4060; }

int CLobbyObjNameView::sub_1404046a0() { return m_unk4064; }

std::vector<int>* CLobbyObjNameView::sub_1404046b0() { return &m_unk4020; }

void CLobbyObjNameView::Initialize(const LobbyNameViewParam& param) {
    Release();
    m_text_kind = param.text_kind;
    const void* file = CResourceAdaptor::GetInstance()->GetSystemFile(12);
    m_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_textures->Create(file, 0, 0);
    for (int i = 0; i < NAME_MAX; ++i) {
        m_names[i].name.text.ConfigureTextSlot(param.text_kind, L"none", 0, 0, 0, 0, 0);
    }
}

void CLobbyObjNameView::sub_1404047c0(Common::Message::TextDraw* text) {
    MonitorLock lock(m_monitor);
    for (int i = 0; i < NAME_MAX; ++i) {
        LobbyNameEntry& entry = m_names[i];
        if (text == &entry.name.text) {
            if (entry.name.icon != nullptr) {
                entry.name.icon->Uninstantiate();
                entry.name.icon = nullptr;
            }
            entry.used = 0;
            entry.id = -1;
            break;
        }
    }
}

void CLobbyObjNameView::ShowNames() {
    if (*CConfig::GetInstance()->sub_1403d0ed0() == 0) {
        return;
    }
    CLobbyObjectManager* objects = CLobbyObjectManager::GetInstance();
    for (int i = 0; i < NAME_MAX; ++i) {
        LobbyNameEntry& entry = m_names[i];
        if (entry.used) {
            ILobbyObject* object = objects->Get(entry.id);
            if (object != nullptr) {
                object->ShowNameText();
            }
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
