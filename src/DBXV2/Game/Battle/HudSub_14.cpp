#include "XG/Heap.h"
#include "Game/Battle/HudSub_14.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Game/Sprite/System.h"
#include <string.h>
#include <string>

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>::basic_string(const wchar_t*);  // 0x1401ca950
}

namespace XG { namespace Game {
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
std::wstring sub_1402aad60(const std::string& text);  // converts to wide characters

namespace Battle {

// GUESS: view of the battle system. Only its file table is used.
struct HudSub_14Battle {
    unsigned char m_unknown0000[0xe948];
    CharacterFileTable m_filese948;
};
extern HudSub_14Battle* g_1415681c0;
const Common::Message::MsgData* sub_14019e910(CharacterFileTable* table, unsigned int index);  // a loaded file

enum { kFileMessage = 0x181 };

static inline const wchar_t* GetText(HudSub_14Battle* battle, const wchar_t* name) {
    const Common::Message::MsgData* message = sub_14019e910(&battle->m_filese948, kFileMessage);
    return message != nullptr ? Common::Message::MsgData::ResolveTextW(message, name, 0) : L"";
}

HudSub_14::HudSub_14() {
    memset(m_sprites08, 0, sizeof(m_sprites08));
    memset(m_parts38, 0, sizeof(m_parts38));
    Release();
    SetupTexts();
    m_is_ending00 = 0;
    m_parts38[0] = 0;
    m_parts38[1] = 1;
    m_parts38[2] = 2;
    m_parts38[3] = 3;
    m_parts38[4] = 4;
    m_parts38[5] = 5;
    m_parts38[6] = -1;
    m_parts38[7] = -1;
    m_parts38[8] = -1;
    SetupTexts();
}

HudSub_14::~HudSub_14() {
    Release();
}

void HudSub_14::DrawTexts(Eva::EmDrawContext* context) {
    if (m_title60.IsReady()) m_title60.Draw(context);
    for (int i = 0; i < kLines; ++i) {
        if (m_linesd0[i].IsReady()) m_linesd0[i].Draw(context);
    }
}

void HudSub_14::DrawSprites() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites08[i] == nullptr || m_parts38[i] < 0) continue;
        m_sprites08[i]->DrawSimple(m_parts38[i], -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f,
                                   -1.0f, -1.0f, nullptr, 0);
    }
}

void HudSub_14::Release() {
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites08[i] != nullptr) {
            delete m_sprites08[i];
            m_sprites08[i] = nullptr;
        }
    }
    if (m_title60.IsReady()) m_title60.Release();
    for (int i = 0; i < kLines; ++i) {
        if (m_linesd0[i].IsReady()) m_linesd0[i].Release();
    }
}

int HudSub_14::IsFinished() {
    if (m_sprites08[kSpriteTitlePlace] != nullptr && m_sprites08[kSpriteTitlePlace]->GetFrameFloat() >= 149.0f) {
        return 1;
    }
    return 0;
}

void HudSub_14::Reset() {
    SetupTexts();
}

void HudSub_14::Show() {
    for (int i = 0; i < kSprites; ++i) {
        m_sprites08[i]->SetFrame(0.0f);
        m_sprites08[i]->SetPaused(0);
        m_sprites08[i]->SetVisible(1);
    }
    if (m_title60.IsReady()) m_title60.SetVisible(1);
    for (int i = 0; i < kLines; ++i) {
        if (m_linesd0[i].IsReady()) m_linesd0[i].SetVisible(1);
    }
}

void HudSub_14::Hide() {
    for (int i = 0; i < kSprites; ++i) {
        m_sprites08[i]->SetFrame(0.0f);
        m_sprites08[i]->SetPaused(1);
        m_sprites08[i]->SetVisible(0);
    }
    if (m_title60.IsReady()) m_title60.SetVisible(0);
    for (int i = 0; i < kLines; ++i) {
        if (m_linesd0[i].IsReady()) m_linesd0[i].SetVisible(0);
    }
}

void HudSub_14::SetLine(int index, const char* name) {
    if (static_cast<unsigned int>(index) >= kLines) return;
    m_linesd0[index].SetAlign(0, 1);
    HudSub_14Battle* battle = g_1415681c0;
    std::wstring key = sub_1402aad60(name);
    if (key.size() > 0) {
        const Common::Message::MsgData* message = sub_14019e910(&battle->m_filese948, kFileMessage);
        std::wstring text(message != nullptr ? Common::Message::MsgData::ResolveTextW(message, key.c_str(), 0) : L"");
        m_linesd0[index].SetHtmlText(text.c_str(), 1);
    }
}

void HudSub_14::SetSprite(int index, void* provider, void* auxiliary) {
    if (m_sprites08[index] != nullptr) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites08[index] = sprite;
}

void HudSub_14::Update() {
    float frame = -1.0f;
    if (m_sprites08[kSpriteTitlePlace] != nullptr) frame = m_sprites08[kSpriteTitlePlace]->GetFrameFloat();
    if (!m_is_ending00 && frame > 99.0f) {
        for (int i = 0; i < kSprites; ++i) {
            if (m_sprites08[i] != nullptr) m_sprites08[i]->SetFrame(50.0f);
        }
    }
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites08[i] != nullptr) m_sprites08[i]->UpdateFrame();
    }
    if (m_title60.IsReady()) {
        const Sprite::Sprite* sprite = m_sprites08[kSpriteTitle];
        const int part = m_parts38[kSpriteTitle];
        const Sprite::Sprite* place = m_sprites08[kSpriteTitlePlace];
        const int place_part = m_parts38[kSpriteTitlePlace];
        const float place_frame = sprite->GetFrameFloat();
        Eva::EmVector position;
        Eva::EmVector scale;
        Sprite::sub_140365d00(&position, nullptr, &scale, nullptr, place, place_part, place_frame, place_frame,
                              place_frame, 0);
        m_title60.PlaceHtml(sprite, part, position, 1.0f, scale, 1);
    }
    for (int i = 0; i < kLines; ++i) {
        if (!m_linesd0[i].IsReady()) continue;
        const Sprite::Sprite* place = m_sprites08[kSpriteLinePlace + i];
        const Sprite::Sprite* sprite = m_sprites08[kSpriteLine];
        const int part = m_parts38[kSpriteLine];
        const int place_part = m_parts38[kSpriteLinePlace + i];
        const float place_frame = place->GetFrameFloat();
        Eva::EmVector position;
        Eva::EmColor color;
        Eva::EmVector scale;
        Sprite::sub_140365d00(&position, &color, &scale, nullptr, sprite, place_part, place_frame, place_frame,
                              place_frame, 0);
        m_linesd0[i].PlaceHtml(sprite, part, position, color.a, scale, 1);
    }
}

void HudSub_14::SetupTexts() {
    if (m_title60.IsReady()) {
        m_title60.SetAlign(1, 2);
        std::wstring text(L"<font color=\"");
        wchar_t color[128];
        sub_1402ab5d0(color, 128, L"%02x%02x%02x", 255, 255, 0);
        text += color;
        text += L"\">";
        text += GetText(g_1415681c0, L"RES_STR_29_000");
        text += L"</font>";
        m_title60.SetHtmlText(text.c_str(), 1);
    } else {
        std::wstring text(L"<font color=\"");
        wchar_t color[128];
        sub_1402ab5d0(color, 128, L"%02x%02x%02x", 255, 255, 0);
        text += color;
        text += L"\">";
        text += GetText(g_1415681c0, L"RES_STR_29_000");
        text += L"</font>";
        m_title60.InitHtml(text.c_str(), 1, 1, 2, 2048.0f, 32.0f, 1, 0, 0);
    }
    m_title60.SetVisible(0);
    for (int i = 0; i < kLines; ++i) {
        if (m_linesd0[i].IsReady()) {
            m_linesd0[i].SetAlign(0, 1);
            m_linesd0[i].SetHtmlText(L"", 1);
        } else {
            m_linesd0[i].InitHtml(L"", 1, 0, 1, 2048.0f, 32.0f, 1, 0, 0);
        }
        m_linesd0[i].SetVisible(0);
    }
}
}}}  // namespace XG::Game::Battle
