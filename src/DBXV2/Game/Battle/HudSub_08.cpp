#include "Game/Battle/HudSub_08.h"
#include "Eva/EmDrawContext.h"
#include "XG/Heap.h"
#include "XG/OggyManager.h"
#include <string.h>

// 0x1402e48b0 GUESS: the tag that shows an icon in a text
std::wstring sub_1402e48b0(int icon, int size, int arg3, float scale, int arg5, int arg6);

namespace XG { namespace Game { namespace Battle {

namespace {
const float kLineHeight = 32.0f;
const float kLeft = 32.0f;
const float kTop = 190.0f;

// Icons of the lines. GUESS: only what the inputs show.
enum {
    kIconNone = -1,
    kIconFirst = 0,
    kIconSecond = 1,
    kIconThird = 2,
    kIconArrow4 = 16,  // with an arrow 0 to 3
    kIconArrow2 = 17   // with an arrow 0 or 1
};
}  // namespace

const int HudSub_08::kParts[kSprites] = {24, 25};
int HudSub_08::s_dropped;

HudSub_08::HudSub_08() : m_unknown20(0), m_next4f8(0), m_alpha4fc(1.0f), m_attack510(-1) {
    memset(m_sprites08, 0, sizeof(m_sprites08));
    memset(m_parts18, 0, sizeof(m_parts18));
    Reset();
}

HudSub_08::~HudSub_08() {
    Release();
}

std::wstring HudSub_08::IconSize::GetArrow(int direction) const {
    std::wstring text;
    if (direction == 8) {
        text = sub_1402e48b0(30, width, offset, 1.0f, 1, -1);
    } else {
        text = sub_1402e48b0(9, width, offset, 1.0f, 1, -1);
        text += sub_1402e48b0(2, width, offset, 1.0f, 0, -1);
        text += sub_1402e48b0(10, width, offset, 1.0f, 1, -1);
    }
    return text;
}

void HudSub_08::DrawLines(Eva::EmDrawContext* context) {
    if (m_flags00 & kFlagHidden) return;
    sub_140790710()->BeginDraw(context->GetGeDevice());
    int i = 0;
    for (std::list<Line>::iterator it = m_lines500.begin(); it != m_lines500.end(); ++it) {
        m_texts28[i].CallCb690(reinterpret_cast<std::uintptr_t>(context));
        ++i;
    }
    sub_140790710()->SetDevice(context->GetGeDevice());
}

void HudSub_08::DrawFrame() {
    if (m_flags00 & kFlagHidden) return;
    m_sprites08[0]->DrawSimple(kParts[0], -1.0f, nullptr, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f, -1.0f,
                               -1.0f, nullptr, 0);
}

void HudSub_08::Release() {
    for (int i = 0; i < kLines; ++i) {
        if (m_texts28[i].HasSlot()) m_texts28[i].ReleaseSlot();
    }
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites08[i] != nullptr) {
            delete m_sprites08[i];
            m_sprites08[i] = nullptr;
        }
    }
}

void HudSub_08::Reset() {
    Release();
    Clear();
    for (int i = 0; i < kLines; ++i) {
        m_texts28[i].ConfigureTextSlot(0, nullptr, 0, 0, 0, 0, 0);
        m_texts28[i].GetParam()->SetFloat08(0.0f);
        m_texts28[i].GetParam()->SetFloat0c(0.0f);
        m_texts28[i].GetParam()->SetWidth(96.0f);
        m_texts28[i].GetParam()->SetHeight(kLineHeight);
        m_texts28[i].GetParam()->SetFloat18(0.0f);
        m_texts28[i].GetParam()->SetFloat1c(0.75f);
        m_texts28[i].GetParam()->SetFloat20(0.75f);
        m_texts28[i].GetParam()->SetFloat24(1.0f);
        m_texts28[i].GetParam()->SetWord28(0);
        m_texts28[i].GetParam()->SetWord2c(0);
        m_texts28[i].GetParam()->SetWord30(0);
    }
    for (int i = 0; i < kSprites; ++i) m_parts18[i] = -1;
}

void HudSub_08::Clear() {
    m_flags00 = kFlagHidden;
    m_alpha4fc = 1.0f;
    m_count514 = 0;
    m_attack510 = -1;
    m_next4f8 = 0;
    for (int i = 0; i < kLines; ++i) {
        if (m_texts28[i].HasSlot()) m_texts28[i].ReleaseSlot();
    }
    m_lines500.clear();
}

void HudSub_08::AddAttack(int category, int, int attack, int type, int count, int flags, int, int lever,
                          unsigned int buttons, int plain, int hidden, int repeat, const char* skill) {
    int icon = kIconNone;
    int arrow = 0;
    switch (attack) {
    case 1500:
    case 1600:
    case 1700:
    case 1800:
        type = 2;
        break;
    case 2000:
        type = 3;
        break;
    }

    switch (type) {
    case 1:
        if (lever & 4) {
            if ((lever & 3) == 3) {
                icon = (lever & 0x40) == 0 ? 7 : 9;
            } else if (buttons == 1) {
                icon = 4;
            } else if (buttons == 2) {
                icon = 5;
            }
        } else if (lever & 0x60) {
            icon = 10;
            arrow = buttons != 1;
        } else if (buttons == 1) {
            icon = kIconFirst;
        } else if (buttons == 2) {
            icon = kIconSecond;
        }
        break;
    case 2:
    case 3:
    case 4:
        if (lever == 4) {
            switch (buttons) {
            case 0x100:
                icon = kIconArrow4;
                break;
            case 0x200:
                icon = kIconArrow4;
                arrow = 1;
                break;
            case 0x400:
                icon = kIconArrow4;
                arrow = 2;
                break;
            case 0x800:
                icon = kIconArrow4;
                arrow = 3;
                break;
            case 0x1000:
                icon = kIconArrow2;
                break;
            case 0x2000:
                icon = kIconArrow2;
                arrow = 1;
                break;
            }
        }
        // fall through
    case 8:
    case 11:
        if (flags & 0x200) {
            icon = kIconThird;
        } else if (lever & 3) {
            if (buttons & 1) {
                icon = 13;
            } else if (buttons & 2) {
                icon = 14;
            } else if (buttons & 4) {
                icon = 3;
            } else {
                switch (buttons) {
                case 0x100:
                    icon = kIconArrow4;
                    arrow = 0;
                    break;
                case 0x200:
                    icon = kIconArrow4;
                    arrow = 1;
                    break;
                case 0x400:
                    icon = kIconArrow4;
                    arrow = 2;
                    break;
                case 0x800:
                    icon = kIconArrow4;
                    arrow = 3;
                    break;
                case 0x1000:
                    icon = kIconArrow2;
                    arrow = 0;
                    break;
                case 0x2000:
                    icon = kIconArrow2;
                    arrow = 1;
                    break;
                case 0x4000:
                    icon = 20;
                    break;
                case 0x8000:
                    icon = 18;
                    break;
                }
            }
        } else if (plain) {
            if (buttons == 1) {
                icon = kIconFirst;
            } else if (buttons == 2) {
                icon = kIconSecond;
            }
        } else if (attack == 425) {
            icon = 21;
        } else if (attack == 430) {
            icon = 22;
        } else if (type == 8) {
            if (buttons == 1) {
                icon = kIconFirst;
            } else if (buttons == 2) {
                icon = kIconSecond;
            }
        } else if (icon == kIconNone && category >= 39 && category <= 41 && buttons == 4 && type == 2 &&
                   attack >= 512 && attack <= 513) {
            icon = 6;
        }
        break;
    case 5:
        icon = 6;
        break;
    case 9:
        if (buttons & 1) {
            icon = 11;
        } else if (buttons & 2) {
            icon = 12;
        }
        break;
    case 7:
        switch (attack) {
        case 700:
        case 710:
        case 713:
        case 716:
            icon = 24;
            break;
        case 701:
        case 702:
        case 703:
        case 704:
            if (m_attack510 == 700) return;
            icon = 24;
            break;
        default:
            icon = lever == 0x10 ? 15 : 8;
            break;
        }
        break;
    }

    // Some skills show other icons for their attacks.
    if (skill) {
        std::string name = skill;
        std::string jan = "JAN";
        std::string rkt = "RKT";
        std::string hai = "HAI";
        std::string hpe = "HPE";
        std::string hpc = "HPC";
        std::string sv1 = "SV1";
        const int number = attack % 100;
        if (name == jan) {
            switch (number) {
            case 1:
                icon = kIconFirst;
                break;
            case 2:
                icon = kIconSecond;
                break;
            case 3:
                icon = kIconThird;
                break;
            }
        }
        if (name == rkt) {
            if (icon == kIconFirst) icon = kIconNone;
        }
        if (name == hai) {
            if (number == 1) icon = kIconNone;
        }
        if (name == hpe || name == hpc) {
            switch (number) {
            case 0:
                icon = kIconArrow2;
                arrow = 1;
                break;
            case 8:
                icon = 29;
                break;
            case 10:
                icon = 30;
                break;
            case 13:
                icon = 31;
                break;
            case 15:
            case 19:
            case 20:
                icon = 32;
                break;
            }
        }
        if (name == sv1) {
            if (number == 21 && icon == 14) {
                icon = kIconSecond;
            } else if (icon == 13) {
                if (number == 10) {
                    icon = 33;
                } else if (number == 11) {
                    icon = 34;
                }
            }
        }
    }

    switch (category) {
    case 0:
    case 1:
    case 2:
    case 8:
    case 9:
    case 17:
    case 18:
    case 21:
    case 24:
    case 25:
    case 26:
        if (attack == 725) icon = 25;
        break;
    case 11:
        switch (attack) {
        case 310:
            icon = 26;
            break;
        case 377:
            icon = 27;
            break;
        }
        break;
    case 12:
        if (attack == 330) icon = 28;
        break;
    case 14:
        if (attack >= 481 && attack <= 484) icon = kIconNone;
        break;
    }

    if (hidden) {
        icon = kIconNone;
        arrow = 0;
    }
    AddLine(icon, arrow, attack, type, count, repeat);
}

void HudSub_08::SetSprite(int index, void* provider, void* auxiliary, int part) {
    if (m_sprites08[index] != nullptr || part < 0) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite;
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites08[index] = sprite;
    m_parts18[index] = part;
}

void HudSub_08::Show() {
    for (int i = 0; i < kSprites; ++i) {
        if (kParts[i] < 0) continue;
        Sprite::Sprite* sprite = m_sprites08[i];
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        sprite->SetVisible(1);
    }
    m_flags00 &= ~kFlagHidden;
}

void HudSub_08::AddLine(int icon, int arrow, int attack, int type, int count, int repeat) {
    if (count <= m_count514 && !repeat && m_attack510 == attack) return;
    m_count514 = count;
    m_attack510 = attack;
    if (icon == kIconNone) return;

    Line line = {icon, arrow, attack, type};
    m_lines500.push_back(line);
    s_dropped = m_lines500.size() < kLines ? 0 : s_dropped;
    while (m_lines500.size() > kLines) {
        m_lines500.pop_front();
        s_dropped = (s_dropped + 1) % kLines;
    }

    for (int i = 0; i < m_lines500.size(); ++i) {
        // The newest line is on top.
        int row = m_next4f8 - i;
        if (row < 0) row += kLines;
        if (m_next4f8 == i) {
            if (m_texts28[i].HasSlot()) m_texts28[i].ReleaseSlot();
            m_texts28[i].ConfigureTextSlot(0, L"", 1, 0, 0, 0, 0);
            m_texts28[i].GetParam()->SetWidth(128.0f);
            m_texts28[i].GetParam()->SetHeight(kLineHeight);
            m_texts28[i].GetParam()->SetFloat18(0.0f);
            m_texts28[i].GetParam()->SetFloat1c(1.0f);
            m_texts28[i].GetParam()->SetFloat20(1.0f);
            m_texts28[i].GetParam()->SetFloat24(1.0f);
            m_texts28[i].GetParam()->SetWord28(0);
            m_texts28[i].GetParam()->SetWord2c(0);
            m_texts28[i].GetParam()->SetWord30(0);
            std::wstring space = L" ";
            std::wstring icons;
            sub_1401ce4f0(&icons, m_lines500.back().icon, m_lines500.back().arrow);
            m_texts28[i].SetHtmlText((space + icons).c_str());
            m_texts28[i].GetParam()->SetFloat08(kLeft);
            m_texts28[i].GetParam()->SetFloat0c(row * kLineHeight + kTop);
        } else {
            m_texts28[i].GetParam()->SetFloat08(kLeft);
            m_texts28[i].GetParam()->SetFloat0c(row * kLineHeight + kTop);
        }
        m_texts28[i].RefreshParameters();
    }
    m_next4f8 = (m_next4f8 + 1) % kLines;
}
}}}
