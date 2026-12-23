#include <string.h>
#include "XG/HeapManager.h"
#include "Eva/EmSprite.h"
#include "Eva/IEmSpriteSystem.h"
#include "Game/Battle/HudSub_29.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Sprite/System.h"

// Preserve the reviewed public SDK call boundaries.
extern template std::wstring& std::wstring::assign(const wchar_t* const);
extern template std::basic_string<wchar_t>::~basic_string();

namespace XG {
namespace Game {
namespace Menu { class Main; }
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
int sub_1402df4b0(const HudText* text);
extern Menu::Main* dat_1415681d0;
void* sub_140668cb0(Menu::Main* owner);
const wchar_t* sub_140678ed0(void* provider, int group);
const wchar_t* sub_1408199b0(int group, int enabled);

const int HudSub_29::kGroupOrder[GROUP_NUM] = {0, 2, 1, 3};  // 0x140f875c0, 16 bytes
const int HudSub_29::kRelationSprites[GROUP_NUM][GROUP_NUM] = {
    {-1, -1, -1, -1}, {14, -1, -1, -1}, {16, 15, -1, -1}, {-1, 18, 17, -1}
};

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

void HudSub_29::Show() {
    m_frame = 0.0f;
    m_state = 1;
    m_flags = 2;
}

void HudSub_29::Update(float seconds) {
    const int flags = m_flags;
    if (flags & 1) return;
    if (m_frame < 0.25f) m_frame += seconds;
    if (flags & 2) {
        Sprite::Sprite* sprite = m_sprites[0];
        if (sprite) { sprite->SetFrame(0.0f); sprite->SetPaused(0); sprite->SetVisible(1); }
        sprite = m_sprites[1];
        if (sprite) { sprite->SetFrame(0.0f); sprite->SetPaused(0); }
        m_state = 1;
        for (int i = 0; i < 6; ++i) m_transforms[i].Reset();
        m_transforms[14].Reset();
        if (m_guide) m_guide->SetGuide(214, 0, 0);
        m_flags &= ~2;
    }
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_sprites[i]) m_sprites[i]->UpdateFrame();
    }
    int animate = 0;
    switch (m_state) {
    case 1:
        if (m_sprites[1] && m_sprites[1]->GetFrameFloat() >= 10.0f) {
            if (m_sprites[0]) m_sprites[0]->SetPaused(1);
            if (m_sprites[1]) m_sprites[1]->SetPaused(1);
            m_state = 2;
        }
        animate = 1;
        break;
    case 2:
        if (m_flags & 4) {
            m_flags &= ~4;
            Sprite::Sprite* sprite = m_sprites[0];
            if (sprite) { sprite->SetFrame(100.0f); sprite->SetPaused(0); }
            sprite = m_sprites[1];
            if (sprite) { sprite->SetFrame(100.0f); sprite->SetPaused(0); }
            m_state = 3;
            if (m_guide) m_guide->SetGuide(0, 0, 0);
        }
        break;
    case 3:
        if (m_sprites[1] && m_sprites[1]->GetFrameFloat() >= 110.0f) {
            m_state = 0;
            Sprite::Sprite* sprite = m_sprites[0];
            if (sprite) { sprite->SetPaused(1); sprite->SetVisible(0); }
            m_flags |= 1;
        }
        animate = 1;
        break;
    }
    if (m_mode == 1) RefreshAlternateGroups();
    else RefreshGroups();
    for (int i = 6; i < 13; ++i) {
        if (m_sprites[i]) m_sprites[i]->SetVisible(0);
    }
    int row = 0;
    for (int i = 0; i < RECORD_NUM; ++i) {
        Record& record = m_records[i];
        if (record.group < 0 || !record.value08 || record.value10) continue;
        record.sprite = row + 6;
        Sprite::Sprite* sprite = m_sprites[row + 6];
        if (!sprite) continue;
        sprite->SetVisible(1);
        int frame;
        if (record.value0c) frame = (i == m_selection) ? 6 : 0;
        else if (record.id >= 0 && !record.value04) {
            frame = record.id;
            if (i == m_selection) frame += 6;
        } else frame = 12;
        sprite->SetFrame(static_cast<float>(frame));
        ++row;
    }
    if (animate) { UpdateTransforms(); PlaceTexts(); }
    if (m_guide) m_guide->vf09(seconds);
}

void HudSub_29::sub_1401d66a0(int node, int text_index, const wchar_t* input) {
    Sprite::Sprite* sprite = m_sprites[node];
    if (!sprite) return;
    const wchar_t* value = input ? input : L"";
    sprite->SetVisible(input != nullptr);
    sprite->SetPaused(1);
    sprite->SetFrame(0.0f);
    HudText& text = m_texts[text_index];
    std::wstring& saved = m_saved[text_index];
    if (text.IsReady()) {
        if (sub_1401d4390(saved, value)) text.SetHtmlText(value, 0);
    } else text.InitHtml(value, 1, 0, 0, 2048.0f, 128.0f, 0, 0, 0);
    text.SetVisible(1);
    saved = value;
}

void HudSub_29::sub_1401d67d0(const std::vector<GroupInput>& groups) {
    for (int i = 0; i < GROUP_NUM; ++i) m_groups[i].Reset();
    const int count = static_cast<int>(groups.size());
    m_nodes[0] = 0;
    m_nodes[1] = 1;
    for (int i = 0; i < RECORD_NUM; ++i) m_nodes[6 + i] = 9 + i;
    int panel = 28, selector = 7, relation = -1, sprite = 5, name_node = 41;
    switch (count) {
    case 1:
        for (int i = 14; i < 19; ++i) m_nodes[i] = -1;
        break;
    case 2:
        m_nodes[14] = 15;
        for (int i = 15; i < 19; ++i) m_nodes[i] = -1;
        panel = 29; selector = 8; relation = 24; sprite = 6; name_node = 42;
        break;
    case 3:
        for (int i = 14; i < 18; ++i) m_nodes[i] = 16 + i - 14;
        m_nodes[17] = -1;
        panel = 30; selector = 8; relation = 24; sprite = 6; name_node = 42;
        break;
    case 4:
        for (int i = 14; i < 19; ++i) m_nodes[i] = 19 + i - 14;
        panel = 31; selector = 8; relation = 24; sprite = 6; name_node = 42;
        break;
    }
    m_nodes12c[0] = panel;
    m_nodes12c[1] = selector;
    m_nodes12c[6] = name_node;
    for (int i = 0; i < GROUP_NUM; ++i) {
        m_nodes[2 + i] = sprite;
        m_nodes[19 + i] = 0;
        m_nodes12c[2 + i] = relation < 0 ? relation : relation + i;
    }
    for (int i = 0; i < GROUP_NUM; ++i) {
        const int visible = i < count;
        if (sub_1402df4b0(&m_texts[5 + i]) != visible) m_texts[5 + i].SetVisible(visible);
    }
    if (count <= 3) {
        for (size_t i = 0; i < groups.size(); ++i) m_groups[i].id = groups[i].id;
        return;
    }
    bool pairs = true;
    for (size_t i = 0; i < groups.size(); ++i) {
        if (static_cast<int>(groups[i].links.size()) != 2) { pairs = false; break; }
    }
    if (pairs) {
        const GroupInput* first = groups.data();
        m_groups[0].id = first->id;
        for (size_t i = 1; i < groups.size(); ++i) {
            const int id = groups[i].id;
            if (first->links[0] == id) m_groups[1].id = id;
            else if (first->links[1] == id) m_groups[2].id = id;
            else m_groups[3].id = id;
        }
        return;
    }
    for (size_t i = 0; i < groups.size(); ++i) {
        if (static_cast<int>(groups[i].links.size()) < 3) continue;
        if (m_groups[1].id < 0) m_groups[1].id = groups[i].id;
        else if (m_groups[2].id < 0) m_groups[2].id = groups[i].id;
    }
    for (size_t i = 0; i < groups.size(); ++i) {
        if (static_cast<int>(groups[i].links.size()) != 2) continue;
        if (m_groups[1].id < 0) m_groups[1].id = groups[i].id;
        else if (m_groups[2].id < 0) m_groups[2].id = groups[i].id;
        else break;
    }
    for (size_t i = 0; i < groups.size(); ++i) {
        const int id = groups[i].id;
        bool found = false;
        if (id >= 0) {
            for (int j = 0; j < GROUP_NUM; ++j) if (m_groups[j].id == id) { found = true; break; }
        }
        if (found) continue;
        for (size_t j = 0; j < groups.size(); ++j) {
            if (m_groups[j].id < 0) { m_groups[j].id = id; break; }
        }
    }
}

void HudSub_29::Entry::sub_1401d6ca0(HudText* text, std::wstring* saved, const wchar_t* value, int align_x) {
    if (!text->IsReady()) text->InitHtml(value, 1, align_x, 2, 2048.0f, 32.0f, 1, 0, 0);
    else if (*saved != value) text->SetHtmlText(value, 1);
    text->SetVisible(1);
    *saved = value;
}

void HudSub_29::UpdateTransforms() {
    Sprite::Sprite* base = m_sprites[23];
    if (!base) return;
    if (Sprite::Sprite* animation = m_sprites[1]) {
        const float frame = animation->GetFrameFloat();
        Transform& t = m_transforms[0];
        Sprite::sub_140365d00(&t.position, &t.color, &t.scale, nullptr, animation, m_nodes[1], frame, frame, frame, 0);
    }
    if (m_mode == 0) {
        for (int i = 1; i <= 4; ++i) {
            Transform& t = m_transforms[i];
            Sprite::sub_140365d00(&t.position, &t.color, &t.scale, nullptr, base, i == 4 ? 3 : 2, 0.0f, 0.0f, 0.0f, 0);
        }
    }
    Transform& panel = m_transforms[5];
    Sprite::sub_140365d00(&panel.position, &panel.color, &panel.scale, nullptr, base, m_nodes12c[0], 0.0f, 0.0f, 0.0f, 0);
    for (int i = 0; i < GROUP_NUM; ++i) {
        Transform& t = m_transforms[6 + i];
        const int node = m_nodes12c[2 + i];
        if (node < 0) t.Reset();
        else Sprite::sub_140365d00(&t.position, &t.color, &t.scale, nullptr, base, node, 0.0f, 0.0f, 0.0f, 0);
        const float frame = m_groups[i].id == m_records[m_selection].group ? 1.0f : 0.0f;
        Transform& selected = m_transforms[10 + i];
        Sprite::sub_140365d00(&selected.position, &selected.color, &selected.scale, nullptr, base, m_nodes12c[1], frame, frame, frame, 0);
    }
    if (m_mode == 1) {
        Transform& t = m_transforms[14];
        Sprite::sub_140365d00(&t.position, &t.color, &t.scale, nullptr, base, 61, 0.0f, 0.0f, 0.0f, 0);
        for (int i = 0; i < ENTRY_NUM; ++i) {
            Transform& row = m_transforms[15 + i];
            Sprite::sub_140365d00(&row.position, &row.color, &row.scale, nullptr, base, 52 + i, 0.0f, 0.0f, 0.0f, 0);
        }
    }
}

void HudSub_29::RefreshGroups() {
    if (m_selection < 0) return;
    for (int i = 0; i < GROUP_NUM; ++i) {
        Sprite::Sprite* sprite = m_sprites[2 + i];
        if (!sprite) continue;
        Sprite::Sprite* marker = m_sprites[19 + i];
        if (!marker) continue;
        if (m_groups[i].id == -1) { sprite->SetVisible(0); marker->SetVisible(0); continue; }
        sprite->SetVisible(1);
        marker->SetVisible(1);
        marker->SetFrame(static_cast<float>(m_groups[i].id));
        void* provider = sub_140668cb0(dat_1415681d0);
        const wchar_t* value = sub_140678ed0(provider, m_groups[i].id);
        HudText& text = m_texts[5 + i];
        std::wstring& saved = m_saved[5 + i];
        if (text.IsReady()) {
            if (sub_1401d4390(saved, value)) text.SetHtmlText(value, 1);
        } else text.InitHtml(value, 1, 1, 2, 2048.0f, 32.0f, 1, 0, 0);
        text.SetVisible(1);
        saved = value;
        for (int j = 0; j < GROUP_NUM; ++j) {
            const int index = kRelationSprites[i][j];
            if (index == -1) continue;
            Sprite::Sprite* relation = m_sprites[index];
            if (!relation) continue;
            const int a = m_groups[i].values[j], b = m_groups[j].values[i];
            int visible = 1;
            float frame = 0.0f;
            if (a == 2) frame = b == 2 ? 0.0f : 1.0f;
            else if (b == 2) frame = 2.0f;
            else if (a == 1) frame = b == 1 ? 3.0f : 4.0f;
            else if (b == 1) frame = 5.0f;
            else visible = 0;
            relation->SetFrame(frame);
            relation->SetVisible(visible);
            relation->SetPaused(1);
        }
    }
}

void HudSub_29::RefreshAlternateGroups() {
    if (m_selection < 0) return;
    for (int i = 0; i < GROUP_NUM; ++i) {
        Sprite::Sprite* sprite = m_sprites[2 + i];
        if (!sprite) continue;
        Sprite::Sprite* marker = m_sprites[19 + i];
        if (!marker) continue;
        if (m_groups[i].id == -1) { sprite->SetVisible(0); marker->SetVisible(0); continue; }
        sprite->SetVisible(1);
        marker->SetVisible(1);
        marker->SetFrame(static_cast<float>(m_groups[i].id));
        const wchar_t* value = sub_1408199b0(m_groups[i].id, m_selection_enabled);
        HudText& text = m_texts[5 + i];
        std::wstring& saved = m_saved[5 + i];
        if (text.IsReady()) {
            if (sub_1401d4390(saved, value)) text.SetHtmlText(value, 1);
        } else text.InitHtml(value, 1, 1, 2, 2048.0f, 32.0f, 1, 0, 0);
        text.SetVisible(1);
        saved = value;
    }
    Sprite::Sprite* status = m_sprites[14];
    if (status) {
        int bits = 0;
        if (m_groups[0].id >= 0 && m_groups[0].values[1] == 2) bits |= 1;
        if (m_groups[0].id >= 0 && m_groups[0].values[3] == 2) bits += 2;
        m_nodes[14] = 62 + bits;
        status->SetFrame(0.0f);
        status->SetVisible(1);
        status->SetPaused(1);
    }
}

void HudSub_29::PlaceTexts() {
    Sprite::Sprite* base = m_sprites[23];
    if (!base) return;
    Transform title;
    Sprite::sub_140365d00(&title.position, &title.color, &title.scale, nullptr, base, 32, 0.0f, 0.0f, 0.0f, 0);
    m_texts[0].PlaceHtml(base, 32, m_transforms[0].position + title.position,
        m_transforms[0].color.a * title.color.a, m_transforms[0].scale * title.scale, 0);
    Transform line;
    Sprite::sub_140365d00(&line.position, &line.color, &line.scale, nullptr, base, 33, 0.0f, 0.0f, 0.0f, 0);
    line.position.y += title.scale.y * -32.0f;
    if (m_mode == 0) {
        for (int i = 1; i <= 4; ++i) {
            Eva::EmVector position = (i == 1 || i == 4)
                ? m_transforms[0].position + m_transforms[i].position
                : m_transforms[i].position + m_transforms[0].position;
            Eva::EmVector scale = m_transforms[i].scale * m_transforms[0].scale;
            const float alpha = m_transforms[0].color.a * m_transforms[i].color.a;
            m_texts[i].PlaceHtml(base, 33, position + line.position, alpha * line.color.a, scale * line.scale, 0);
        }
    }
    Transform names;
    Sprite::sub_140365d00(&names.position, &names.color, &names.scale, nullptr, base, m_nodes12c[6], 0.0f, 0.0f, 0.0f, 0);
    for (int i = 0; i < GROUP_NUM; ++i) {
        const Transform& group = m_transforms[6 + i];
        Eva::EmVector position = (m_transforms[0].position + m_transforms[5].position) + group.position;
        Eva::EmVector scale = (m_transforms[0].scale * m_transforms[5].scale) * group.scale;
        const float alpha = (m_transforms[0].color.a * m_transforms[5].color.a) * group.color.a;
        m_texts[5 + i].PlaceHtml(base, m_nodes12c[6], position + names.position, alpha * names.color.a, scale * names.scale, 0);
    }
    if (m_mode == 0) {
        Transform columns;
        Sprite::sub_140365d00(&columns.position, &columns.color, &columns.scale, nullptr, base, 4, 0.0f, 0.0f, 0.0f, 0);
        columns.position = columns.position + m_transforms[0].position;
        columns.scale = columns.scale * m_transforms[0].scale;
        columns.color.a *= m_transforms[0].color.a;
        for (int i = 0; i < GROUP_NUM; ++i) {
            m_group_names[i].PlaceHtml(base, 43 + i, columns.position, columns.color.a, columns.scale, 1);
            m_group_numbers[i].PlaceHtml(base, 47 + i, columns.position, columns.color.a, columns.scale, 1);
        }
    }
    if (m_mode == 1) {
        m_texts[9].PlaceHtml(base, 33, (m_transforms[14].position + m_transforms[0].position) + line.position,
            (m_transforms[0].color.a * m_transforms[14].color.a) * line.color.a,
            (m_transforms[14].scale * m_transforms[0].scale) * line.scale, 0);
        Transform name, first, second;
        Sprite::sub_140365d00(&name.position, &name.color, &name.scale, nullptr, base, 58, 0.0f, 0.0f, 0.0f, 0);
        Sprite::sub_140365d00(&first.position, &first.color, &first.scale, nullptr, base, 59, 0.0f, 0.0f, 0.0f, 0);
        Sprite::sub_140365d00(&second.position, &second.color, &second.scale, nullptr, base, 60, 0.0f, 0.0f, 0.0f, 0);
        for (int i = 0; i < ENTRY_NUM; ++i) {
            Eva::EmVector position = m_transforms[0].position + m_transforms[15 + i].position;
            Eva::EmVector scale = m_transforms[0].scale * m_transforms[15 + i].scale;
            const float alpha = m_transforms[0].color.a * m_transforms[15 + i].color.a;
            m_entries[i].name.PlaceHtml(base, 58, position + name.position, alpha * name.color.a, scale * name.scale, 0);
            m_entries[i].first.PlaceHtml(base, 59, position + first.position, alpha * first.color.a, scale * first.scale, 0);
            m_entries[i].second.PlaceHtml(base, 60, position + second.position, alpha * second.color.a, scale * second.scale, 0);
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
