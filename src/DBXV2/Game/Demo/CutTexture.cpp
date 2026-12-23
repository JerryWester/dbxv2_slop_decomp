#include "Game/Demo/CutTexture.h"

#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "GE/Resource.h"
#include "GE/Device.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Demo/CutEffector.h"
#include "Game/Demo/FileName.h"

// The game calls these two; other files hold their bodies.
extern template std::string& std::string::assign(const char*);  // 0x1400bcc50
extern template std::string::~basic_string();                   // 0x140020520

namespace XG {
namespace Game {
namespace Demo {

// Views of the system and the player, for the state of the cutscene.
struct CutTextureClock {
    unsigned char m_pad00[0x20];
    int m_cut;
};
struct CutTexturePlayer {
    CutTextureClock* GetClock() const { return m_clock; }

    unsigned char m_pad00[0x80];
    CutTextureClock* m_clock;
};
struct CutTextureSystem {
    const CutTextureClock* GetClock() const { return m_player != nullptr ? m_player->GetClock() : nullptr; }

    unsigned char m_pad00[0x18];
    CutTexturePlayer* m_player;
};
extern CutTextureSystem* g_1415681e0;

inline void CutTextureResource::Release() {
    if (m_file != nullptr) {
        Common::ReleaseFile(m_file);
        m_file = nullptr;
    }
    if (m_textures != nullptr) {
        m_textures->Uninstantiate();
        m_textures = nullptr;
    }
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool != nullptr) {
        pool->SafeRemove(m_sampler);
    }
}

inline void CutTextureResource::Create() {
    if (m_textures != nullptr) {
        return;
    }
    if (m_file != nullptr) {
        const void* data = m_file->GetData();
        if (data != nullptr) {
            m_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
            m_textures->Create(data, 0, 0);
            Common::ReleaseFile(m_file);
            m_file = nullptr;
        }
    }
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool != nullptr) {
        GE::SamplerCreationDesc desc;
        desc.address_u = 3;
        desc.address_v = 3;
        desc.filter_min = 2;
        desc.filter_mag = 2;
        desc.filter_mip = 2;
        m_sampler = pool->CreateAddSampler(desc);
    }
}

inline void SetPriority(Eva::EmGeDeviceContext* device) {
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(0);
    device->ApplyPriority();
}

inline void SetTexture(Eva::EmDrawContext* context, const Eva::EmTextureContainer* textures, int index,
                       unsigned int sampler) {
    textures->SetTexture(context, 0, index);
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool != nullptr) {
        pool->SetSampler(context, static_cast<GE::ShaderStage>(4), 0, sampler);
    }
}

CutTexture::CutTexture() : m_width(1280.0f), m_height(720.0f) {}

int CutTexture::IsLoaded() const {
    if (m_resource.m_file != nullptr && m_resource.m_file->IsLoaded() == 0) {
        return 0;
    }
    return 1;
}

void CutTexture::Request(const FileHeader* file) {
    if (file == nullptr) {
        return;
    }
    const FileRecord* record = static_cast<const FileRecord*>(file->GetSection30());
    if (record == nullptr) {
        return;
    }
    const char* name = GetName38(record, reinterpret_cast<const char*>(file));
    if (name != nullptr) {
        std::string path("data/demo/EMB/", 14);
        path += name;
        path += ".emb";
        if (m_resource.m_file == nullptr) {
            m_resource.m_file = Common::RequestFile(path.c_str(), 1, 0x80);
        }
    }
}

void CutTexture::Release() {
    m_resource.Release();
    Clear();
}

CutTexture::~CutTexture() {
    Release();
}

void CutTexture::Add(const char* name, const CutTextureDraw& draw) {
    const CutTextureClock* clock = g_1415681e0->GetClock();
    const int cut = clock != nullptr ? clock->m_cut : 0;
    CutTextureItem item;
    item.m_name = name != nullptr ? name : "";
    item.m_draw.m_index = draw.m_index;
    item.m_draw.m_type = draw.m_type;
    item.m_draw.m_position = draw.m_position;
    item.m_draw.m_uv = draw.m_uv;
    item.m_draw.m_color = draw.m_color;
    item.m_draw.m_scaleX = draw.m_scaleX;
    item.m_draw.m_scaleY = draw.m_scaleY;
    item.m_draw.m_mode = draw.m_mode;
    item.m_draw.m_restFrames = draw.m_restFrames;
    item.m_cut = cut;
    item.m_isOver = 0;
    m_items.push_back(item);
}

void CutTexture::Draw(Eva::EmDrawContext* context) {
    for (auto& item : m_items) {
        if (m_resource.Has(item.m_draw.m_index)) {
            switch (item.m_draw.m_type) {
            case CutTextureDraw::TYPE_FULL_SCREEN:
                DrawFullScreen(context, item.m_draw);
                break;
            case CutTextureDraw::TYPE_PICTURE:
                DrawPicture(context, item.m_draw);
                break;
            }
        }
    }
}

void CutTexture::Create() {
    m_resource.Create();
    Clear();
}

void CutTexture::Update(float seconds) {
    for (auto& item : m_items) {
        if (m_resource.Has(item.m_draw.m_index)) {
            switch (item.m_draw.m_mode) {
            case CutTextureDraw::MODE_TIME:
                if (item.m_draw.m_restFrames > 0.0f) {
                    item.m_draw.m_restFrames -= seconds * 60.0f;
                    continue;
                }
                break;
            case CutTextureDraw::MODE_CUT: {
                const CutTextureClock* clock = g_1415681e0->GetClock();
                if (clock == nullptr || item.m_cut == clock->m_cut) {
                    continue;
                }
                break;
            }
            }
        }
        item.m_isOver = 1;
    }
    std::list<CutTextureItem>::iterator it = m_items.begin();
    const std::list<CutTextureItem>::iterator end = m_items.end();
    while (it != end) {
        if (it->m_isOver != 0) {
            it->m_effects.clear();
            it = m_items.erase(it);
        } else {
            ++it;
        }
    }
}

void CutTexture::Clear() {
    for (auto& item : m_items) {
        item.m_effects.clear();
    }
    m_items.clear();
}

void CutTexture::DrawPicture(Eva::EmDrawContext* context, const CutTextureDraw& draw) {
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmTextureContainer* textures = m_resource.m_textures;
    const int index = draw.m_index;
    const unsigned int sampler = m_resource.m_sampler;
    device->PushPriority();
    SetPriority(device);
    SetStates(device);
    float width = 0.0f;
    float height = 0.0f;
    const Eva::EmTexture* texture = textures->GetTexture(index);
    if (texture != nullptr) {
        unsigned int pixelWidth = 0;
        unsigned int pixelHeight = 0;
        texture->GetPixelSize(&pixelWidth, &pixelHeight);
        width = static_cast<float>(pixelWidth) * draw.m_scaleX;
        height = static_cast<float>(pixelHeight) * draw.m_scaleY;
    }
    {
        Eva::EmRectFloat rect(draw.m_position.x, draw.m_position.y, draw.m_position.x + width,
                              draw.m_position.y + height);
        Eva::EmRectColor color(draw.m_color, draw.m_color, draw.m_color, draw.m_color);
        const float scaleX = static_cast<float>(framework->DoGetScreenInfo(0)->client_width) / m_width;
        const float scaleY = static_cast<float>(framework->DoGetScreenInfo(0)->client_height) / m_height;
        rect.left *= scaleX;
        rect.right *= scaleX;
        rect.top *= scaleY;
        rect.bottom *= scaleY;
        SetTexture(context, textures, index, sampler);
        Eva::EmDrawUtil::DrawFillRect2D(context, rect, draw.m_uv, color, 0.0f);
    }
    device->PopPriority();
}

void CutTexture::DrawFullScreen(Eva::EmDrawContext* context, const CutTextureDraw& draw) {
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Eva::EmTextureContainer* textures = m_resource.m_textures;
    const int index = draw.m_index;
    const unsigned int sampler = m_resource.m_sampler;
    device->PushPriority();
    SetPriority(device);
    SetStates(device);
    Eva::EmRectColor color(draw.m_color, draw.m_color, draw.m_color, draw.m_color);
    Eva::EmRectFloat rect(0.0f, 0.0f, static_cast<float>(framework->DoGetScreenInfo(0)->client_width),
                          static_cast<float>(framework->DoGetScreenInfo(0)->client_height));
    SetTexture(context, textures, index, sampler);
    Eva::EmDrawUtil::DrawFillRect2D(context, rect, draw.m_uv, color, 0.0f);
    device->PopPriority();
}

void CutTexture::SetStates(Eva::EmGeDeviceContext* device) {
    device->SetZBufferState(1, 1);
    device->SetZTestFunc(static_cast<Eva::EmCmpType>(8));
    device->SetAlphaTestState(1);
    device->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    GE::Blend blend = {0x06250625};
    device->SetBlendState(0, blend);
    device->SetBlendState(1, blend);
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
