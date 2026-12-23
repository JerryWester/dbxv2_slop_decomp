#include <string.h>
#include "XG/HeapManager.h"
#include "Eva/EmSprite.h"
#include "Eva/IEmSpriteSystem.h"
#include "Game/Battle/HudSub_29.h"
#include "Game/Menu/ButtonGuide.h"

// Preserve the reviewed public SDK call boundaries.
extern template std::wstring& std::wstring::assign(const wchar_t* const);
extern template std::basic_string<wchar_t>::~basic_string();

namespace XG {
namespace Game {
namespace Battle {

// C729: opaque provider view, never allocated or used to inspect original data.
struct HudLookupView {
    unsigned char unknown000[0x928];
    void* data928;
};
extern HudLookupView* dat_1415681b8;
const wchar_t* sub_1408092d0(void* provider, unsigned long long first, unsigned long long second, int selector);
bool sub_1401d4390(const std::wstring& saved, const wchar_t* text);
void sub_1402ab5d0(wchar_t* buffer, size_t count, const wchar_t* format, int value);

const int HudSub_29::kGroupOrder[GROUP_NUM] = {0, 2, 1, 3};  // 0x140f875c0, 16 bytes

HudSub_29::Entry::Entry() {}
HudSub_29::Entry::~Entry() { Release(); }
void HudSub_29::Entry::Release() {
    name.Release();
    first.Release();
    second.Release();
    saved_name = L"";  // 0x140f68388, 2-byte empty literal
    saved_first = L"";
    saved_second = L"";
}

HudSub_29::HudSub_29() : m_flags(0), m_state(0), m_frame(0.0f), m_selection(-1), m_selection_enabled(1) {
    memset(m_sprites, 0, sizeof(m_sprites));
    memset(m_nodes, 0, sizeof(m_nodes));
    m_guide = XG_NEW Menu::ButtonGuide;
    m_guide->SetGuide(0, 0, 0);
    Release();
    Reset();
    memset(m_nodes, -1, sizeof(m_nodes));
}

HudSub_29::~HudSub_29() {
    if (m_guide) {
        delete m_guide;
        m_guide = nullptr;
    }
    Release();
}

void HudSub_29::DrawTexts(Eva::EmDrawContext* context) {
    if (m_flags & 1) return;
    if (m_mode == 1) {
        for (int i = 0; i < 10; ++i) {
            if (i >= 1 && i <= 4) continue;
            m_texts[i].Draw(context);
        }
    } else {
        for (int i = 0; i < 10; ++i) {
            if (i == 9) continue;
            m_texts[i].Draw(context);
        }
    }
    if (m_mode == 0) {
        for (int i = 0; i < GROUP_NUM; ++i) {
            m_group_names[i].Draw(context);
            m_group_numbers[i].Draw(context);
        }
    }
    if (m_mode == 1) {
        for (int i = 0; i < ENTRY_NUM; ++i) {
            m_entries[i].name.Draw(context);
            m_entries[i].first.Draw(context);
            m_entries[i].second.Draw(context);
        }
    }
    if (m_guide) m_guide->vf11(context);
}

void HudSub_29::DrawSprites() {
    if (m_flags & 1) return;
    Eva::EmSpriteScreen screen;
    Eva::IEmSpriteSystem::GetInstance()->GetScreen(&screen);
    for (int i = 0; i < SPRITE_NUM; ++i) {
        Sprite::Sprite* sprite = m_sprites[i];
        if (!sprite) continue;
        const int node = m_nodes[i];
        if (node < 0) continue;
        Eva::EmVector position = Eva::EmMathConst::vZero;
        Eva::EmVector scale = Eva::EmMathConst::vOne;
        float alpha = 1.0f;
        if (i >= 2 && i <= 5) {
            position = m_transforms[0].position + m_transforms[5].position;
            scale = m_transforms[0].scale * m_transforms[5].scale;
            alpha = m_transforms[0].color.a * m_transforms[5].color.a;
            position = position + m_transforms[i + 4].position;
            scale = scale * m_transforms[i + 4].scale;
            alpha *= m_transforms[i + 4].color.a;
        } else if (i >= 6 && i <= 13) {
            int group = -1;
            for (int j = 0; j < RECORD_NUM; ++j) {
                if (m_records[j].sprite != i) continue;
                group = -1;
                if (m_records[j].group >= 0) {
                    for (int k = 0; k < GROUP_NUM; ++k) {
                        if (m_groups[k].id == m_records[j].group) { group = k; break; }
                    }
                }
            }
            if (group < 0) continue;
            position = m_transforms[0].position + m_transforms[5].position;
            scale = m_transforms[0].scale * m_transforms[5].scale;
            alpha = m_transforms[0].color.a * m_transforms[5].color.a;
            position = position + m_transforms[6 + group].position;
            scale = scale * m_transforms[6 + group].scale;
            alpha *= m_transforms[6 + group].color.a;
        } else if (i >= 14 && i <= 18) {
            position = m_transforms[0].position + m_transforms[5].position;
            scale = m_transforms[0].scale * m_transforms[5].scale;
            alpha = m_transforms[0].color.a * m_transforms[5].color.a;
        } else if (i >= 19 && i <= 22) {
            const int group = i - 19;
            position = m_transforms[0].position + m_transforms[5].position;
            scale = m_transforms[0].scale * m_transforms[5].scale;
            alpha = m_transforms[0].color.a * m_transforms[5].color.a;
            position = position + m_transforms[6 + group].position;
            scale = scale * m_transforms[6 + group].scale;
            alpha *= m_transforms[6 + group].color.a;
            position = position + m_transforms[10 + group].position;
            scale = scale * m_transforms[10 + group].scale;
            alpha *= m_transforms[10 + group].color.a;
        }
        sprite->DrawSimple(node, -1.0f, &position.x, alpha, 0.0f, scale.x, scale.y, 1.0f, 1.0f,
                           nullptr, -1.0f, -1.0f, -1.0f, nullptr, 0);
    }
}

void HudSub_29::RequestHide() { if (!(m_flags & 1)) m_flags |= 4; }

void HudSub_29::Release() {
    for (int i = 0; i < 10; ++i) { m_texts[i].Release(); m_saved[i] = L""; }
    for (int i = 0; i < GROUP_NUM; ++i) {
        m_group_names[i].Release();
        m_group_numbers[i].Release();
        m_group_saved[i] = L"";
    }
    for (int i = 0; i < ENTRY_NUM; ++i) m_entries[i].Release();
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_sprites[i]) { delete m_sprites[i]; m_sprites[i] = nullptr; }
    }
}

int HudSub_29::HasFlags(int mask) { return (m_flags & mask) != 0; }
int HudSub_29::IsFinished() { return !(m_frame < 0.25f); }

void HudSub_29::Reset() {
    m_flags = 0;
    m_state = 0;
    for (int i = 0; i < 7; ++i) m_nodes12c[i] = -1;
    for (int i = 0; i < 6; ++i) m_transforms[i].Reset();
    for (int i = 0; i < GROUP_NUM; ++i) {
        m_transforms[6 + i].Reset();
        m_transforms[10 + i].Reset();
        m_groups[i].Reset();
    }
    for (int i = 0; i < RECORD_NUM; ++i) m_records[i].Reset();
    m_flags |= 1;
    m_selection = -1;
    for (int i = 0; i < 10; ++i) { m_texts[i].Release(); m_saved[i] = L""; }
    for (int i = 0; i < GROUP_NUM; ++i) {
        m_group_names[i].Release();
        m_group_numbers[i].Release();
        m_group_saved[i] = L"";
    }
    m_transforms[14].Reset();
    for (int i = 0; i < ENTRY_NUM; ++i) { m_transforms[15 + i].Reset(); m_entries[i].Release(); }
}

void HudSub_29::ShowText4(unsigned long long first, unsigned long long second) {
    const wchar_t* value = sub_1408092d0(dat_1415681b8->data928, first, second, 2);
    sub_1401d66a0(23, 4, value);
}
void HudSub_29::ShowText9(unsigned long long first, unsigned long long second) {
    const wchar_t* value = sub_1408092d0(dat_1415681b8->data928, first, second, 1);
    sub_1401d66a0(23, 9, value);
}
void HudSub_29::ShowText1(unsigned long long first, unsigned long long second) {
    const wchar_t* value = sub_1408092d0(dat_1415681b8->data928, first, second, 1);
    sub_1401d66a0(23, 1, value);
}

void HudSub_29::SetFlags(int mask, int enabled) {
    if (enabled) m_flags |= mask;
    else m_flags &= ~mask;
}

void HudSub_29::SetEntry(int index, int first_half, const wchar_t* name, int first, int second) {
    if (index >= ENTRY_NUM) return;
    wchar_t first_text[16], second_text[16];
    sub_1402ab5d0(first_text, 16, L"%d", first);  // 0x140f863c0, 6 bytes including NUL
    sub_1402ab5d0(second_text, 16, L"%d", second);
    Entry& entry = m_entries[index / 2 + (first_half ? 0 : 3)];
    entry.sub_1401d6ca0(&entry.name, &entry.saved_name, name, 0);
    entry.sub_1401d6ca0(&entry.first, &entry.saved_first, first_text, 0);
    entry.sub_1401d6ca0(&entry.second, &entry.saved_second, second_text, 2);
}

void HudSub_29::SetGroupNumber(int index, int value) {
    wchar_t text[8];
    sub_1402ab5d0(text, 8, L"%d", value);
    HudText& draw = m_group_numbers[index];
    if (!draw.IsReady()) draw.InitHtml(text, 1, 2, 2, 2048.0f, 32.0f, 1, 0, 0);
    else if (m_group_saved[index] != text) draw.SetHtmlText(text, 1);
    draw.SetVisible(1);
    m_group_saved[index] = text;
}

void HudSub_29::SetGroupName(int index, const wchar_t* name) {
    HudText& text = m_group_names[index];
    if (!text.IsReady()) text.InitHtml(name, 1, 0, 2, 2048.0f, 32.0f, 1, 0, 0);
    text.SetVisible(1);
}

void HudSub_29::SetRelation(int first, int second, int value) {
    if (first < 0) return;
    int a = -1;
    for (int i = 0; i < GROUP_NUM; ++i) if (m_groups[i].id == first) { a = i; break; }
    if (a < 0 || second < 0) return;
    int b = -1;
    for (int i = 0; i < GROUP_NUM; ++i) if (m_groups[i].id == second) { b = i; break; }
    if (b >= 0) m_groups[a].values[b] = value;
}

void HudSub_29::SetSelection(int selection, int enabled) { m_selection = selection; m_selection_enabled = enabled; }

void HudSub_29::SetRecord(int index, int id, int unused, int value08, int value0c, int value10, int group) {
    if (static_cast<unsigned int>(index) >= RECORD_NUM) return;
    Record& record = m_records[index];
    record.group = group;
    record.value08 = value08;
    record.value0c = value0c;
    record.value10 = value10;
    record.id = id;
    record.sprite = -1;
}

void HudSub_29::SetModeText(unsigned long long first, unsigned long long second) {
    m_mode = static_cast<unsigned int>(first) == 16;
    const wchar_t* value = sub_1408092d0(dat_1415681b8->data928, first, second, 0);
    if (!value) return;
    HudText& text = m_texts[0];
    if (text.IsReady()) {
        if (sub_1401d4390(m_saved[0], value)) text.SetHtmlText(value, 1);
    } else text.InitHtml(value, 1, 0, 2, 2048.0f, 32.0f, 1, 1, 0);
    text.SetVisible(1);
    m_saved[0] = value;
}

void HudSub_29::SetGroups(const std::vector<GroupInput>& groups) {
    if (m_mode != 1) { sub_1401d67d0(groups); return; }
    for (int i = 0; i < GROUP_NUM; ++i) m_groups[i].Reset();
    const int count = static_cast<int>(groups.size());
    m_nodes[0] = 51;
    m_nodes[1] = 1;
    for (int i = 0; i < RECORD_NUM; ++i) m_nodes[6 + i] = 9 + i;
    for (int i = 14; i < 19; ++i) m_nodes[i] = -1;
    m_nodes12c[0] = 31;
    m_nodes12c[1] = 8;
    m_nodes12c[6] = 42;
    for (int i = 0; i < GROUP_NUM; ++i) {
        m_nodes12c[2 + i] = 24 + i;
        m_nodes[2 + i] = 6;
        m_nodes[19 + i] = 0;
    }
    for (int i = 0; i < GROUP_NUM; ++i) m_texts[5 + i].SetVisible(1);
    // The native caller contract must limit this to four; no extra table is read.
    for (int i = 0; i < count; ++i) m_groups[kGroupOrder[i]].id = groups[i].id;
}

void HudSub_29::Bind(int slot, void* provider, void* auxiliary) {
    if (m_sprites[slot]) return;
    Sprite::Sprite* sprite = XG_NEW Sprite::Sprite;
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites[slot] = sprite;
    m_nodes[slot] = -1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
