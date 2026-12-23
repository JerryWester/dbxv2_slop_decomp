#include "XG/Heap.h"
#include "Game/Battle/HudSub_20.h"
#include "Game/Common/Message/File.h"
#include <string.h>
#include <string>

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
}

namespace XG { namespace Game {
std::wstring sub_140616c30(const wchar_t* text, int value);  // meaning open
const wchar_t* sub_1402e5260(const wchar_t* text, int first, int second, int third, int fourth);

namespace Battle {

static const char* s_names[] = {"BHD_DKY_000_00", "BHD_DKY_000_01", "BHD_DKY_000_02"};

inline void HudSub_20::Release() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites00[i] != nullptr) {
            delete m_sprites00[i];
            m_sprites00[i] = nullptr;
        }
    }
}

HudSub_20::HudSub_20()
    : m_message228(nullptr), m_kind230(-1), m_phase234(-1), m_text238(-1), m_value23c(0.0f), m_unk240(-1),
      m_unk244(0) {
    memset(m_sprites00, 0, sizeof(m_sprites00));
    memset(m_parts90, 0, sizeof(m_parts90));
    Release();
    Reset();
    memset(m_parts90, -1, sizeof(m_parts90));
}

HudSub_20::~HudSub_20() {
    Release();
}

void HudSub_20::SetupTexts(int value) {
    if (m_message228 == nullptr) return;
    for (int i = 0; i < 3u; ++i) {
        HudText* text = &m_textsd8[i];
        if (text == nullptr) continue;
        text->Release();
        const wchar_t* message =
            reinterpret_cast<const wchar_t*>(Common::Message::MsgData::ResolveTextA(m_message228, s_names[i], 0));
        if (message != nullptr) {
            std::wstring buffer = sub_140616c30(message, value);
            buffer = sub_1402e5260(message, 24, 0, -1, -1);
            text->Init(buffer.c_str(), 0, 1, 1, 640.0f, 64.0f, 1, 1, 0);
        } else {
            text->InitHtml(L"Unknown Message", 0, 1, 1, 640.0f, 64.0f, 1, 1, 0);
        }
    }
}

void HudSub_20::DrawCurrentText(Eva::EmDrawContext* ctx) {
    if (m_text238 != -1) m_textsd8[m_text238].Draw(ctx);
}

void HudSub_20::DrawSprites() {
    for (__int64 i = 0; i < kSprites; ++i) {
        if (m_sprites00[i] != nullptr) {
            m_sprites00[i]->DrawSimple(m_parts90[i], -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr,
                                       -1.0f, -1.0f, -1.0f, nullptr, 0);
        }
    }
}

int HudSub_20::GetKind() {
    return m_kind230;
}

float HudSub_20::GetPhaseFrame(int phase) {
    switch (phase) {
    case kPhaseOpen:
        return 50.0f;
    case kPhaseShort:
        return 130.0f;
    case kPhaseNoText:
        return 150.0f;
    case kPhaseEnd:
        return 24.0f;
    }
    return 0.0f;
}

int HudSub_20::GetPhase() {
    return m_phase234;
}

int HudSub_20::IsPhaseFinished() {
    Sprite::Sprite* sprite = m_sprites00[m_kind230 * kPhases + m_phase234];
    if (sprite != nullptr && m_phase234 != -1) {
        const float frame = sprite->GetFrameFloat();
        switch (m_phase234) {
        case kPhaseOpen:
            return frame >= 50.0f;
        case kPhaseShort:
            return frame >= 181.0f;
        case kPhaseNoText:
            return frame >= 150.0f;
        case kPhaseEnd:
            return frame >= 206.0f;
        }
    }
    return 1;
}

void HudSub_20::Play(int kind, int phase) {
    if (static_cast<unsigned int>(kind) > kKinds - 1) return;
    if (static_cast<unsigned int>(phase) > kPhases - 1) return;
    float frame = 0.0f;
    m_kind230 = kind;
    m_phase234 = phase;
    for (int i = 0; i < kKinds; ++i) {
        for (int j = 0; j < kPhases; ++j) {
            Sprite::Sprite* sprite = m_sprites00[i * kPhases + j];
            if (sprite != nullptr) {
                sprite->SetFrame(0.0f);
                sprite->SetPaused(1);
                sprite->SetVisible(0);
            }
        }
    }
    const int index = kind * kPhases + phase;
    if (static_cast<unsigned int>(index) > kSprites - 1) return;
    Sprite::Sprite* sprite = m_sprites00[index];
    if (sprite == nullptr) return;
    switch (phase) {
    case kPhaseOpen:
        frame = 0.0f;
        break;
    case kPhaseShort:
        frame = 51.0f;
        break;
    case kPhaseNoText:
        frame = 0.0f;
        break;
    case kPhaseEnd:
        frame = 182.0f;
        break;
    default:
        frame = -1.0f;
        break;
    }
    m_value23c = 0.0f;
    sprite->SetFrame(frame);
    sprite->SetPaused(0);
    sprite->SetVisible(1);
    m_text238 = kind;
    for (int i = 0; i < kKinds; ++i) {
        m_textsd8[i].SetVisible(phase != kPhaseNoText && i == m_text238);
    }
}

void HudSub_20::Stop() {
    m_kind230 = -1;
    m_phase234 = -1;
    for (int i = 0; i < kKinds; ++i) {
        for (int j = 0; j < kPhases; ++j) {
            Sprite::Sprite* sprite = m_sprites00[i * kPhases + j];
            if (sprite != nullptr) {
                sprite->SetFrame(0.0f);
                sprite->SetPaused(1);
                sprite->SetVisible(0);
            }
        }
    }
    m_value23c = 0.0f;
}

void HudSub_20::Reset() {
    m_unk244 = 0;
    m_kind230 = -1;
    m_phase234 = -1;
}

void HudSub_20::SetValue23c(float value) {
    m_value23c = value;
}

void HudSub_20::SetSprite(int index, void* provider, void* auxiliary, int part) {
    if (m_sprites00[index] != nullptr || part < 0) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites00[index] = sprite;
    m_parts90[index] = part;
}

void HudSub_20::SetMessage(const Common::Message::MsgData* message) {
    if (message != nullptr) m_message228 = message;
}
}}}  // namespace XG::Game::Battle
