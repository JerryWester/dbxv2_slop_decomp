#include "Game/Lobby/CIconPlayerWorking.h"

#include <string.h>
#include <vector>

#include "Eva/EmSprite.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteNode.h"
#include "Eva/IEmSpriteSystem.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::CResourceAdaptor, vtable 0x141082800: the resources of
// whichever lobby is open. Only declared.
class CResourceAdaptor : public CSingleton<CResourceAdaptor> {
public:
    CResourceAdaptor();                            // 0x1403b3d80
    const void* GetSystemFile(unsigned int file);  // 0x1403b46d0
    const Eva::EMS_HEADER* sub_1403c2ba0(int file);  // 0x1403c2ba0
};

// RTTI, vtable 0x141087cc0: draws sprites at places in the world. GUESS: the
// element type of the list.
class CDraw2DBillBoardOnWorld : public CSingleton<CDraw2DBillBoardOnWorld> {
public:
    CDraw2DBillBoardOnWorld() {}
    virtual ~CDraw2DBillBoardOnWorld();  // deleting 0x1403d22d0
    void sub_1403c7320(Eva::EmTextureContainer* textures, Eva::IEmSpriteNode* node, const Eva::EmVector* position,
                       const Eva::EmVector* scale);  // 0x1403c7320

private:
    std::vector<void*> m_items08;
};

extern const int dat_1414b8ca8[];  // the node of each kind

namespace {

// GUESS: names. Numbers of the system files.
enum { FILE_ICON_SPRITES = 9, FILE_ICON_TEXTURES = 10 };

}  // namespace

CIconPlayerWorking::CIconPlayerWorking() {
    m_textures08 = nullptr;
    memset(m_nodes10, 0, sizeof(m_nodes10));
    memset(m_is_used1f0, 0, sizeof(m_is_used1f0));
    memset(m_flags240, 0, sizeof(m_flags240));
    for (int i = 0; i < ICON_COUNT; ++i) {
        m_kinds254[i] = -1;
        m_positions_b0[i].Set(0.0f, 0.0f, 0.0f, 0.0f);
    }
    m_is_drawn2a4 = 1;
    m_is_updated2a8 = 1;
}

inline void CIconPlayerWorking::ResetIcon(unsigned int icon) {
    if (m_nodes10[icon] != nullptr) {
        m_nodes10[icon]->Reset();
        m_flags240[icon] = 0;
    }
}

inline CIconPlayerWorking::~CIconPlayerWorking() {
    for (int i = 0; i < ICON_COUNT; ++i) {
        ResetIcon(i);
        if (m_nodes10[i] != nullptr) {
            m_nodes10[i]->Uninstantiate();
            m_nodes10[i] = nullptr;
        }
    }
    if (m_textures08 != nullptr) {
        m_textures08->Uninstantiate();
        m_textures08 = nullptr;
    }
    Eva::IEmSpriteSystem::GetInstance()->SetStepScale(1.0f);
}

void CIconPlayerWorking::SetKind(const int& icon, const int& kind) {
    if (m_is_used1f0[icon] == 0) return;
    if (m_kinds254[icon] == kind) return;
    const Eva::EMS_HEADER* sprites = CResourceAdaptor::GetInstance()->sub_1403c2ba0(FILE_ICON_SPRITES);
    if (m_nodes10[icon] != nullptr) {
        m_nodes10[icon]->Uninstantiate();
        m_nodes10[icon] = nullptr;
    }
    m_nodes10[icon] =
        Eva::IEmSpriteNode::Instantiate(nullptr, -1, nullptr, sprites, dat_1414b8ca8[kind], m_textures08);
    m_kinds254[icon] = kind;
}

void CIconPlayerWorking::Setup() {
    const void* file = CResourceAdaptor::GetInstance()->GetSystemFile(FILE_ICON_TEXTURES);
    m_textures08 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
    m_textures08->Create(file, 0, 0);
    for (int i = 0; i < ICON_COUNT; ++i) {
        CResourceAdaptor::GetInstance()->sub_1403c2ba0(FILE_ICON_SPRITES);  // the result is not used
    }
}

int CIconPlayerWorking::Add(int kind) {
    m_monitor2b0.Lock();
    for (int i = 0; i < ICON_COUNT; ++i) {
        if (m_is_used1f0[i] == 0) {
            m_is_used1f0[i] = 1;
            m_monitor2b0.Unlock();
            if (m_nodes10[i] != nullptr && m_kinds254[i] != kind) {
                m_nodes10[i]->Uninstantiate();
                m_nodes10[i] = nullptr;
            }
            if (m_nodes10[i] == nullptr) {
                const Eva::EMS_HEADER* sprites = CResourceAdaptor::GetInstance()->sub_1403c2ba0(FILE_ICON_SPRITES);
                m_nodes10[i] = Eva::IEmSpriteNode::Instantiate(nullptr, -1, nullptr, sprites, dat_1414b8ca8[kind],
                                                              m_textures08);
            }
            m_kinds254[i] = kind;
            ResetIcon(i);
            return i;
        }
    }
    m_monitor2b0.Unlock();
    return -1;
}

void CIconPlayerWorking::SetPosition(const int& icon, const Eva::EmVector& position) {
    if (m_is_used1f0[icon] != 0) {
        m_positions_b0[icon] = position;
        m_flags240[icon] |= FLAG_PLACED;
    }
}

void CIconPlayerWorking::Remove(const int& icon) {
    if (m_is_used1f0[icon] != 0) {
        m_is_used1f0[icon] = 0;
    }
}

void CIconPlayerWorking::Update(const float* elapsed) {
    Eva::IEmSpriteSystem::GetInstance()->SetStepScale(*elapsed * 60.0f);
    if (m_is_updated2a8 != 0) {
        Eva::EmSpriteAccum::Push(nullptr);
        Eva::EmSpriteAccum::GetTop()->SetTranslate(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < ICON_COUNT; ++i) {
            if (m_is_used1f0[i] != 0) {
                m_nodes10[i]->Update();
                m_flags240[i] |= FLAG_UPDATED;
            }
        }
        Eva::EmSpriteAccum::Pop();
    }
    Eva::EmVector scale(0.0078125f, -0.0078125f, 1.0f, 1.0f);
    if (m_is_drawn2a4 != 0) {
        for (unsigned int i = 0; i < ICON_COUNT; ++i) {
            if (m_is_used1f0[i] != 0 && m_flags240[i] == (FLAG_UPDATED | FLAG_PLACED)) {
                CDraw2DBillBoardOnWorld::GetInstance()->sub_1403c7320(m_textures08, m_nodes10[i], &m_positions_b0[i],
                                                                     &scale);
            }
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
