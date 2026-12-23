#include "XG/Heap.h"
#include "Game/Menu/HudDemo.h"
#include <cstring>
#include <string>
#include "Eva/EmSpriteHeader.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"
#include "Job/Functor.h"

// Out of line in retail.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);
}

namespace XG {
namespace Game {
namespace Demo {
extern void* dat_1415681e0;
int sub_1403795a0(void* system);  // whether the demo system is paused
}  // namespace Demo

namespace Menu {

const char* sub_1402b9940();  // language suffix

namespace {
enum { kNodeYear = 8, kUnknownYear = 1000 };
const int s_nodes[] = {0, 3, 2, 1};  // 0x1410b6b90
}  // namespace

inline HudDemo::Place::Place()
    : m_position00(Eva::EmMathConst::vZero), m_alpha10(1.0f), m_scale20(Eva::EmMathConst::vOne),
      m_trans_scale30(Eva::EmMathConst::vOne) {}

inline void HudDemo::Place::Reset() {
    m_position00 = Eva::EmMathConst::vZero;
    m_alpha10 = 1.0f;
    m_scale20 = Eva::EmMathConst::vOne;
    m_trans_scale30 = Eva::EmMathConst::vOne;
}

HudDemo::HudDemo() : m_is_started18(0), m_files60(FILE_COUNT), m_container80(nullptr), m_textures88(nullptr) {
    std::memset(m_sprites20, 0, sizeof(m_sprites20));
    std::memset(m_nodes48, 0, sizeof(m_nodes48));
    sub_1405348c0();
    m_place90.Reset();
    std::memset(m_digitsd0, 0, sizeof(m_digitsd0));
    std::memset(m_nodes48, -1, sizeof(m_nodes48));
}

void HudDemo::sub_140534630(int is_updated, int is_drawn) {
    if (m_is_started18 != 0) return;
    if (is_updated) {
        RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x13)), this,
                    &HudDemo::UpdateJob, nullptr);
    }
    if (is_drawn) {
        RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this,
                    &HudDemo::DrawJob, nullptr);
    }
    m_is_started18 = 1;
}

void HudDemo::sub_1405346c0() {
    const Sprite::Sprite* place = m_sprites20[SPRITE_PLACE];
    if (place != nullptr && place->GetNodeCount() > kNodeYear) {
        void* node = place->GetNode(kNodeYear);
        if (node != nullptr && place->IsFinishedNode(node, -1.0f)) return;
    }
    for (std::ptrdiff_t i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites20[i] == nullptr) continue;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        float alpha = 1.0f;
        Eva::EmVector scale = Eva::EmMathConst::vOne;
        Eva::EmVector trans_scale = Eva::EmMathConst::vOne;
        float digit = -1.0f;
        int flags = 0;
        switch (i) {
        case SPRITE_BACK:
            flags = 1;
            break;
        case SPRITE_DIGIT:
        case SPRITE_DIGIT + 1:
        case SPRITE_DIGIT + 2:
            position = m_place90.m_position00;
            alpha = m_place90.m_alpha10;
            scale = m_place90.m_scale20;
            trans_scale = m_place90.m_trans_scale30;
            digit = m_digitsd0[i - SPRITE_DIGIT];
            break;
        }
        m_sprites20[i]->DrawSimple(m_nodes48[i], -1.0f, &position.x, alpha, 0.0f, scale.x, scale.y, trans_scale.x,
                                   trans_scale.y, nullptr, digit, -1.0f, -1.0f, nullptr, flags);
    }
}

void HudDemo::sub_1405348c0() {
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites20[i] != nullptr) {
            delete m_sprites20[i];
            m_sprites20[i] = nullptr;
        }
    }
    if (m_container80 != nullptr) {
        m_container80->Uninstantiate();
        m_container80 = nullptr;
    }
    if (m_textures88 != nullptr) {
        m_textures88->Uninstantiate();
        m_textures88 = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_files60);
}

void HudDemo::sub_140534950(const char* directory, const char* name, const char* prefix) {
    if (directory == nullptr) return;
    std::string sprite_directory(directory);
    sprite_directory += "/ui/sprite";
    std::string sprite(sprite_directory);
    sprite += "/";
    sprite += "YEAR";
    sprite += ".ems";
    Battle::SetCharacterFile(&m_files60, FILE_SPRITE, sprite.c_str(), 1, 0x80);
    std::string texture(sprite_directory);
    texture += "/";
    texture += "YEAR";
    texture += "_";
    texture += sub_1402b9940();
    texture += ".emb";
    Battle::SetCharacterFile(&m_files60, FILE_TEXTURE, texture.c_str(), 1, 0x80);
    if (name != nullptr) {
        std::string message(directory);
        message += "/msg/";
        message += prefix;
        message += name;
        message += "_";
        message += sub_1402b9940();
        message += ".msg";
        Battle::SetCharacterFile(&m_files60, FILE_MESSAGE, message.c_str(), 1, 0x80);
    }
    Battle::RequestCharacterFiles(&m_files60);
}

int HudDemo::sub_140534df0() {
    if (!Battle::AreCharacterFilesReady(&m_files60)) {
        // The texts are not there in every language.
        Battle::CharacterFileHandle* message = Battle::GetCharacterFileHandle(&m_files60, FILE_MESSAGE);
        if (message != nullptr && message->vf02()) Battle::ResetCharacterFile(&m_files60, FILE_MESSAGE);
        return 0;
    }
    const Eva::EMS_HEADER* header =
        static_cast<const Eva::EMS_HEADER*>(Battle::GetLoadedCharacterFile(&m_files60, FILE_SPRITE));
    if (header != nullptr) {
        if (m_textures88 == nullptr) {
            m_textures88 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
            m_textures88->Create(Battle::GetLoadedCharacterFile(&m_files60, FILE_TEXTURE), 3, 0);
            Battle::ResetCharacterFile(&m_files60, FILE_TEXTURE);
        }
        if (m_container80 == nullptr) {
            m_container80 = Eva::IEmSpriteContainer::Instantiate(nullptr, -1, nullptr, header, m_textures88);
        }
        for (int i = 0; i < SPRITE_COUNT; ++i) {
            Eva::IEmSpriteContainer* container = m_container80;
            Eva::EmTextureContainer* textures = m_textures88;
            if (m_sprites20[i] == nullptr) {
                Sprite::Sprite* sprite = XG_NEW Sprite::Sprite();
                sprite->Bind(container, textures);
                sprite->SetFrame(0.0f);
                sprite->SetPaused(1);
                sprite->SetVisible(0);
                m_sprites20[i] = sprite;
            }
        }
    }
    return 1;
}

void HudDemo::sub_140535420(int year, int is_second_kind) {
    const int first_nodes[] = {0, 4};
    const int kind = is_second_kind ? 1 : 0;
    m_nodes48[SPRITE_PLACE] = kNodeYear;
    for (unsigned int i = 0; i < SPRITE_PLACE; ++i) {
        Sprite::Sprite* sprite = m_sprites20[i];
        if (sprite != nullptr) {
            m_nodes48[i] = s_nodes[i] + first_nodes[kind];
            sprite->SetFrame(0.0f);
            sprite->SetPaused(0);
            sprite->SetVisible(1);
        }
    }

    // The sprite that places the digits starts again as a new one.
    void* container = nullptr;
    void* textures = nullptr;
    Sprite::Sprite* previous = m_sprites20[SPRITE_PLACE];
    if (previous != nullptr) {
        container = previous->GetProvider();
        textures = previous->GetAuxiliary();
        delete previous;
    }
    Sprite::Sprite* place = XG_NEW Sprite::Sprite();
    place->Bind(container, textures);
    place->SetFrame(0.0f);
    place->SetPaused(0);
    place->SetVisible(0);
    m_sprites20[SPRITE_PLACE] = place;

    int rest = year;
    for (float& digit : m_digitsd0) {
        digit = year == kUnknownYear ? 10.0f : static_cast<float>(rest % 10);
        rest /= 10;
    }
}

void HudDemo::sub_1405355d0() {
    if (m_texte0.IsReady()) m_texte0.SetVisible(0);
}

void HudDemo::sub_140535600() {
    for (int i = 0; i < SPRITE_PLACE; ++i) {
        Sprite::Sprite* sprite = m_sprites20[i];
        if (sprite != nullptr) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
        }
    }
    Sprite::Sprite* place = m_sprites20[SPRITE_PLACE];
    if (place != nullptr) {
        place->SetFrame(0.0f);
        place->SetPaused(1);
        place->SetVisible(0);
    }
}

void HudDemo::UpdateJob(Job::HandlePrefix* job) {
    if (m_is_started18 == 0) {
        m_monitor150.Lock();
        Remove(job);
        m_monitor150.Unlock();
        return;
    }
    Common::GetFrameDelta();
    if (Demo::sub_1403795a0(Demo::dat_1415681e0)) return;
    Battle::Core::MainSystem* battle = Battle::Core::MainSystem::GetInstancePtr();
    if (battle != nullptr && battle->IsPaused()) return;
    Sprite::Sprite* place = m_sprites20[SPRITE_PLACE];
    if (place != nullptr) {
        const int node = m_nodes48[SPRITE_PLACE];
        if (node >= 0) {
            Eva::EmColor color = Eva::EmMathConst::cOne;
            const float frame = place->GetFrameFloat();
            Sprite::sub_140365d00(&m_place90.m_position00, &color, nullptr, nullptr, place, node, frame, frame, 0.0f, 0);
            m_place90.m_alpha10 = color.a;
            Sprite::sub_140365b30(nullptr, nullptr, &m_place90.m_scale20.x, &m_place90.m_trans_scale30.x, place, node,
                                  0.0f, 0.0f, frame);
        }
    }
    for (int i = 0; i < SPRITE_COUNT; ++i) {
        if (m_sprites20[i] != nullptr) m_sprites20[i]->UpdateFrame();
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
