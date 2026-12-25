#include "XG/Heap.h"
#include "Game/Menu/PhotoFilter.h"
#include "Game/PhotoData.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Menu/PhotoButton.h"
#include "Drv/Action.h"
#include "Drv/ActionMap.h"
#include "Drv/Drv.h"
#include "PostFx/PostFxInterface.h"
#include <cstdlib>
#include <cwchar>
#include <string>

// Drv.h pulls in <objbase.h>, which defines this as struct.
#undef interface

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace PostFx {
// The game links one copy of each: 0x140154ba0 and 0x140158670.
extern template void PostFxStateMgrYebis::GetState(PostFxState_Yebis&, unsigned int);
extern template void PostFxStateMgrYebis::UpdateState(const PostFxState_Yebis&, unsigned int);
}}  // namespace XG::PostFx

namespace XG { namespace Game { namespace Menu {
// GUESS: names. The filter presets of PhotoData.
struct PhotoFilterPreset {
    int id;
    float value04;
    float value08;
    float brightness;
    float value10;
    float depth;
    float value18;
    float value1c;
    int unknown20;
    int value24;
    char name[0x10];  // message key
};
struct PhotoFilterTable {
    unsigned char unknown00[8];
    int count;
};
PhotoFilterPreset* sub_1407a0c30(const PhotoFilterTable* table, int index);

const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_1402eda20(unsigned int key);     // key triggered or repeated
int sub_1402ef020(unsigned int button);  // pad button triggered or repeated

typedef PostFx::PostFxState_Yebis State;

namespace {
inline const PhotoFilterTable* GetPresets() {
    return static_cast<const PhotoFilterTable*>(PhotoData::GetInstancePtr()->GetFilterPresets());
}

const char* s_action_map = "PhotoFilter";
const char* s_action_names[6] = {"UP_DOWN", "LEFT_RIGHT", "UP", "DOWN", "LEFT", "RIGHT"};
const wchar_t* s_item_names[8] = {L"PHO_FIL_01_001", L"PHO_FIL_01_002", L"PHO_FIL_01_003", L"PHO_FIL_01_004",
                                  L"PHO_FIL_01_006", L"PHO_FIL_01_007", L"PHO_FIL_01_008", L"PHO_FIL_01_009"};
const Drv::ActionType kActionTypes[6] = {Drv::ActionType(3), Drv::ActionType(2)};
const int kActionButtons[6] = {-1, -1, 0x1000, 0x2000, 0x4000, 0x8000};

inline PostFx::PostFxStateMgrYebis* GetStateMgr() {
    return PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
}
inline void SetScreenState(PostFx::PostFxStateMgrYebis* mgr, const State& state, unsigned int screen) {
    if (mgr->m_states && screen < mgr->m_screen_num) mgr->m_states[screen] = state;
}
inline int ColorsDiffer(const Eva::EmColor& a, const Eva::EmColor& b) {
    return Battle::VectorsDiffer(reinterpret_cast<const Eva::EmVector*>(&a), reinterpret_cast<const Eva::EmVector*>(&b));
}
template <class T>
inline const T& Max(const T& a, const T& b) {
    if (a > b) return a;
    return b;
}
inline float MaxOf(float a, float b) { return a > b ? a : b; }
template <class T>
inline const T& Min(const T& a, const T& b) {
    if (a > b) return b;
    return a;
}

inline void CallMovie(Common::OggyUiPrefix* ui, std::uintptr_t function, int count = 0,
                      const void* arguments = nullptr) {
    ui->interface->set_member(ui, function, nullptr, count, arguments);
}
}  // namespace

inline void PhotoFilter::RestoreState() {
    PostFx::PostFxStateMgrYebis* mgr = GetStateMgr();
    if (mgr) {
        mgr->UpdateState(m_original2a0, 0);
        m_is_applied260 = 0;
    }
}

PhotoFilter::~PhotoFilter() {
    Drv::DeleteActionMap(s_action_map);
    if (m_button590) {
        delete m_button590;
        m_button590 = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_char_files);
    RestoreState();
}

void PhotoFilter::vf11(Eva::EmDrawContext* ctx) {
    if (!HasStateMask(1)) return;
    OggyBase::vf11(ctx);
    if (m_button590) m_button590->vf11(ctx);
}

int PhotoFilter::IsSameState(const State& a, const State& b) {
    
    for (unsigned int i = 0; i < State::ENABLE_NUM; ++i) {
        if (a.enables[i] != b.enables[i]) return 0;
    }
    if (a.u14 != b.u14) return 0;
    if (a.u18 != b.u18) return 0;
    if (a.u1c != b.u1c) return 0;
    if (a.u20 != b.u20) return 0;
    if (a.unk24_enable != b.unk24_enable) return 0;
    if (a.depth_factor_range_near != b.depth_factor_range_near) return 0;
    if (a.u2c != b.u2c) return 0;
    if (a.depth_factor_mode != b.depth_factor_mode) return 0;
    if (a.u34 != b.u34) return 0;
    if (a.velocity_scale != b.velocity_scale) return 0;
    if (a.u3c != b.u3c) return 0;
    if (a.u40 != b.u40) return 0;
    if (a.u44 != b.u44) return 0;
    if (a.u48 != b.u48) return 0;
    if (Battle::VectorsDiffer(&a.u50, &b.u50)) return 0;
    if (a.u60 != b.u60) return 0;
    if (a.u64 != b.u64) return 0;
    if (a.u68 != b.u68) return 0;
    if (a.u6c != b.u6c) return 0;
    if (a.u70 != b.u70) return 0;
    if (a.u74 != b.u74) return 0;
    if (a.u78 != b.u78) return 0;
    if (a.u7c != b.u7c) return 0;
    if (a.u80 != b.u80) return 0;
    if (a.u84 != b.u84) return 0;
    if (a.u88 != b.u88) return 0;
    if (a.u8c != b.u8c) return 0;
    if (a.u90 != b.u90) return 0;
    if (a.u94 != b.u94) return 0;
    if (a.u98 != b.u98) return 0;
    if (a.u9c != b.u9c) return 0;
    if (a.ua0 != b.ua0) return 0;
    if (ColorsDiffer(a.ub0, b.ub0)) return 0;
    if (a.uc0 != b.uc0) return 0;
    if (a.uc4 != b.uc4) return 0;
    if (a.uc8 != b.uc8) return 0;
    if (a.ucc != b.ucc) return 0;
    if (a.ud0 != b.ud0) return 0;
    if (Battle::VectorsDiffer(&a.light_shaft_source_pos, &b.light_shaft_source_pos)) return 0;
    if (a.uf0 != b.uf0) return 0;
    if (ColorsDiffer(a.u100, b.u100)) return 0;
    if (a.u110 != b.u110) return 0;
    if (a.u114 != b.u114) return 0;
    if (a.u118 != b.u118) return 0;
    if (a.u11c != b.u11c) return 0;
    if (a.u120 != b.u120) return 0;
    if (a.u124 != b.u124) return 0;
    if (a.u128 != b.u128) return 0;
    if (a.u12c != b.u12c) return 0;
    if (ColorsDiffer(a.u130, b.u130)) return 0;
    if (a.u140 != b.u140) return 0;
    if (a.u144 != b.u144) return 0;
    if (a.u148 != b.u148) return 0;
    if (a.u14c != b.u14c) return 0;
    if (a.u150 != b.u150) return 0;
    if (a.u154 != b.u154) return 0;
    if (a.u158 != b.u158) return 0;
    if (a.u15c != b.u15c) return 0;
    if (a.full_screen_blur_strength != b.full_screen_blur_strength) return 0;
    if (a.unk164 != b.unk164) return 0;
    return 1;
}

void PhotoFilter::Show(int visible) {
    SetStateMask(1, visible);
    if (visible && !m_is_changed258) {
        if (m_preset234 == 0) {
            ReadState(m_original2a0);
        } else {
            LoadPreset(m_preset234);
        }
        UpdatePresetName(0);
    }
    if (m_ui40) {
        if (visible == 1) {
            CallMovie(m_ui40, m_window_start1f0);
        } else {
            CallMovie(m_ui40, m_window_end1f8);
        }
    }
    if (m_button590) {
        if (visible) {
            m_button590->sub_1407a33a0(0xe);
        } else {
            m_button590->sub_1407a33a0(0);
        }
    }
}

// Takes over the state of the screen, unless the menu changed it.
void PhotoFilter::Reset() {
    if (m_is_applied260 && m_is_changed258) return;
    PostFx::PostFxStateMgrYebis* mgr = GetStateMgr();
    if (!mgr) return;
    mgr->GetState(m_current410, 0);
    if (IsSameState(m_original2a0, m_current410)) return;
    m_original2a0 = m_current410;
    m_is_changed258 = 0;
    m_is_applied260 = 0;
    m_preset234 = 0;
}

void PhotoFilter::BindPad(int pad) {
    Drv::DeleteActionMap(s_action_map);
    Drv::IActionMap& map = Drv::CreateActionMap(s_action_map);
    for (int i = 0; i < kActionCount; ++i) {
        Drv::IAction* action = &map.Create(s_action_names[i]);
        const int button = kActionButtons[i];
        const Drv::ActionType type = kActionTypes[i];
        m_actions268[i] = action;
        m_actions268[i]->BindKey(type, pad, button);
    }
    m_pad298 = pad;
}

void PhotoFilter::UpdateButton(float elapsed) {
    if (!m_button590) return;
    m_button590->sub_1407a33a0(0);
    m_button590->vf09(elapsed);
}

void PhotoFilter::MoveLineCursor() {
    Common::OggyUiNumberPrefix value;
    value.type = 4;
    value.number = m_line230;
    CallMovie(m_ui40, m_move_line_cursor218, 1, &value);
}

void PhotoFilter::Refresh() {
    if (m_preset234 != 0 || m_is_changed258) ApplyParams();
}

void PhotoFilter::Restore() {
    if (m_ui40) RestoreState();
}

// Shows a state on the screen and in the parameter lines.
void PhotoFilter::ReadState(const State& state) {
    PostFx::PostFxStateMgrYebis* mgr = GetStateMgr();
    if (mgr) {
        m_is_applied260 = !IsSameState(m_original2a0, state);
        mgr->UpdateState(state, 0);
    }
    for (int i = 0; i < kParamCount; ++i) {
        switch (i) {
        case kParam0:
            m_params238[kParam0] = state.u70 / 3.6f;
            break;
        case kParam1:
            m_params238[kParam1] = state.u74 / 0.025f;
            break;
        case kParamBrightness:
            m_params238[kParamBrightness] = 50.0f;
            break;
        case kParam3:
            m_params238[kParam3] = state.u14 / 0.1f;
            break;
        case kParamDepth:
            m_params238[kParamDepth] =
                100.0f / MaxOf(m_original2a0.depth_factor_range_near, 100.0f) * state.depth_factor_range_near;
            break;
        case kParam5:
            if (state.u34 >= 0 && state.u34 <= 2) {
                m_params238[kParam5] = state.u34 * 50.0f;
            } else {
                m_params238[kParam5] = 100.0f;
            }
            break;
        case kParam6:
            if (state.u11 == 1) {
                m_params238[kParam6] = state.u15c * 50.0f;
            } else {
                m_params238[kParam6] = 0.0f;
            }
            break;
        case kParam7:
            if (state.u0c == 1) {
                m_params238[kParam7] = state.uc4 * 20.0f;
            } else {
                m_params238[kParam7] = 0.0f;
            }
            break;
        }
    }
}

// Writes the parameter lines to the state of the screen.
void PhotoFilter::ApplyParams() {
    PostFx::PostFxStateMgrYebis* mgr = GetStateMgr();
    if (!mgr) return;
    State state;
    mgr->GetState(state, 0);
    for (int i = 0; i < kParamCount; ++i) {
        switch (i) {
        case kParam0:
            state.u70 = m_params238[kParam0] * 3.6f;
            break;
        case kParam1:
            state.u74 = m_params238[kParam1] * 0.025f;
            break;
        case kParamBrightness: {
            const float scale = m_params238[kParamBrightness] * 0.015f + 0.25f;
            switch (m_preset234) {
            case 1:
            case 9:
                state.u78 = scale * 0.941f;
                state.u7c = scale * 0.784f;
                state.u80 = scale * 0.569f;
                state.u90 = 0.0f;
                state.u94 = 0.0f;
                state.u98 = 0.0f;
                state.u9c = 6500.0f;
                break;
            case 2:
            case 7:
                state.u78 = scale;
                state.u7c = scale;
                state.u80 = scale;
                state.u90 = 0.0f;
                state.u94 = 0.0f;
                state.u98 = 0.0f;
                state.u9c = 6500.0f;
                break;
            default:
                state.u78 = scale * m_original2a0.u78;
                state.u7c = scale * m_original2a0.u7c;
                state.u80 = scale * m_original2a0.u80;
                state.u90 = m_original2a0.u90;
                state.u94 = m_original2a0.u94;
                state.u98 = m_original2a0.u98;
                state.u9c = m_original2a0.u9c;
                break;
            }
            break;
        }
        case kParam3:
            state.u14 = m_params238[kParam3] * 0.1f;
            break;
        case kParamDepth:
            state.u01 = 0;
            state.depth_factor_range_near =
                Max(m_original2a0.depth_factor_range_near, 100.0f) * 0.01f * m_params238[kParamDepth];
            break;
        case kParam5:
            state.depth_factor_mode = 0;
            state.u34 = static_cast<int>(m_params238[kParam5] * 0.01f * 2.0f);
            if (m_is_changed258 && state.u34 != m_original2a0.u34) {
                if (m_params238[kParam5] >= 1.0f || m_original2a0.u02) {
                    state.u02 = true;
                } else {
                    state.u02 = false;
                }
                if (state.u0e) state.u02 = true;
            }
            break;
        case kParam6:
            state.u15c = m_params238[kParam6] * 0.02f;
            if (m_is_changed258 && state.u15c != m_original2a0.u15c) {
                if (m_params238[kParam6] >= 1.0f || m_original2a0.u11) {
                    state.u11 = true;
                } else {
                    state.u11 = false;
                }
                if (state.u0e) state.u02 = true;
            }
            break;
        case kParam7:
            state.uc4 = m_params238[kParam7] * 0.05f;
            if (m_is_changed258 && state.uc4 != m_original2a0.uc4) {
                if (m_params238[kParam7] >= 1.0f || m_original2a0.u0c) {
                    state.u0c = true;
                } else {
                    state.u0c = false;
                }
                if (state.u0e) state.u02 = true;
            }
            break;
        }
    }
    if (m_preset234 == 3) {
        state.u84 = 1.3f;
        state.u88 = 1.3f;
        state.u8c = 1.3f;
    } else if (m_preset234 == 5 || m_preset234 == 8) {
        state.u09 = true;
        state.u148 = 1.6f;
        state.u14c = 1.1f;
        state.u10 = true;
    }
    m_is_applied260 = !IsSameState(m_original2a0, state);
    SetScreenState(mgr, state, 0);
}

void PhotoFilter::LoadPreset(int preset) {
    if (!PhotoData::GetInstancePtr()) return;
    const PhotoFilterTable* table = GetPresets();
    if (!table) return;
    const PhotoFilterPreset* data = sub_1407a0c30(table, preset);
    if (!data) return;
    PostFx::PostFxStateMgrYebis* mgr = GetStateMgr();
    if (!mgr) return;
    mgr->UpdateState(m_original2a0, 0);
    m_is_applied260 = 0;
    State state;
    mgr->GetState(state, 0);
    state.u70 = data->value04;
    state.u74 = data->value08;
    state.u14 = data->value10;
    state.depth_factor_range_near = data->depth;
    state.depth_factor_mode = m_original2a0.depth_factor_mode;
    state.u34 = data->value24;
    state.u15c = data->value18;
    if (data->value18 != 0.0f) state.u11 = true;
    state.uc4 = data->value1c;
    if (data->value1c != 0.0f) state.u0c = true;
    ReadState(state);
    m_params238[kParamBrightness] = (data->brightness - 0.25f) / 0.015f;
}

void PhotoFilter::UpdatePresetName(int is_changed) {
    std::wstring text;
    Common::OggyUiNumberPrefix value;
    value.type = 6;
    if (is_changed) {
        const wchar_t* key;
        switch (m_preset234) {
        case 1: key = L"PHO_FIL_00_009"; break;
        case 2: key = L"PHO_FIL_00_010"; break;
        case 3: key = L"PHO_FIL_00_011"; break;
        case 4: key = L"PHO_FIL_00_012"; break;
        case 5: key = L"PHO_FIL_00_013"; break;
        case 6: key = L"PHO_FIL_02_001"; break;
        case 7: key = L"PHO_FIL_02_003"; break;
        case 8: key = L"PHO_FIL_02_005"; break;
        case 9: key = L"PHO_FIL_02_007"; break;
        default: key = L"PHO_FIL_00_002"; break;
        }
        text = sub_14066d170(this, key, 0, 0);
        value.wide_string = text.c_str();
        value.length = static_cast<int>(wcslen(text.c_str()));
    } else if (m_preset234 == 0) {
        text = sub_14066d170(this, L"PHO_FIL_00_003", 0, 0);
        value.wide_string = text.c_str();
        value.length = static_cast<int>(wcslen(text.c_str()));
    } else if (PhotoData::GetInstancePtr()) {
        const PhotoFilterTable* table = GetPresets();
        if (table) {
            const PhotoFilterPreset* data = sub_1407a0c30(table, m_preset234);
            if (data) {
                wchar_t key[0x10];
                mbstowcs(key, data->name, 0x10);
                text = sub_14066d170(this, key, 0, 0);
                value.wide_string = text.c_str();
                value.length = static_cast<int>(wcslen(text.c_str()));
            }
        }
    }
    if (m_ui40) CallMovie(m_ui40, m_set_preset_name200, 1, &value);
}

void PhotoFilter::UpdateInput() {
    const int line = m_line230;
    const int preset = m_preset234;
    const int left = sub_1402ef020(0x4000) || sub_1402eda20(0xcb) || sub_1402eda20(0x1e);
    const int right = sub_1402ef020(0x8000) || sub_1402eda20(0xcd) || sub_1402eda20(0x20);
    const int up = sub_1402ef020(0x1000) || sub_1402eda20(0xc8) || sub_1402eda20(0x11);
    const int down = sub_1402ef020(0x2000) || sub_1402eda20(0xd0) || sub_1402eda20(0x1f);
    if (up) {
        --m_line230;
    } else if (down) {
        ++m_line230;
    } else if (m_line230 == kPresetLine) {
        if (left == 1) {
            --m_preset234;
            if (m_preset234 < 0) {
                const PhotoFilterTable* table = GetPresets();
                if (table) m_preset234 = table->count;
            }
        } else if (right == 1) {
            ++m_preset234;
            const PhotoFilterTable* table = GetPresets();
            if (table && m_preset234 > table->count) m_preset234 = 0;
        }
    } else {
        float step = left ? -2.0f : right ? 2.0f : 0.0f;
        if (m_line230 == kParam5 + 1) {
            step *= 25.0f;
        } else if (m_line230 == kParam0 + 1 || m_line230 == kParamDepth + 1) {
            step *= 0.5f;
        }
        const int index = m_line230 - 1;
        if (index >= 0 && index <= 7) m_params238[index] += step;
        if (step != 0.0f) m_is_changed258 = 1;
    }
    if (preset == m_preset234 && m_is_changed258 && (left || right)) {
        PlayIndexedMenuSound(3);
        UpdatePresetName(1);
    }
    if (line == m_line230 && preset == m_preset234) return;
    if (m_line230 <= -1) {
        m_line230 = kLineCount - 1;
    } else if (m_line230 >= kLineCount) {
        m_line230 = 0;
    }
    if (line != m_line230) {
        PlayIndexedMenuSound(3);
        MoveLineCursor();
    }
    if (preset != m_preset234) {
        PlayIndexedMenuSound(3);
        if (left == 1) CallMovie(m_ui40, m_animate_preset_arrow_l208);
        if (right == 1) CallMovie(m_ui40, m_animate_preset_arrow_r210);
        if (m_preset234 == 0) {
            ReadState(m_original2a0);
            m_is_changed258 = 0;
        } else {
            LoadPreset(m_preset234);
            m_is_changed258 = 1;
        }
        UpdatePresetName(0);
    }
}

inline void PhotoFilter::SendParam(unsigned int index) {
    if (index > 7) return;
    const int number = static_cast<int>(m_params238[index]);
    Common::OggyUiNumberPrefix values[2];
    values[0].type = 4;
    values[0].number = static_cast<int>(index);
    values[1].type = 4;
    values[1].number = number;
    CallMovie(m_ui40, m_set_filter_param220, 2, values);
}

void PhotoFilter::UpdateParams() {
    for (int i = 0; i < kParamCount; ++i) {
        m_params238[i] = Max(Min(m_params238[i], 100.0f), 0.0f);
    }
    ApplyParams();
    for (int i = 0; i < kParamCount; ++i) {
        SendParam(i);
    }
}

void PhotoFilter::StateLoad(float elapsed) {
    if (!Battle::AreCharacterFilesReady(&m_char_files)) return;
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 3, 0, 0);
        m_window_start1f0 = m_ui40->interface->lookup(m_ui40, "filterWindowStart");
        m_window_end1f8 = m_ui40->interface->lookup(m_ui40, "filterWindowEnd");
        m_set_preset_name200 = m_ui40->interface->lookup(m_ui40, "filterSetPresetName");
        m_animate_preset_arrow_l208 = m_ui40->interface->lookup(m_ui40, "filterAnimatePresetArrowL");
        m_animate_preset_arrow_r210 = m_ui40->interface->lookup(m_ui40, "filterAnimatePresetArrowR");
        m_move_line_cursor218 = m_ui40->interface->lookup(m_ui40, "filterMoveLineCursor");
        m_set_filter_param220 = m_ui40->interface->lookup(m_ui40, "filterSetFilterParam");
        m_set_filter_item_name228 = m_ui40->interface->lookup(m_ui40, "filterSetFilterItemName");
        CallMovie(m_ui40, m_window_start1f0);
        MoveLineCursor();
        for (int i = 0; i < kParamCount; ++i) {
            Common::OggyUiNumberPrefix values[2];
            values[0].type = 4;
            values[0].number = i;
            values[1].type = 6;
            const std::wstring text = sub_14066d170(this, s_item_names[i], 0, 0);
            values[1].wide_string = text.c_str();
            values[1].length = static_cast<int>(wcslen(text.c_str()));
            CallMovie(m_ui40, m_set_filter_item_name228, 2, values);
        }
        UpdatePresetName(0);
    }
    if (m_button590) m_button590->sub_1407a33a0(0xe);
    m_state580 = &PhotoFilter::StateMain;
}

void PhotoFilter::StateMain(float elapsed) {
    UpdateInput();
    UpdateParams();
    if (m_button590) {
        m_button590->sub_1407a33a0(0xe);
        m_button590->vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
