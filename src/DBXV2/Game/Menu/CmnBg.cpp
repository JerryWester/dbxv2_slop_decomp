#include "XG/Heap.h"
#include "Game/Menu/CmnBg.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game { namespace Menu {
namespace {
// Sprite data of both layers, then their textures.
const char* s_files[CmnBg::kKindCount][CmnBg::kFileCount] = {
    {"data/ui/sprite/CMNBG.ems", "data/ui/sprite/CHARASELE_BG.ems",
     "data/ui/sprite/CMNBG.emb", "data/ui/sprite/CHARASELE_BG.emb"},
    {"data/ui/sprite/CMNLOBYBG.ems", nullptr, "data/ui/sprite/CMNLOBYBG.emb", nullptr},
    {"data/ui/sprite/AVATARMAKEBG.ems", "data/ui/sprite/AVATARMAKECHARA.ems",
     "data/ui/sprite/AVATARMAKEBG.emb", "data/ui/sprite/AVATARMAKECHARA.emb"},
    {"data/ui/sprite/HEROSELECT_BG.ems", nullptr, "data/ui/sprite/HEROSELECT_BG.emb", nullptr},
    {"data/ui/sprite/TENKAICHI_BG.ems", "data/ui/sprite/CHARASELE_BG.ems",
     "data/ui/sprite/TENKAICHI_BG.emb", "data/ui/sprite/CHARASELE_BG.emb"},
    {"data/ui/sprite/TENKAICHI_BG2.ems", "data/ui/sprite/CHARASELE_BG.ems",
     "data/ui/sprite/TENKAICHI_BG2.emb", "data/ui/sprite/CHARASELE_BG.emb"},
    {"data/ui/sprite/ttl/TTL_BG_VS.ems", nullptr, "data/ui/sprite/ttl/TTL_BG_VS.emb", nullptr},
    {"data/ui/sprite/OSQ_BG.ems", nullptr, "data/ui/sprite/OSQ_BG.emb", nullptr},
    {"data/ui/sprite/FES_BG.ems", "data/ui/sprite/CHARASELE_BG.ems",
     "data/ui/sprite/FES_BG.emb", "data/ui/sprite/CHARASELE_BG.emb"},
};
}  // namespace

CmnBg::CmnBg() : m_files(kFileCount), m_kind(kNone) {}

inline CmnBg::~CmnBg() {
    Finalize();
}

void CmnBg::Draw(Eva::EmDrawContext* context, const float* position) {
    if (m_kind == kNone) {
        return;
    }
    for (int i = 0; i < kLayerCount; ++i) {
        const Layer& layer = m_layers[i];
        if (!layer.enabled) {
            continue;
        }
        for (int j = 0; j < kSpriteCount; ++j) {
            Sprite::Sprite* sprite = layer.sprites[j];
            const int node = layer.nodes[j];
            if (sprite != nullptr && node >= 0) {
                sprite->DrawSimple(node, -1.0f, position, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, context, -1.0f, -1.0f,
                                   -1.0f, nullptr, 0);
            }
        }
    }
}

int CmnBg::IsLayerEnabled(int layer) const {
    if (layer < 0 || layer >= kLayerCount) {
        return 0;
    }
    return m_layers[layer].enabled;
}

int CmnBg::IsPlaying() const {
    if (m_kind == kNone) {
        return 0;
    }
    const Layer& layer = m_layers[0];
    for (int i = 0; i < kSpriteCount; ++i) {
        const Sprite::Sprite* sprite = layer.sprites[i];
        if (sprite != nullptr && sprite->IsRunning()) {
            return 1;
        }
    }
    return 0;
}

float CmnBg::GetFrame(int layer, int sprite) const {
    if (layer < 0 || layer >= kLayerCount || sprite < 0 || sprite >= kSpriteCount) {
        return 0.0f;
    }
    if (m_layers[layer].sprites[0] == nullptr) {
        return 0.0f;
    }
    return m_layers[layer].sprites[0]->GetFrameFloat();
}

int CmnBg::GetNode(int layer, int sprite) const {
    if (layer < 0 || layer >= kLayerCount || sprite < 0 || sprite >= kSpriteCount) {
        return -1;
    }
    return m_layers[layer].nodes[sprite];
}

int CmnBg::Setup() {
    if (m_kind == kNone || m_layers[0].textures != nullptr) {
        return 1;
    }
    if (!Battle::AreCharacterFilesReady(&m_files)) {
        return 0;
    }
    for (int i = 0; i < kLayerCount; ++i) {
        const void* textures = Battle::GetLoadedCharacterFile(&m_files, i + kLayerCount);
        if (textures == nullptr) {
            continue;
        }
        const void* sprites = Battle::GetLoadedCharacterFile(&m_files, i);
        if (sprites == nullptr) {
            continue;
        }
        Layer& layer = m_layers[i];
        layer.textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, static_cast<void*>(nullptr));
        layer.textures->Create(textures, 3, 0);
        Battle::ResetCharacterFile(&m_files, i + kLayerCount);
        layer.container = Eva::IEmSpriteContainer::Instantiate(
            nullptr, -1, nullptr, static_cast<const Eva::EMS_HEADER*>(sprites), layer.textures);
        const int count = layer.container->GetNodeCount();
        for (int j = 0; count > j && j < kSpriteCount; ++j) {
            Sprite::Sprite* sprite = XG_NEW Sprite::Sprite();
            sprite->Bind(layer.container, layer.textures);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            layer.sprites[j] = sprite;
            // The second layer starts without nodes.
            if (i != 1) {
                layer.nodes[j] = j;
            }
        }
    }
    return 1;
}

void CmnBg::Finalize() {
    if (m_kind == kNone) {
        return;
    }
    m_kind = kNone;
    for (int i = 0; i < kLayerCount; ++i) {
        Layer& layer = m_layers[i];
        for (int j = 0; j < kSpriteCount; ++j) {
            if (layer.sprites[j] != nullptr) {
                delete layer.sprites[j];
                layer.sprites[j] = nullptr;
            }
        }
        if (layer.container != nullptr) {
            layer.container->Uninstantiate();
            layer.container = nullptr;
        }
        if (layer.textures != nullptr) {
            layer.textures->Uninstantiate();
            layer.textures = nullptr;
        }
    }
    Battle::ReleaseCharacterFiles(&m_files);
}

void CmnBg::SetLayerEnabled(int layer, int enabled) {
    if (layer < 0 || layer >= kLayerCount) {
        return;
    }
    Layer& target = m_layers[layer];
    target.enabled = enabled;
    for (int i = 0; i < kSpriteCount; ++i) {
        Sprite::Sprite* sprite = target.sprites[i];
        if (sprite != nullptr) {
            sprite->SetPaused(!enabled);
            sprite->SetVisible(enabled);
        }
    }
}

void CmnBg::SetFrame(int layer, float frame, int sprite) {
    if (layer < 0 || layer >= kLayerCount) {
        return;
    }
    Layer& target = m_layers[layer];
    if (sprite >= 0 && sprite < kSpriteCount) {
        if (target.sprites[sprite] != nullptr) {
            target.sprites[sprite]->SetFrame(frame);
        }
    } else {
        for (int i = 0; i < kSpriteCount; ++i) {
            if (target.sprites[i] != nullptr) {
                target.sprites[i]->SetFrame(frame);
            }
        }
    }
}

void CmnBg::SetNode(int layer, int sprite, int node) {
    if (layer < 0 || layer >= kLayerCount || sprite < 0 || sprite >= kSpriteCount) {
        return;
    }
    m_layers[layer].nodes[sprite] = node;
}

void CmnBg::Play() {
    if (m_kind == kNone) {
        return;
    }
    for (int i = 0; i < kLayerCount; ++i) {
        if (!m_layers[i].enabled) {
            continue;
        }
        for (int j = 0; j < kSpriteCount; ++j) {
            Sprite::Sprite* sprite = m_layers[i].sprites[j];
            if (sprite != nullptr) {
                sprite->SetVisible(1);
                sprite->SetPaused(0);
                sprite->SetFrame(0.0f);
            }
        }
    }
}

void CmnBg::Load(int kind) {
    if (kind < 0 || kind >= kKindCount) {
        return;
    }
    if (kind == m_kind) {
        return;
    }
    Finalize();
    m_kind = kind;
    for (int i = 0; i < kFileCount; ++i) {
        const char* path = s_files[m_kind][i];
        if (path != nullptr) {
            Battle::SetCharacterFile(&m_files, i, path, 1, 0x80);
        }
    }
    Battle::RequestCharacterFiles(&m_files);
}

void CmnBg::Update(float) {
    if (m_kind == kNone) {
        return;
    }
    for (int i = 0; i < kLayerCount; ++i) {
        const Layer& layer = m_layers[i];
        if (!layer.enabled) {
            continue;
        }
        for (int j = 0; j < kSpriteCount; ++j) {
            Sprite::Sprite* sprite = layer.sprites[j];
            if (sprite != nullptr && layer.nodes[j] >= 0) {
                sprite->UpdateFrame();
            }
        }
    }
}
}}}  // namespace XG::Game::Menu
