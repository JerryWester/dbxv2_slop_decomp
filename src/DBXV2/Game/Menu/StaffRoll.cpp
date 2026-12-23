#include "Game/Menu/StaffRoll.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Menu/MenuListenerJob.h"
#include "Game/Menu/PopupPause.h"
#include "Game/Sound/System.h"
#include "XG/OggyManager.h"
#include "Afx/IFramework.h"
#include <cstddef>

namespace XG {
namespace Drv { namespace Keybd { XGCORE_API int IsKeyDown(int key); } }
namespace Game {
namespace Common {
float GetFrameDelta();       // 0x1402a70b0
int IsLastFrameworkFrame();  // 0x1402a72a0
namespace Pad { int IsHeld(unsigned int buttons); }  // 0x1402eef20
}
namespace Sound {
void StopBankType(int bank_type, int release_ms);  // 0x140364060
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float maximum, int unused40, int unused48, int flags);
}
int sub_1402b9d50(int id, int value);
int sub_1402b9920();  // GUESS: the language
namespace Menu {
namespace {

inline void SetPriority(Eva::EmDrawContext* context, unsigned int priority) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityUser(priority);
    device->ApplyPriority();
}
inline float Max(float a, float b) { return a > b ? a : b; }
inline float Min(float a, float b) { return a < b ? a : b; }

// A channel from 0 to 255.
inline unsigned int ToByte(float v) {
    if (v < 0.0f) v = 0.0f;
    const unsigned int u = static_cast<unsigned int>(v);
    return u < 255 ? u : 255;
}

const float kRowHeight = 32.0f;
const float kScreenBottom = 786.0f;
const int kBank_Credits = 0x281;

}  // namespace

StaffRoll::StaffRoll()
    : m_state(kState_Load),
      m_unk002c(0),
      m_is_visible(0),
      m_is_skipped(0),
      m_is_finished(0),
      m_unk003c(0),
      m_chara_files(7),
      m_head(nullptr),
      m_lines(nullptr),
      m_unk18d0(-1),
      m_next_line(-1),
      m_unk18ec(-1),
      m_is_background_shown(0),
      m_unk18f4(0),
      m_line_space(0.0f),
      m_unk18fc(0),
      m_unk1900(nullptr),
      m_width1908(0.0f),
      m_height190c(0.0f),
      m_side_space(30.0f),
      m_top_space(10.0f),
      m_has_edge_fade(1),
      m_edge_fade_size(20.0f),
      m_unk1920(0),
      m_background_textures(nullptr),
      m_pause(nullptr),
      m_unk1938(nullptr),
      m_can_skip(0),
      m_was_skipped(0),
      m_is_waiting(0),
      m_fade_color(0.0f),
      m_fade(-1),
      m_wait_time(-1.0f),
      m_picture(nullptr),
      m_picture_sprites(nullptr),
      m_picture_textures(nullptr),
      m_logo(nullptr),
      m_logo_sprites(nullptr),
      m_logo_textures(nullptr) {
    static_assert(offsetof(StaffRoll, m_text) == 0x1960, "text member offset");
    static_assert(offsetof(StaffRoll, m_picture) == 0x1b58, "next known member");
    static_assert(offsetof(StaffRoll, m_sampler) == 0x1b88, "sampler offset");
    Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    m_width1908 = 640.0f;
    m_height190c = static_cast<float>(info.viewport_height);
    m_unk18d8 = 0;
    m_background = 0;
    m_background_align = 0;
    m_background_color.value = 0;
    m_is_background_hidden = 1;
    m_fade_color = 1.0f;
    m_fade_alpha = 0.0f;
    m_fade = kFade_In;
}

StaffRoll::~StaffRoll() {
    g_room_sys_81f0->Func364350(0x281);
    m_sampler.Finalize();
    Clear();
    Battle::ReleaseCharacterFiles(&m_chara_files);

    if (m_background_textures != nullptr) {
        m_background_textures->Uninstantiate();
        m_background_textures = nullptr;
    }
    if (m_pause != nullptr) {
        delete m_pause;
        m_pause = nullptr;
    }
    if (m_picture != nullptr) {
        delete m_picture;
        m_picture = nullptr;
    }
    if (m_picture_sprites != nullptr) {
        m_picture_sprites->Uninstantiate();
        m_picture_sprites = nullptr;
    }
    if (m_picture_textures != nullptr) {
        m_picture_textures->Uninstantiate();
        m_picture_textures = nullptr;
    }
    if (m_logo != nullptr) {
        delete m_logo;
        m_logo = nullptr;
    }
    if (m_logo_sprites != nullptr) {
        m_logo_sprites->Uninstantiate();
        m_logo_sprites = nullptr;
    }
    if (m_logo_textures != nullptr) {
        m_logo_textures->Uninstantiate();
        m_logo_textures = nullptr;
    }

    m_text.ResetBuffer();
    m_text.Reset();
    Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 1);
    Sound::StopBankType(1, 0);
}

void StaffRoll::Draw(Job::HandlePrefix* job) {
    const Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    draw->SetFullScreenSize(info.client_width, info.client_height);
    Eva::EmDrawUtil::SetScreenSize(context, info.client_width, info.client_height);
    shader->SetScreenSize2D(info.client_width, info.client_height);
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(0x2b);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    SetPriority(context, 0);
    Eva::EmDrawUtil::DrawFullScreenRect2D(context, 0xff000000, 0.0f);
    DrawItems(context);
    if (!m_is_background_hidden) {
        const int alpha = m_background_color.a;
        if (m_is_background_shown) {
            const unsigned int next = ToByte(alpha + 25.5f);
            m_background_color.SetA(next);
        } else {
            const unsigned int next = ToByte(alpha - 25.5f);
            m_background_color.SetA(next);
            if (alpha / 255.0f < 0.1f) m_is_background_hidden = 1;
        }
        DrawBackground(context);
    }
    if (m_fade != kFade_None || m_state == kState_End) {
        Eva::EmGeDeviceContext* fade_device = context->GetGeDeviceContext();
        fade_device->SetPriorityUser(4);
        fade_device->ApplyPriority();
        fade_device->SetZBufferState(1, 1);
        fade_device->SetZTestFunc(static_cast<Eva::EmCmpType>(8));
        fade_device->SetAlphaTestState(1);
        fade_device->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
        fade_device->SetCullMode(static_cast<Eva::EmCullMode>(0));
        GE::Blend blend;
        blend.value = 0x6250625;
        fade_device->SetBlendState(0, blend);
        fade_device->ApplyAlphaTestFunc();
        const unsigned int level = ToByte(m_fade_color * 255.0f);
        const unsigned int alpha = ToByte(m_fade_alpha * 255.0f);
        Eva::EmColor32 color(0);
        color.SetR(level);
        color.SetG(level);
        color.SetB(level);
        color.SetA(alpha);
        Eva::EmDrawUtil::DrawFullScreenRect2D(context, color.value, 0.0f);
    }
    device->PopPriority();
    Job::HandlePrefix* handle = job;
    handle->Detach();
    m_list.remove(handle);
}

void StaffRoll::Update() {
    switch (m_state) {
        case kState_Load:
            UpdateLoad();
            break;
        case kState_Roll:
            UpdateRoll();
            break;
        case kState_End:
            if (m_fade != kFade_None) break;
            if (!m_is_waiting) {
                if (!m_was_skipped && m_pause) {
                    if (m_pause->IsDecided()) {
                        m_is_waiting = 1;
                        m_wait_time = 2.0f;
                    }
                } else {
                    m_is_finished = 1;
                }
            } else {
                m_wait_time -= Common::GetFrameDelta();
                if (m_wait_time < 0.0f) m_is_finished = 1;
            }
            break;
    }
    if (m_pause) m_pause->vf09(Common::GetFrameDelta());
    if (m_state != kState_End && m_can_skip && (Common::Pad::IsHeld(0x800000) || Drv::Keybd::IsKeyDown(1))) {
        m_is_skipped = 1;
        m_was_skipped = 1;
        m_fade = kFade_Out;
        m_fade_alpha = 0.0f;
        m_state = kState_End;
    }
    switch (m_fade) {
        case kFade_In:
            m_fade_color -= 0.04f;
            m_fade_alpha -= 0.04f;
            if (m_fade_color < 0.0f) {
                m_fade_color = 0.0f;
                m_fade_alpha = 0.0f;
                m_fade = kFade_None;
            }
            break;
        case kFade_Out:
            m_fade_alpha += 0.04f;
            if (m_fade_alpha >= 1.0f) {
                m_fade_alpha = 1.0f;
                m_fade = kFade_None;
            }
            break;
    }
    if (Common::IsLastFrameworkFrame()) {
        AddJobImpl(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this,
                   &StaffRoll::Draw, nullptr);
    }
}

void StaffRoll::DrawBackground(Eva::EmDrawContext* context) {
    const int index = m_background;
    const Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    unsigned int height = info.viewport_height;
    unsigned int width = info.viewport_width;
    const float screen_width = static_cast<float>(width);
    const float screen_height = static_cast<float>(height);
    m_background_textures->GetTexture(index - 1)->GetPixelSize(&width, &height);
    const float scaled_width = screen_height / height * width;
    Eva::EmVector position = Eva::EmMathConst::vZero;
    switch (m_background_align) {
        case 2:
            position.x = screen_width - scaled_width;
            break;
        case 3:
            position.x = (screen_width - scaled_width) * 0.5f;
            break;
    }
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityUser(1);
    device->ApplyPriority();
    device->SetZBufferState(1, 1);
    device->SetZTestFunc(static_cast<Eva::EmCmpType>(8));
    device->SetAlphaTestState(1);
    device->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    GE::Blend blend;
    blend.value = 0x6250625;
    device->SetBlendState(0, blend);
    device->ApplyAlphaTestFunc();
    m_sampler.SetSampler(context, 0, 0, static_cast<GE::ShaderStage>(4));
    m_background_textures->SetTexture(context, 0, index - 1);
    const Eva::EmRectFloat rect(position.x, position.y - 0.5f, position.x + scaled_width,
                                position.y + screen_height - 0.5f);
    const Eva::EmRectFloat uv(0.0f, 0.0f, 1.0f, 1.0f);
    const Eva::EmRectColor color(m_background_color.value, m_background_color.value, m_background_color.value,
                                 m_background_color.value);
    Eva::EmDrawUtil::DrawFillRect2D(context, rect, uv, color, 0.0f);
}

void StaffRoll::UpdateLoad() {
    int bank = kBank_Credits;
    if (!reinterpret_cast<Sound::System*>(g_room_sys_81f0)->IsRuntimeBankLoaded(bank)) return;
    if (!Battle::AreCharacterFilesReady(&m_chara_files)) return;
    ReadLines(Battle::GetLoadedCharacterFile(&m_chara_files, 1));
    m_next_line = 0;
    m_unk1900 = nullptr;
    for (int i = 0; i < 30; ++i) {
        if (m_next_line >= m_head->m_num) break;
        m_items[i].m_id = m_lines[m_next_line].m_id;
        m_items[i].m_kind = m_lines[m_next_line].m_kind;
        m_items[i].m_option = m_lines[m_next_line].m_option;
        m_items[i].m_value = m_lines[m_next_line].m_value;
        m_items[i].m_left_slot = TakeSlot();
        m_items[i].m_right_slot = TakeSlot();
        if (m_items[i].m_kind == StaffRollItemD0::kKind_Text && m_items[i].m_option == 1) {
            m_items[i].m_left.SetWord28(2);
            m_items[i].m_left.SetWord2c(0);
            m_items[i].m_left.SetFloat1c(1.0f);
            m_items[i].m_left.SetFloat20(1.0f);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_left_slot, m_lines[m_next_line].m_left.c_str());
            m_items[i].m_right.SetWord28(1);
            m_items[i].m_right.SetWord2c(0);
            m_items[i].m_right.SetFloat1c(1.0f);
            m_items[i].m_right.SetFloat20(1.0f);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_right_slot, m_lines[m_next_line].m_right.c_str());
        } else if (m_items[i].m_kind == StaffRollItemD0::kKind_Text && m_items[i].m_option == 3) {
            const float scale = m_items[i].m_value * 0.01f;
            m_items[i].m_left.SetWord28(2);
            m_items[i].m_left.SetWord2c(0);
            m_items[i].m_left.SetFloat1c(scale);
            m_items[i].m_left.SetFloat20(scale);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_left_slot, m_lines[m_next_line].m_left.c_str());
            m_items[i].m_right.SetWord28(1);
            m_items[i].m_right.SetWord2c(0);
            m_items[i].m_right.SetFloat1c(scale);
            m_items[i].m_right.SetFloat20(scale);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_right_slot, m_lines[m_next_line].m_right.c_str());
        } else if (m_items[i].m_kind == StaffRollItemD0::kKind_Text && m_items[i].m_option == 4) {
            const float scale = m_items[i].m_value * 0.01f;
            m_items[i].m_left.SetWord28(2);
            m_items[i].m_left.SetWord2c(0);
            m_items[i].m_left.SetFloat1c(1.0f);
            m_items[i].m_left.SetFloat20(1.0f);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_left_slot, m_lines[m_next_line].m_left.c_str());
            m_items[i].m_right.SetWord28(0);
            m_items[i].m_right.SetWord2c(2);
            m_items[i].m_right.SetFloat1c(scale);
            m_items[i].m_right.SetFloat20(scale);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_right_slot, m_lines[m_next_line].m_right.c_str());
        } else if (m_items[i].m_kind == StaffRollItemD0::kKind_Text && m_items[i].m_option == 5) {
            const float scale = m_items[i].m_value * 0.01f;
            m_items[i].m_left.SetWord28(2);
            m_items[i].m_left.SetWord2c(2);
            m_items[i].m_left.SetFloat1c(scale);
            m_items[i].m_left.SetFloat20(scale);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_left_slot, m_lines[m_next_line].m_left.c_str());
            m_items[i].m_right.SetWord28(0);
            m_items[i].m_right.SetWord2c(0);
            m_items[i].m_right.SetFloat1c(1.0f);
            m_items[i].m_right.SetFloat20(1.0f);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_right_slot, m_lines[m_next_line].m_right.c_str());
        } else {
            m_items[i].m_left.SetWord28(2);
            m_items[i].m_left.SetWord2c(0);
            m_items[i].m_left.SetFloat1c(1.0f);
            m_items[i].m_left.SetFloat20(1.0f);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_left_slot, m_lines[m_next_line].m_left.c_str());
            m_items[i].m_right.SetWord28(0);
            m_items[i].m_right.SetWord2c(0);
            m_items[i].m_right.SetFloat1c(1.0f);
            m_items[i].m_right.SetFloat20(1.0f);
            m_text.SetHtmlTextWithDefaultScale(0, m_items[i].m_right_slot, m_lines[m_next_line].m_right.c_str());
        }
        if (i == 0) {
            m_items[i].m_position = Eva::EmVector(0.0f, kScreenBottom - m_top_space, 0.0f, 0.0f);
        } else {
            const float height = Max(m_items[i - 1].m_left.GetFloat1c(), m_items[i - 1].m_right.GetFloat1c()) * kRowHeight;
            m_items[i].m_position =
                Eva::EmVector(0.0f, m_items[i - 1].m_position.y + m_line_space + height, 0.0f, 0.0f);
        }
        m_items[i].m_is_last = i >= m_head->m_num - 1;
        ++m_next_line;
    }
    if (!m_background_textures) {
        m_background_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_background_textures->Create(Battle::GetLoadedCharacterFile(&m_chara_files, 2), 3, 0);
    }
    if (!m_picture_textures) {
        m_picture_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_picture_textures->Create(Battle::GetLoadedCharacterFile(&m_chara_files, 4), 3, 0);
    }
    if (!m_picture_sprites) {
        const void* file = Battle::GetLoadedCharacterFile(&m_chara_files, 3);
        m_picture_sprites = Eva::IEmSpriteContainer::Instantiate(
            nullptr, -1, nullptr, static_cast<const Eva::EMS_HEADER*>(file), m_picture_textures);
    }
    m_picture = XG_NEW Sprite::Sprite;
    m_picture->Bind(m_picture_sprites, m_picture_textures);
    m_picture->SetVisible(1);
    if (!m_logo_textures) {
        m_logo_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_logo_textures->Create(Battle::GetLoadedCharacterFile(&m_chara_files, 6), 3, 0);
    }
    if (!m_logo_sprites) {
        const void* file = Battle::GetLoadedCharacterFile(&m_chara_files, 5);
        m_logo_sprites = Eva::IEmSpriteContainer::Instantiate(
            nullptr, -1, nullptr, static_cast<const Eva::EMS_HEADER*>(file), m_logo_textures);
    }
    m_logo = XG_NEW Sprite::Sprite;
    m_logo->Bind(m_logo_sprites, m_logo_textures);
    m_logo->SetVisible(1);
    Sound::StopBankType(-1, 0);
    int cue = m_unk003c == 0;
    if (sub_1402b9d50(0x12, 1)) {
        cue = 2;
        bank = 0x19f;
    }
    Sound::CreateAndPlayCue(bank, cue, 1, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
    m_state = kState_Roll;
}

void StaffRoll::DrawItems(Eva::EmDrawContext* context) {
    if (m_state < kState_Roll || !m_is_visible) return;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    if (!m_is_skipped) {
        for (int i = 0; i < 30; ++i) {
            const Eva::EmVector position = m_items[i].m_position;
            const float height = Max(m_items[i].m_right.GetFloat1c(), m_items[i].m_left.GetFloat1c()) * kRowHeight;
            float y = position.y;
            const float bottom = kScreenBottom - m_top_space;
            if (y > bottom - height) continue;
            if (m_items[i].m_kind == StaffRollItemD0::kKind_Text && m_items[i].m_option == 2 && (height + m_line_space) * 0.5f + y > bottom - height) continue;
            float alpha = 1.0f;
            float left = m_width1908 * 0.5f;
            float right = left;
            if (m_has_edge_fade) {
                const float scale = 1.0f / m_edge_fade_size;
                const float below = Min((bottom - 50.0f - y - height) * scale, 1.0f);
                const float above = Min((y + height - m_top_space) * scale, 1.0f);
                alpha = 1.0f - Min((1.0f - below) + (1.0f - above), 1.0f);
            }
            if (m_items[i].m_kind == StaffRollItemD0::kKind_Picture && m_items[i].m_option != -1) {
                const int index = m_items[i].m_option;
                m_items[i].m_position.x = m_width1908;
                m_items[i].m_position.y = y;
                SetPriority(context, 3);
                m_picture->DrawSimple(index - 1, -1.0f, &m_items[i].m_position.x, alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, context,
                                      -1.0f, -1.0f, -1.0f, nullptr, 0);
                continue;
            }
            if (m_items[i].m_kind == StaffRollItemD0::kKind_Logo && m_items[i].m_option != -1 && m_items[i].m_value != -1) {
                int is_shown = 0;
                switch (sub_1402b9920()) {
                    case 11:
                    case 12:
                        if (m_items[i].m_option == 2 || m_items[i].m_option == 4 || m_items[i].m_option == 6 || m_items[i].m_option == 7) is_shown = 1;
                        break;
                    case 8:
                    case 9:
                    case 10:
                        if (m_items[i].m_option == 1 || m_items[i].m_option == 4 || m_items[i].m_option == 5 || m_items[i].m_option == 7) is_shown = 1;
                        break;
                    default:
                        if (m_items[i].m_option == 3 || m_items[i].m_option == 5 || m_items[i].m_option == 6 || m_items[i].m_option == 7) is_shown = 1;
                        break;
                }
                if (is_shown) {
                    const int index = m_items[i].m_value;
                    m_items[i].m_position.x = m_width1908;
                    m_items[i].m_position.y = y;
                    SetPriority(context, 3);
                    m_logo->DrawSimple(index - 1, -1.0f, &m_items[i].m_position.x, alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, context,
                                       -1.0f, -1.0f, -1.0f, nullptr, 0);
                    continue;
                }
            }
            device->SetPriorityUser(2);
            device->ApplyPriority();
            if (m_items[i].m_kind != StaffRollItemD0::kKind_Text || (m_items[i].m_option != 1 && m_items[i].m_option != 3)) {
                right = m_side_space + m_width1908;
                left = -m_side_space;
            }
            sub_140790710()->BeginDraw(context->GetGeDevice());
            m_items[i].m_left.SetFloat08(left);
            m_items[i].m_left.SetFloat0c(y);
            m_items[i].m_left.SetWidth(m_width1908);
            m_items[i].m_left.SetHeight(height);
            m_items[i].m_left.SetFloat24(alpha);
            m_text.SetEntryParam(0, m_items[i].m_left_slot, m_items[i].m_left);
            m_text.RefreshEntry(0, m_items[i].m_left_slot);
            m_text.DrawEntry(0, m_items[i].m_left_slot, context);
            if (m_items[i].m_kind == StaffRollItemD0::kKind_Text && m_items[i].m_option == 2) y += (m_line_space + height) * 0.5f;
            m_items[i].m_right.SetFloat08(right);
            m_items[i].m_right.SetFloat0c(y);
            m_items[i].m_right.SetWidth(m_width1908);
            m_items[i].m_right.SetHeight(height);
            m_items[i].m_right.SetFloat24(alpha);
            m_text.SetEntryParam(0, m_items[i].m_right_slot, m_items[i].m_right);
            m_text.RefreshEntry(0, m_items[i].m_right_slot);
            m_text.DrawEntry(0, m_items[i].m_right_slot, context);
            sub_140790710()->SetDevice(context->GetGeDevice());
        }
    }
    device->SetPriorityUser(5);
    device->ApplyPriority();
    if (m_pause && !m_pause->IsSuspended()) m_pause->vf11(context);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
