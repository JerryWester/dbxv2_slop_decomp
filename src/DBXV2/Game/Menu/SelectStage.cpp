#include "XG/Heap.h"
#include "Game/Menu/SelectStage.h"
#include "ao/Account.h"
#include "Eva/EmDrawContext.h"
#include "Game/Menu/CmnBg.h"
#include "Job/Helper.h"

// The name/texture arrays use the shared out-of-line string constructor,
// destructor and assign(const wchar_t*) copies (0x1401bf220, sub_140049330,
// sub_140158980).
namespace std {
extern template basic_string<wchar_t>::basic_string() noexcept;
extern template basic_string<wchar_t>::~basic_string();
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names. Common::OggyBase helpers (implementations external).
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c7560(OggyBase* self, int index, int value);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
int sub_14066d590(OggyBase* self);
int sub_14066d5d0(OggyBase* self);
void sub_14066d850(OggyBase* self, int value);
void sub_140656490(ButtonGuide* guide, int page, int first, int second);

// GUESS: names. FesReceptionState helpers used for the stage thumbnails.
int sub_1401db030(const FesReceptionState* state);
void sub_14068e650(FesReceptionState* state, int kind, int first);
void sub_14068d560(FesReceptionState* state, std::wstring* name, int kind, int id, void* first, int second,
                   void* third);

// GUESS: names. TitleCmn methods on the menu service's title bar.
void sub_1406971d0(void* title, int value, int title_id);  // TitleCmn::SetValueAndTitle
void sub_1406970e0(void* title);                            // TitleCmn::SetTitleEnd

// GUESS: names. MenuOption helpers.
void sub_1405854e0(MenuOption* option, void* settings);
int sub_140584d30(MenuOption* option);

// GUESS: names. Input queries.
int sub_1402ed9e0(int key);
int sub_1402eef50(int pad, int mask);

// GUESS: names. Save data and unlock queries.
void* sub_140828ca0(void* saves, int index);
void* sub_140828c10(void* saves, int index);
void* sub_140020b50(void* save);
int sub_14084f220(void* save, int stage);
void sub_14084f330(void* save, int stage);
int sub_1402b9d50(int id, int value);
const wchar_t* GetStageName(void* table, int stage);  // 0x140678ed0

// GUESS: names. Quest progress lookups.
struct SelectStageQuestEntry {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual int GetKind();
};
int sub_1408447b0(void* quests, int group, int first);
SelectStageQuestEntry* sub_140841b30(void* quests, int group, int index);
int sub_140808750(void* table, int group, int index);
short sub_1408087b0(void* table, int group, int index, int slot);
struct SelectStageGameState {
    unsigned char m_pad000[0x928];
    void* m_table928;
};
extern SelectStageGameState* g_select_stage_game_state;  // dat_1415681b8

struct SelectStageScene {
    void Func4F6360(int value);  // sub_1404f6360
};
extern SelectStageScene* g_select_stage_scene;  // dat_141568300
extern void* g_select_stage_saves;               // dat_141568310

void sub_1403638f0(int first, int second, int third, int fourth, void* fifth, void* sixth, void* seventh,
                   float eighth, int ninth, int tenth, int eleventh);
extern const float g_select_stage_fade_sec;  // dat_140f66540

extern const char* const g_select_stage_files[2];  // dat_1414bd5f8
extern const int g_select_stage_ids[SelectStage::kStageCount];  // dat_140fa8020

// GUESS: names. Stages unlocked by an id (negative = always available).
struct SelectStageUnlock {
    int stage;
    int unlock;
};
extern const SelectStageUnlock g_select_stage_unlocks[9];  // dat_1410cd5e0

// Same view of the two-number event SelectCharacter reads.
struct SelectStageEvent {
    OggyEventPrefix first;
    unsigned char unknown30[0x18];
    double second_number;
};

SelectStage::SelectStage(int mode, int no_option, int counter, void* settings, int load_background)
    : OggyBaseSe(2, 0x10d),
      m_mode(mode),
      m_flags(0),
      m_selected(-1),
      m_counter(counter),
      m_value200(-1),
      m_guide(nullptr),
      m_load_background(load_background),
      m_settings(settings),
      m_option_enabled(no_option == 0),
      m_option_allowed(0),
      m_option(nullptr),
      m_guide_page(0),
      m_title_value(0x47) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_select_stage_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    vf05();
    m_guide = XG_NEW ButtonGuide();
    m_guide_page = no_option == 0 ? 0x2e : 0x30;
    sub_140656490(m_guide, m_guide_page, 0, 0);
    CmnBg* background = g_select_stage_menu_service->GetCmnBg();
    if (load_background) {
        g_select_stage_menu_service->LoadBackground();
        if (background == nullptr) {
            background = g_select_stage_menu_service->GetCmnBg();
        }
        background->Load(0);
    }
    if (background != nullptr) {
        background->SetLayerEnabled(1, 0);
    }
    m_fes.RequestTextures(2, 0, 0);
    if (no_option) {
        m_flags |= kFlagNoOption;
    } else {
        m_flags &= ~kFlagNoOption;
    }
    sub_1402c7560(this, 0x17, 1);
}

void SelectStage::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        OggyBase::vf14(event);
        m_selected = static_cast<int>(event->first_number);
        if (m_selected >= 0) {
            m_selected = g_select_stage_ids[m_selected];
        }
    }
}

void SelectStage::vf17(const OggyEventPrefix* event_arg) {
    const SelectStageEvent* event = reinterpret_cast<const SelectStageEvent*>(event_arg);
    if (event->first.value_count >= 1) {
        int value = static_cast<int>(event->second_number);
        switch (static_cast<int>(event->first.first_number)) {
        case 0:
            m_value200 = value;
            break;
        case 1: {
            void* save = sub_140828ca0(g_select_stage_saves, -1);
            if (save != nullptr && value >= 0) {
                int stage = g_select_stage_ids[value];
                sub_14084f330(sub_140020b50(save), stage);
            }
            break;
        }
        case 2:
            sub_1403638f0(0, value, -1, 0, nullptr, nullptr, nullptr, g_select_stage_fade_sec, 0, 0, 0);
            break;
        case 3:
            m_option_allowed = value != 0;
            break;
        }
    }
}

void SelectStage::SetFlag(int mask, int enable) {
    if (enable) {
        m_flags |= mask;
    } else {
        m_flags &= ~mask;
    }
}

void SelectStage::vf09(float elapsed) {
    CmnBg* background = g_select_stage_menu_service->GetCmnBg();
    if (background != nullptr && !background->Setup()) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) return;
        if (!sub_1401db030(&m_fes)) return;
        if (m_guide != nullptr && !m_guide->vf07()) return;
        sub_14068e650(&m_fes, 2, 0);
        OggyBase::vf08(1, static_cast<unsigned int>(-1), 2);
        if (void* title = g_select_stage_menu_service->GetTitle()) {
            int value = 0x47;
            if (m_flags & kFlagTitle48) {
                value = 0x48;
            } else if (m_flags & kFlagTitle49) {
                value = 0x49;
            }
            m_title_value = value;
            sub_1406971d0(title, value, 0xa7);
        }
        if (background != nullptr && !background->IsPlaying()) {
            background->Play();
        }
        UpdateStages();
        if (!(m_flags & kFlagNoOption) && m_mode == 1 && g_select_stage_scene != nullptr) {
            g_select_stage_scene->Func4F6360(1);
        }
        return;
    }

    int pad = ao::Account::GetInstance()->GetUserId();
    if (!sub_1402ed9e0(0x39) && !sub_1402eef50(pad, 0x800000)) {
        OggyBase::vf09(elapsed);
    }
    void* title = g_select_stage_menu_service->GetTitle();
    if (title != nullptr && sub_14066d590(this) && !(m_flags & kFlagEnded)) {
        sub_1406970e0(title);
    }
    if (m_guide != nullptr) {
        if (sub_14066d590(this) && !(m_flags & kFlagEnded)) {
            sub_140656490(m_guide, 0, 0, 0);
        }
        m_guide->vf09(elapsed);
    }
    if (m_option_enabled) {
        if (m_option != nullptr) {
            m_option->vf09(elapsed);
        }
        if (IsSuspended()) pad = -1;
        if (m_option_allowed && pad != -1) {
            if ((sub_1402eef50(pad, 0x800000) || sub_1402ed9e0(0x39)) && m_option == nullptr) {
                m_option = XG_NEW MenuOption(9, 3);
                sub_1405854e0(m_option, m_settings);
                if (sub_14066d5d0(this)) sub_14066d850(this, 0);
                sub_140656490(m_guide, 0, 0, 0);
            }
            if (m_option != nullptr && sub_140584d30(m_option)) {
                sub_14066d850(this, 1);
                sub_140656490(m_guide, m_guide_page, 0, 0);
                if (void* menu_title = g_select_stage_menu_service->GetTitle()) {
                    sub_1406971d0(menu_title, m_title_value, 0xa7);
                }
                if (m_option != nullptr) {
                    delete m_option;
                    m_option = nullptr;
                }
            }
        }
    }
    if (sub_14066d590(this)) {
        m_flags |= kFlagEnded;
        if (g_select_stage_scene != nullptr) {
            g_select_stage_scene->Func4F6360(0);
        }
    }
}

void SelectStage::vf02(void* job_arg) {
    Job::HandlePrefix* job = static_cast<Job::HandlePrefix*>(job_arg);
    SelectStage* target = static_cast<SelectStage*>(job->GetTarget());
    if (!target) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(m_priority6c);
    device->ApplyPriority();
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    if (context != nullptr) {
        target->OggyBase::vf11(context);
        if (target->m_guide != nullptr) target->m_guide->vf11(context);
        if (target->m_option != nullptr && !target->m_option->IsSuspended()) {
            target->m_option->vf11(context);
        }
    }
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
}

void SelectStage::UpdateStages() {
    int show_counter = 1;
    if (m_flags & kFlagNoOption) {
        m_counter += 5;
        show_counter = 0;
    } else {
        m_counter = -1;
    }
    sub_1402c82a0(this, 0, show_counter);
    sub_1402c82a0(this, 1, m_mode);
    void* save = sub_140828ca0(g_select_stage_saves, -1);
    for (int i = 0; i < kStageCount; ++i) {
        int stage = g_select_stage_ids[i];
        if (const wchar_t* name = GetStageName(g_select_stage_menu_service->GetStageTable(), stage)) {
            m_names[i].assign(name);
        }
        sub_1402c8340(this, 2 + i, m_names[i].c_str());

        int unlocked;
        if (stage == -1) {
            unlocked = 0;
        } else {
            bool listed = false;
            unsigned int index = 0;
            for (const SelectStageUnlock* entry = g_select_stage_unlocks; index < 9; ++index, ++entry) {
                if (stage == entry->stage) {
                    listed = true;
                    int unlock = entry->unlock;
                    unlocked = unlock < 0 || sub_1402b9d50(unlock, 1) != 0;
                    break;
                }
            }
            if (!listed) {
                unlocked = 0;
                SelectStageGameState* state = g_select_stage_game_state;
                void* quests = sub_140828c10(g_select_stage_saves, -1);
                for (int group = 0; group < 0x13; ++group) {
                    int count = sub_1408447b0(quests, group, 0);
                    for (int index = 0; index < count; ++index) {
                        SelectStageQuestEntry* quest = sub_140841b30(quests, group, index);
                        if (quest == nullptr || quest->GetKind() != 3) continue;
                        int slots = sub_140808750(state->m_table928, group, index);
                        for (int slot = 0; slots > slot; ++slot) {
                            int quest_stage = sub_1408087b0(state->m_table928, group, index, slot);
                            if (quest_stage != -1 && stage == quest_stage) {
                                unlocked = 1;
                                break;
                            }
                        }
                    }
                }
            }
        }
        sub_1402c82a0(this, 0x29 + i, unlocked);
        int clear_rank = sub_14084f220(sub_140020b50(save), stage);
        sub_1402c82a0(this, 0x77 + i, clear_rank);
        sub_14068d560(&m_fes, &m_textures[i], 2, stage, nullptr, 0, nullptr);
        if (!m_textures[i].empty()) {
            sub_1402c8340(this, 0x50 + i, m_textures[i].c_str());
        }
    }
    sub_1402c82a0(this, 0x9e, m_counter);
    sub_1402c82a0(this, 0x9f, 0);
    sub_1402c82a0(this, 0xa0, sub_1402b9d50(5, 1) != 0);
    sub_1402c82a0(this, 0xa1, sub_1402b9d50(6, 1) != 0);
    sub_1402c82a0(this, 0xa2, sub_1402b9d50(7, 1) != 0);
    sub_1402c82a0(this, 0xa3, sub_1402b9d50(8, 1) != 0);
    sub_1402c82a0(this, 0xa4, sub_1402b9d50(0x1f, 1) != 0);
    sub_1402c82a0(this, 0xa5, sub_1402b9d50(0x2c, 1) != 0);
    sub_1402c82a0(this, 0xa6, sub_1402b9d50(0x32, 1) != 0);
    sub_1402c82a0(this, 0xa7, sub_1402b9d50(0x3d, 1) != 0);
    sub_1402c82a0(this, 0xa8, sub_1402b9d50(0x40, 1) != 0);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
