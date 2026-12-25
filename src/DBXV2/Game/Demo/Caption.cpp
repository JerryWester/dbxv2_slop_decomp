#include "XG/Heap.h"

#include <string.h>

#include <string>
#include <utility>

#include "Game/Demo/Caption.h"

#include "Eva/EmDrawContext.h"
#include "Eva/EmSpriteHeader.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteBatch.h"
#include "Eva/IEmSpriteNode.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/ScrFade.h"
#include "Game/Demo/FileName.h"
#include "Game/Menu/HudDemo.h"

namespace XG {
namespace Game {

namespace Battle {
void sub_140032a20(char* output, const char* format, ...);  // a sprintf
}

namespace Demo {
namespace {

const char* s_noCaption = "D99_99";                 // 0x141496d48
const char* s_tags[] = {"_S", "_L", "_R", "_A"};  // 0x141496d50

}  // namespace

Caption::Caption() : m_textures(nullptr), m_batch(nullptr), m_isStarted(0) {
    for (unsigned int i = 0; i < FILE_COUNT; ++i) m_files[i] = nullptr;
}

Caption::~Caption() { Release(); }

void Caption::Draw(Eva::EmDrawContext* context) {
    if (m_batch && m_isStarted && context) {
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        context->GetShaderContext();
        device->PushPriority();
        const unsigned int subScene = Common::ScrFade::GetInstancePtr()->GetSubScene();
        device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
        device->SetPrioritySubScene(subScene);
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
        device->SetPriorityUser(1);
        device->ApplyPriority();
        device->SetCullMode(static_cast<Eva::EmCullMode>(0));
        m_batch->Draw(context, -1, Eva::kBatchEval_Any, Eva::kBatchSort_Descending);
        device->SetCullMode(static_cast<Eva::EmCullMode>(2));
        device->PopPriority();
    }
}

int Caption::IsLoaded() {
    if (m_text.m_hud && !m_text.m_hud->sub_140534df0()) return 0;
    for (int i = 0; i < sizeof(m_files) / sizeof(m_files[0]); ++i) {
        if (m_files[i] && !m_files[i]->IsLoaded()) return 0;
    }
    if (m_files[FILE_TEXTURE] && !m_textures) {
        m_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
        m_textures->Create(m_files[FILE_TEXTURE]->GetData(), 3, 0);
        Common::ReleaseFile(m_files[FILE_TEXTURE]);
        m_files[FILE_TEXTURE] = nullptr;
    }
    if (m_files[FILE_SPRITE] && !m_batch) {
        const Eva::EMS_HEADER* header = static_cast<const Eva::EMS_HEADER*>(m_files[FILE_SPRITE]->GetData());
        if (header) {
            m_batch = Eva::IEmSpriteBatch::Instantiate(nullptr, -1, nullptr, nullptr);
            const unsigned int count = header->root_count;
            m_nodes.resize(count, nullptr);
            for (unsigned int i = 0; i < count; ++i) {
                m_nodes[i] = Eva::IEmSpriteNode::Instantiate(nullptr, -1, nullptr, header, i, m_textures);
                m_batch->SetNode(m_nodes[i], -1, 0, 0.0f);
            }
        }
    }
    return 1;
}

void Caption::Load(const FileHeader* file) {
    if (file == nullptr) return;
    sub_140378d20(file);
    LoadHud(file);
}

void Caption::StartSprites() {
    if (m_batch) m_batch->Reset(-1, Eva::kBatchEval_Any);
    m_isStarted = 1;
}

void Caption::Release() {
    for (int i = 0; i < m_nodes.size(); ++i) {
        if (m_nodes[i]) {
            m_nodes[i]->Uninstantiate();
            m_nodes[i] = nullptr;
        }
    }
    m_nodes.clear();
    if (m_batch) {
        m_batch->Uninstantiate();
        m_batch = nullptr;
    }
    if (m_textures) {
        m_textures->Uninstantiate();
        m_textures = nullptr;
    }
    for (int i = 0; i < sizeof(m_files) / sizeof(m_files[0]); ++i) {
        Common::ReleaseFile(m_files[i]);
        m_files[i] = nullptr;
    }
    if (Menu::HudDemo* hud = m_text.m_hud) {
        hud->sub_140535600();
        m_text.m_hud->sub_1405355d0();
        m_text.m_hud->sub_140534fa0();
        if (m_text.m_hud) {
            delete m_text.m_hud;
            m_text.m_hud = nullptr;
        }
    }
}

void Caption::ShowText(const char* name, int value1, int value2, int frames) {
    if (frames >= 0 && m_text.m_hud) {
        m_text.m_hud->sub_1405355d0();
        m_text.m_hud->sub_140534fb0(name, value1, value2);
        m_text.m_restFrames = static_cast<float>(frames);
    }
}

void Caption::ShowPicture(int value1, int value2) {
    if (m_text.m_hud) {
        m_text.m_hud->sub_140535600();
        m_text.m_hud->sub_140535420(value1, value2);
    }
}

void Caption::sub_140378730() {
    if (m_text.m_hud) m_text.m_hud->sub_140534630(1, 1);
}

void Caption::HideText() {
    if (m_text.m_hud) {
        m_text.m_hud->sub_1405355d0();
        m_text.m_restFrames = 0.0f;
    }
}

void Caption::Update(float seconds) {
    if (m_text.m_hud && m_text.m_restFrames > 0.0f) {
        m_text.m_restFrames -= seconds * 60.0f;
        if (m_text.m_restFrames <= 0.0f) {
            m_text.m_restFrames = 0.0f;
            m_text.m_hud->sub_1405355d0();
        }
    }
    if (m_batch && m_isStarted) m_batch->Update(-1, Eva::kBatchEval_Any);
}

// The panel is only needed for names that begin with A or D and a number.
void Caption::LoadHud(const FileHeader* file) {
    const char* name = static_cast<const char*>(file->GetSection20());
    if (name && strcmp(name, s_noCaption) == 0) return;

    std::string number;
    std::string text;
    if (file->GetSection20()) {
        char buffer[0x100];
        Battle::sub_140032a20(buffer, "%s", file->GetSection20());
        number = buffer;
    }
    text = number;
    if (number.length() >= 3) {
        number.erase(3, static_cast<int>(number.length()) - 1);
        if (strncmp(number.c_str(), "A", 1) != 0 && strncmp(number.c_str(), "D", 1) != 0) return;
        number.erase(0, 1);
    }
    std::string sprite("cp_qs_cep");
    std::string kind("CAD");  // not used
    std::string tagged(std::move(text));
    for (unsigned int i = 0; i < sizeof(s_tags) / sizeof(s_tags[0]); ++i) {
        if (tagged.find(s_tags[i]) <= 3) {
            sprite = "cp_qs_ep";
            break;
        }
    }
    if (!m_text.m_hud) {
        m_text.m_hud = new (nullptr, -1, nullptr) Menu::HudDemo;
    } else {
        m_text.m_hud->sub_1405348c0();
    }
    m_text.m_hud->sub_140534950("data", number.c_str(), sprite.c_str());
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
