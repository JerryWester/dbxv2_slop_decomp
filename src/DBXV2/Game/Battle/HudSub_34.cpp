#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/Heap.h"
#include "Game/Battle/HudSub_34.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSprite.h"
#include "Game/Common/FrameTiming.h"
#include "XG/OggyManager.h"
#include <string.h>

namespace XG {
OggyManager* sub_140790710();  // the instance
namespace Game {

namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float maximum, int arg9, int arg10, int arg11);
}

namespace Battle {

using Common::Message::TextParam;

void sub_140196450(void* file);                                 // prepares the file
const int* sub_140196400(void* file, int group, int index);     // the steps of a combo, up to 12

namespace {

const float kLeft = 108.0f;
const float kTop = 232.0f;
const float kLineHeight = 32.0f;
const float kWait = 12.0f;

}  // namespace

const int HudSub_34::kNodes[SPRITE_NUM] = {29, 30};

HudSub_34::HudSub_34()
    : m_unknown04(0),
      m_time58(0.0f),
      m_index548(-1),
      m_step54c(0),
      m_id550(-1),
      m_alpha554(1.0f),
      m_hits558(0),
      m_limit55c(0),
      m_left560(0.0f),
      m_unknown564(0),
      m_wait568(0.0f),
      m_isDone580(0),
      m_hasFailed584(0),
      m_isFailing588(0) {
    memset(m_sprites08, 0, sizeof(m_sprites08));
    memset(m_parts18, 0, sizeof(m_parts18));
    Init();
}

HudSub_34::~HudSub_34() { Release(); }

void HudSub_34::Restart() {
    if (m_entries570.size() > 0) {
        m_isFailing588 = 1;
    }
    for (int i = 0; i < m_combos530.size(); ++i) {
        Combo* combo = m_combos530[i];
        for (int j = 0; j < STEP_NUM; ++j) {
            combo->steps[j].is_done = 0;
        }
    }
    m_entries570.clear();
    m_step54c = 0;
}

void HudSub_34::DrawTexts(Eva::EmDrawContext* context) {
    if (m_flags00 & (FLAG_HIDDEN | FLAG_PAUSED)) return;
    OggyManager* manager = sub_140790710();
    manager->BeginDraw(context->GetGeDevice());
    std::vector<Combo*>::iterator it = m_combos530.begin();
    for (int i = 0; i < m_index548; ++i) ++it;
    Combo* combo = *it;
    for (int i = 0; i < STEP_NUM; ++i) {
        if (combo->steps[i].kind == KIND_NONE) break;
        m_texts60[i].CallCb690(reinterpret_cast<std::uintptr_t>(context));
    }
    manager = sub_140790710();
    manager->SetDevice(context->GetGeDevice());
}

void HudSub_34::DrawSprites() {
    if (m_flags00 & (FLAG_HIDDEN | FLAG_PAUSED)) return;
    Combo* combo = m_combos530[m_index548];
    for (int i = 0; i < STEP_NUM; ++i) {
        if (combo->steps[i].kind == KIND_NONE) continue;
        for (int j = 0; j < SPRITE_NUM; ++j) {
            if (m_parts18[j] < 0) continue;
            Eva::EmVector position = Eva::EmMathConst::vZero;
            Eva::EmColor32 fade(0);
            position.x = kLeft;
            position.y = static_cast<float>(i) * kLineHeight + kTop;
            m_sprites08[j]->DrawSimple(kNodes[0] + (i < m_step54c), -1.0f, &position.x, m_alpha554, 0.0f, 1.0f, 1.0f,
                                       1.0f, 1.0f, nullptr, -1.0f, m_widths20[i], m_widths20[i], &fade, 0);
        }
    }
}

void HudSub_34::Release() {
    for (std::vector<Combo*>::iterator it = m_combos530.begin(); it != m_combos530.end(); ++it) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
    }
    for (int i = 0; i < STEP_NUM; ++i) {
        if (m_texts60[i].HasSlot()) {
            m_texts60[i].ReleaseSlot();
        }
    }
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_sprites08[i] != nullptr) {
            delete m_sprites08[i];
            m_sprites08[i] = nullptr;
        }
    }
}

int HudSub_34::GetId() const { return m_id550; }

void HudSub_34::Init() {
    Release();
    Reset();
    for (int i = 0; i < STEP_NUM; ++i) {
        m_texts60[i].ConfigureTextSlot(0, nullptr, 0, 0, 0, 0, 0);
        m_texts60[i].GetParam()->SetFloat08(0.0f);
        m_texts60[i].GetParam()->SetFloat0c(0.0f);
        m_texts60[i].GetParam()->SetWidth(96.0f);
        m_texts60[i].GetParam()->SetHeight(32.0f);
        m_texts60[i].GetParam()->SetFloat18(0.0f);
        m_texts60[i].GetParam()->SetFloat1c(0.75f);
        m_texts60[i].GetParam()->SetFloat20(0.75f);
        m_texts60[i].GetParam()->SetFloat24(1.0f);
        m_texts60[i].GetParam()->SetWord28(1);
        m_texts60[i].GetParam()->SetWord2c(0);
        m_texts60[i].GetParam()->SetWord30(0);
        m_widths20[i] = 0.0f;
    }
    memset(m_parts18, -1, sizeof(m_parts18));
}

int HudSub_34::IsDone() const { return m_isDone580; }

int HudSub_34::HasFailed() const { return m_hasFailed584; }

void HudSub_34::SetVisible(int is_visible) {
    if (!is_visible) {
        m_flags00 |= FLAG_HIDDEN;
    }
}

void HudSub_34::Reset() {
    m_flags00 = FLAG_HIDDEN;
    m_isDone580 = 0;
    m_hasFailed584 = 0;
    m_index548 = -1;
    m_id550 = -1;
    m_step54c = 0;
    m_alpha554 = 1.0f;
    m_hits558 = 0;
    m_limit55c = 0;
    m_unknown564 = 0;
    m_wait568 = 0.0f;
}

void HudSub_34::Notify(int, int hits, int action, int type, int flags, int, int category, unsigned int direction, int,
                       int previous) {
    const int last_hits = m_hits558;
    if (hits < last_hits) {
        Restart();
        m_wait568 = kWait;
        m_hits558 = 0;
        return;
    }
    int is_new = 0;
    int is_own = 0;  // counts without a hit
    int kind = KIND_UNKNOWN;
    switch (action) {
        case 300:
            kind = 0;
            m_limit55c = 60;
            break;
        case 330:
        case 332:
            kind = 1;
            m_limit55c = 60;
            break;
        case 460:
            kind = 12;
            m_limit55c = 150;
            break;
        case 461:
            kind = 13;
            m_limit55c = 150;
            break;
        case 420:
            kind = 8;
            m_limit55c = 150;
            break;
        case 425:
            kind = 24;
            m_limit55c = 140;
            is_own = 1;
            break;
        case 430:
            kind = 25;
            m_limit55c = 140;
            is_own = 1;
            break;
        case 426:
            kind = 29;
            m_limit55c = 100;
            break;
        case 427:
            kind = 30;
            m_limit55c = 100;
            break;
        case 376:
            kind = 26;
            m_limit55c = 20;
            break;
        case 378:
            kind = 27;
            m_limit55c = 20;
            break;
        case 415:
            kind = 14;
            m_limit55c = 120;
            is_own = 1;
            break;
        case 440:
        case 446:
            m_limit55c = 100;
            break;
        case 445:
            m_limit55c = 180;
            break;
        case 441:
            kind = 6;
            m_limit55c = 100;
            break;
        case 375:
            kind = 3;
            m_limit55c = 20;
            break;
        case 377:
            kind = 4;
            m_limit55c = 20;
            break;
        case 360:
            if (previous == 362) {
                kind = 11;
                m_limit55c = 40;
            } else {
                kind = 10;
                m_limit55c = 40;
            }
            break;
        case 370:
            kind = 9;
            m_limit55c = 60;
            break;
        case 600:
            kind = 5;
            m_limit55c = 60;
            break;
        case 701:
            kind = 7;
            m_limit55c = 180;
            is_own = 1;
            break;
        case 700:
        case 710:
        case 713:
        case 716:
            kind = 28;
            m_limit55c = 180;
            is_own = 1;
            break;
        case 435:
            return;
    }
    if (kind == KIND_UNKNOWN) {
        switch (type) {
            case 1:
                if (!(category & 0x64)) {
                    if (direction == 1) {
                        kind = 0;
                        m_limit55c = 180;
                    } else if (direction == 2) {
                        kind = 1;
                        m_limit55c = 180;
                    }
                }
                break;
            case 2:
            case 3:
            case 4:
            case 8:
            case 11:
                if (flags & 0x200) {
                    kind = 2;
                } else if (category & 3) {
                    if (direction & 4) {
                        kind = 0x16;
                    } else {
                        int limit;
                        switch (direction) {
                            case 0x100:
                                kind = 0xf;
                                limit = 120;
                                break;
                            case 0x200:
                                kind = 0x10;
                                limit = 120;
                                break;
                            case 0x400:
                                kind = 0x11;
                                limit = 120;
                                break;
                            case 0x800:
                                kind = 0x12;
                                limit = 120;
                                break;
                            case 0x1000:
                                kind = 0x13;
                                limit = 200;
                                break;
                            case 0x2000:
                                kind = 0x14;
                                limit = 200;
                                break;
                            case 0x8000:
                                kind = 0x15;
                                limit = 120;
                                break;
                            case 0x4000:
                                kind = 0x17;
                                // falls through
                            default:
                                limit = 120;
                                break;
                        }
                        m_limit55c = limit;
                    }
                }
                break;
            case 7:
                is_own = 1;
                kind = category != 0x10 ? 7 : 14;
                m_limit55c = category != 0x10 ? 180 : 120;
                break;
        }
    }
    if (kind == 1 && m_wait568 > 0.0f) {
        if (m_combos530[m_index548]->steps[m_step54c].kind == KIND_WAITING) {
            m_wait568 -= Common::GetFrameDelta() * Common::GetNominalFrameRate();
            return;
        }
    } else {
        m_wait568 = kWait;
        if (kind == KIND_UNKNOWN) return;
    }
    if (!is_own && hits <= last_hits) return;
    const int is_first = hits == 1 || is_own;
    if (is_own) {
        if (m_entries570.size() > 0 && m_entries570.back().action != action) {
            is_new = 1;
        } else if (m_entries570.size() == 0) {
            is_new = 1;
        }
    }
    if (m_entries570.size() == 0 || m_entries570.back().action != action) {
        Combo* combo = m_combos530[m_index548];
        if (m_entries570.size() != 0 || is_first) {
            if (m_step54c > 0 && !combo->steps[m_step54c - 1].is_done) {
                Restart();
            }
            if (combo->steps[m_step54c].kind != kind) {
                Restart();
            } else if (m_step54c < STEP_NUM && combo->steps[m_step54c].kind != KIND_NONE) {
                m_left560 = static_cast<float>(m_limit55c);
                Entry entry = {kind, action, type};
                m_entries570.push_back(entry);
                ++m_step54c;
            }
        }
    }
    if (is_own) {
        if (is_new) {
            Advance();
            if (m_index548 == SPECIAL_COMBO_INDEX) {
                --m_hits558;
            } else {
                m_hits558 = hits;
            }
        }
    } else {
        Advance();
    }
    if (hits > last_hits && !is_own) {
        ++m_hits558;
    }
}

void HudSub_34::Advance() {
    Combo* combo = m_combos530[m_index548];
    int num = 0;
    while (combo->steps[num].kind != KIND_NONE) {
        ++num;
    }
    int is_new = 0;
    if (m_step54c > 0) {
        is_new = combo->steps[m_step54c - 1].is_done == 0;
        combo->steps[m_step54c - 1].is_done = 1;
    }
    const int was_done = m_isDone580;
    m_isDone580 = m_step54c >= num;
    if (is_new && !(m_flags00 & (FLAG_HIDDEN | FLAG_PAUSED))) {
        const int cue = m_step54c >= num && !was_done ? 0x11 : 0x10;
        Sound::CreateAndPlayCue(0, cue, -1, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
    }
}

void HudSub_34::Load(void* file) {
    if (file == nullptr) return;
    Init();
    sub_140196450(file);
    int index = 0;
    while (const int* kinds = sub_140196400(file, 0, index)) {
        Combo* combo = new Combo();
        for (int i = 0; i < STEP_NUM; ++i) {
            combo->steps[i].is_done = 0;
            combo->steps[i].kind = KIND_NONE;
        }
        for (unsigned int i = 0; i < FILE_STEP_NUM; ++i) {
            if (kinds[i] == KIND_NONE) break;
            combo->steps[i].kind = kinds[i];
        }
        m_combos530.push_back(combo);
        ++index;
    }
    m_step54c = 0;
    m_hits558 = 0;
    m_limit55c = 0;
    m_unknown564 = 0;
    m_wait568 = 0.0f;
}

void HudSub_34::Start(int index, int id) {
    m_id550 = id;
    m_index548 = index;
    Combo* combo = GetCombo();
    m_step54c = 0;
    m_entries570.clear();
    for (int i = 0; i < STEP_NUM; ++i) {
        if (combo->steps[i].kind == KIND_NONE) break;
        Common::Message::TextDraw& draw = m_texts60[i];
        if (draw.HasSlot()) {
            draw.ReleaseSlot();
        }
        draw.ConfigureTextSlot(0, nullptr, 0, 0, 0, 0, 0);
        draw.GetParam()->SetWidth(128.0f);
        draw.GetParam()->SetHeight(32.0f);
        draw.GetParam()->SetFloat18(0.0f);
        draw.GetParam()->SetFloat1c(0.8f);
        draw.GetParam()->SetFloat20(0.8f);
        draw.GetParam()->SetFloat24(1.0f);
        draw.GetParam()->SetWord28(0);
        draw.GetParam()->SetWord2c(0);
        draw.GetParam()->SetWord30(0);
        {
            std::wstring head(L" ");
            std::wstring text;
            {
                int width = 0;
                MakeText(&text, &width, combo->steps[i].kind);
                m_widths20[i] = static_cast<float>(width);
            }
            draw.SetHtmlText((head + text).c_str());
            combo->steps[i].is_done = 0;
        }
        draw.GetParam()->SetFloat08(56.0f);
        draw.GetParam()->SetFloat0c(static_cast<float>(i) * kLineHeight + 214.0f);
        draw.RefreshParameters();
    }
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (kNodes[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites08[i];
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        sprite->SetVisible(1);
    }
    m_flags00 &= ~FLAG_HIDDEN;
    m_isDone580 = 0;
}

void HudSub_34::Update(float frames) {
    if (m_flags00 & FLAG_HIDDEN) return;
    if (!m_isDone580) {
        m_left560 -= Common::GetNominalFrameRate() * frames;
        if (m_left560 <= 0.0f) {
            m_left560 = 0.0f;
            Restart();
        }
    }
    if (m_isFailing588) {
        m_hasFailed584 = 1;
        m_isFailing588 = 0;
    } else if (m_hasFailed584) {
        m_hasFailed584 = 0;
    }
    m_time58 += frames * 60.0f;
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (kNodes[i] < 0) continue;
        if (m_sprites08[i] != nullptr) {
            m_sprites08[i]->UpdateFrame();
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
