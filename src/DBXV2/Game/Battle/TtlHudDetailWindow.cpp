#include "XG/Heap.h"
#include "Game/Battle/TtlHudDetailWindow.h"

#include "Eva/EmSprite.h"
#include "Game/Common/TtlSoundUtil.h"

namespace XG {
namespace Game {
namespace Battle {

// The texts of the menus, Menu::MenuSub5E0. Only declared.
struct DetailTexts {
    const wchar_t* sub_140677f70(int id, int detail);
    const wchar_t* sub_140678010(int id);
    const wchar_t* sub_140678bc0(int id, int detail);
    const wchar_t* sub_140678c80(int id);
};
struct DetailMenu {
    DetailTexts* sub_140668cb0();
};
extern DetailMenu* g_1415681d0;

namespace {
enum { CUE_ENTRY_0 = 0x24, CUE_ENTRY_1 = 0x25 };

const float FRAME_OPEN = 5.0f;
const float FRAME_CLOSE = 100.0f;
const float FRAME_CLOSED = 105.0f;
const float TEXT_WIDTH = 632.0f;
}  // namespace

TtlHudDetailWindow::TtlHudDetailWindow()
    : m_setup08(0),
      m_is_open0c(0),
      m_has_texts10(0),
      m_state14(STATE_CLOSED),
      m_icon60(-1.0f),
      m_close_request2d8(0) {
    for (Sprite::Sprite*& sprite : m_sprites18) sprite = nullptr;
    Release();
    Reset();
}

TtlHudDetailWindow::~TtlHudDetailWindow() {
    Release();
}

void TtlHudDetailWindow::Close() {
    Sprite::Sprite* window = m_sprites18[PART_WINDOW];
    if (window == nullptr) return;
    Sprite::Sprite* name = m_sprites18[PART_NAME];
    if (name == nullptr) return;
    window->SetPaused(1);
    window->SetVisible(0);
    name->SetPaused(1);
    m_name_texta8.SetVisible(0);
    for (int i = 0; i < LINE_COUNT; ++i) {
        Sprite::Sprite* sprite = m_sprites18[PART_LINE + i];
        if (sprite != nullptr && m_nodes48[PART_LINE + i] >= 0) sprite->SetPaused(1);
        m_line_texts118[i].SetVisible(0);
    }
    m_state14 = STATE_CLOSED;
    m_is_open0c = 0;
}

void TtlHudDetailWindow::DrawTexts(Eva::EmDrawContext* context) {
    if (m_state14 == STATE_CLOSED) return;
    m_name_texta8.Draw(context);
    for (int i = 0; i < LINE_COUNT; ++i) {
        if (m_nodes48[PART_LINE + i] >= 0) m_line_texts118[i].Draw(context);
    }
}

void TtlHudDetailWindow::Draw() {
    if (m_state14 == STATE_CLOSED) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_nodes48[i] < 0 || m_sprites18[i] == nullptr) continue;
        float icon = -1.0f;
        if (i == PART_WINDOW) icon = m_icon60;
        m_sprites18[i]->DrawSimple(m_nodes48[i], -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, icon, -1.0f, -1.0f, nullptr, 0);
    }
}

void TtlHudDetailWindow::Release() {
    if (m_name_texta8.IsReady()) m_name_texta8.Release();
    for (HudText& text : m_line_texts118) {
        if (text.IsReady()) text.Release();
    }
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_sprites18[i] != nullptr) {
            delete m_sprites18[i];
            m_sprites18[i] = nullptr;
        }
    }
    m_setup08 = 0;
}

void TtlHudDetailWindow::ShowEntry1(int id, int detail, int icon) {
    DetailTexts* texts = g_1415681d0->sub_140668cb0();
    const wchar_t* name = texts->sub_140678c80(id);
    const wchar_t* text = texts->sub_140678bc0(id, detail);
    Open(name, text);
    m_icon60 = icon == 0 ? 0.0f : 1.0f;
    Menu::sub_1408a4a70(CUE_ENTRY_1);
}

void TtlHudDetailWindow::ShowEntry0(int id, int detail, int icon) {
    DetailTexts* texts = g_1415681d0->sub_140668cb0();
    const wchar_t* name = texts->sub_140678010(id);
    const wchar_t* text = texts->sub_140677f70(id, detail);
    Open(name, text);
    m_icon60 = icon == 0 ? 0.0f : 1.0f;
    Menu::sub_1408a4a70(CUE_ENTRY_0);
}

void TtlHudDetailWindow::RequestClose() {
    if (m_state14 != STATE_CLOSE && m_state14 != STATE_CLOSED) m_close_request2d8 = 1;
}

void TtlHudDetailWindow::Reset() {
    m_is_open0c = 0;
    m_has_texts10 = 0;
    m_state14 = STATE_CLOSED;
    m_icon60 = -1.0f;
    m_name68 = L"";
    m_detail88 = L"";
}

void TtlHudDetailWindow::Setup(void* provider, void* auxiliary) {
    static const int s_nodes[PART_COUNT] = {12, 13, 14, 15, 16, 17};
    if (m_setup08) return;
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_sprites18[i] == nullptr) {
            Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
            sprite->Bind(provider, auxiliary);
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
            sprite->SetVisible(0);
            m_sprites18[i] = sprite;
        }
        m_nodes48[i] = s_nodes[i];
    }
    m_setup08 = 1;
}

void TtlHudDetailWindow::Update(float) {
    if (m_state14 == STATE_CLOSED && !m_is_open0c) return;
    UpdateState();
    for (int i = 0; i < PART_COUNT; ++i) {
        if (m_nodes48[i] >= 0) m_sprites18[i]->UpdateFrame();
    }
    m_name_texta8.Place(m_sprites18[PART_NAME], m_nodes48[PART_NAME], Eva::EmMathConst::vZero, 1.0f, Eva::EmMathConst::vOne, 1);
    for (int i = 0; i < LINE_COUNT; ++i) {
        const int node = m_nodes48[PART_LINE + i];
        if (node >= 0) {
            m_line_texts118[i].Place(m_sprites18[PART_LINE + i], node, Eva::EmMathConst::vZero, 1.0f, Eva::EmMathConst::vOne, 1);
        }
    }
}

void TtlHudDetailWindow::Open(const wchar_t* name, const wchar_t* detail) {
    Sprite::Sprite* window = m_sprites18[PART_WINDOW];
    Sprite::Sprite* name_place = m_sprites18[PART_NAME];
    if (window != nullptr && name_place != nullptr && m_sprites18[PART_LINE] != nullptr) {
        m_is_open0c = 1;
        m_has_texts10 = 1;
        m_state14 = STATE_OPEN;
        m_icon60 = -1.0f;
        m_name68 = name != nullptr ? name : L"-";
        m_detail88 = detail != nullptr ? detail : L"-";
        window->SetFrame(0.0f);
        window->SetVisible(1);
        window->SetPaused(0);
        m_name_texta8.SetVisible(0);
        name_place->SetFrame(0.0f);
        name_place->SetPaused(0);
        for (int i = 0; i < LINE_COUNT; ++i) {
            m_line_texts118[i].SetVisible(0);
            Sprite::Sprite* sprite = m_sprites18[PART_LINE + i];
            if (sprite != nullptr) {
                sprite->SetFrame(0.0f);
                sprite->SetPaused(0);
            }
        }
        UpdateTexts();
    } else {
        m_is_open0c = 0;
        m_state14 = STATE_CLOSED;
        m_name68 = L"-";
        m_detail88 = L"-";
        for (Sprite::Sprite* sprite : m_sprites18) {
            if (sprite != nullptr) {
                sprite->SetFrame(0.0f);
                sprite->SetPaused(1);
                sprite->SetVisible(0);
            }
        }
    }
}

// The description has up to four lines.
void TtlHudDetailWindow::UpdateTexts() {
    if (!m_has_texts10) return;
    if (m_name_texta8.IsReady()) {
        m_name_texta8.SetText(m_name68.c_str(), 1);
    } else {
        m_name_texta8.Init(m_name68.c_str(), 1, 1, 2, TEXT_WIDTH, 64.0f, 1, 1, 0);
    }
    m_name_texta8.SetVisible(1);
    std::vector<std::wstring> lines;
    Split(&lines, m_detail88, L"\n");
    const int count = lines.size() > LINE_COUNT ? LINE_COUNT : static_cast<int>(lines.size());
    for (int i = 0; i < count; ++i) {
        if (m_nodes48[PART_LINE + i] < 0) break;
        HudText& text = m_line_texts118[i];
        if (text.IsReady()) {
            text.SetText(lines.at(i).c_str(), 1);
        } else {
            text.Init(lines.at(i).c_str(), 0, 0, 0, TEXT_WIDTH, 72.0f, 1, 1, 0);
        }
        text.SetVisible(1);
    }
}

void TtlHudDetailWindow::Split(std::vector<std::wstring>* lines, const std::wstring& text, const std::wstring& separator) {
    lines->clear();
    size_t start = 0;
    do {
        const size_t end = text.find(separator, start);
        if (end == std::wstring::npos) {
            const std::wstring line = text.substr(start);
            lines->push_back(line);
            return;
        }
        const size_t length = end - start;
        const std::wstring line = text.substr(start, length);
        lines->push_back(line);
        start = end + separator.size();
    } while (start < std::wstring::npos);
}

void TtlHudDetailWindow::UpdateState() {
    Sprite::Sprite* window = m_sprites18[PART_WINDOW];
    Sprite::Sprite* name = m_sprites18[PART_NAME];
    if (window == nullptr || name == nullptr || m_sprites18[PART_LINE] == nullptr) return;
    const float frame = window->GetFrameFloat();
    switch (m_state14) {
        case STATE_OPEN:
            if (frame >= FRAME_OPEN) {
                window->SetPaused(1);
                window->SetFrame(FRAME_OPEN);
                name->SetPaused(1);
                name->SetFrame(FRAME_OPEN);
                for (int i = 0; i < LINE_COUNT; ++i) {
                    Sprite::Sprite* sprite = m_sprites18[PART_LINE + i];
                    if (sprite != nullptr && m_nodes48[PART_LINE + i] >= 0) {
                        sprite->SetPaused(1);
                        sprite->SetFrame(FRAME_OPEN);
                    }
                }
                m_state14 = STATE_SHOWN;
            }
            break;
        case STATE_SHOWN:
            if (m_close_request2d8) {
                window->SetPaused(0);
                window->SetFrame(FRAME_CLOSE);
                name->SetPaused(0);
                name->SetFrame(FRAME_CLOSE);
                for (int i = 0; i < LINE_COUNT; ++i) {
                    Sprite::Sprite* sprite = m_sprites18[PART_LINE + i];
                    if (sprite != nullptr && m_nodes48[PART_LINE + i] >= 0) {
                        sprite->SetPaused(0);
                        sprite->SetFrame(FRAME_CLOSE);
                    }
                }
                m_state14 = STATE_CLOSE;
                m_close_request2d8 = 0;
            }
            break;
        case STATE_CLOSE:
            window->SetPaused(0);
            name->SetPaused(0);
            for (int i = 0; i < LINE_COUNT; ++i) {
                Sprite::Sprite* sprite = m_sprites18[PART_LINE + i];
                if (sprite != nullptr && m_nodes48[PART_LINE + i] >= 0) sprite->SetPaused(0);
            }
            if (frame >= FRAME_CLOSED) Close();
            break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
