#include "Game/Menu/StaffRoll_FS.h"
#include "Afx/IFramework.h"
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
#include <cstddef>

namespace XG {
namespace Game {
namespace Common {
float GetFrameDelta();       // 0x1402a70b0
int IsLastFrameworkFrame();  // 0x1402a72a0
}
namespace Sound {
void StopBankType(int bank_type, int release_ms);  // 0x140364060
}
int sub_1402b9ad0();  // GUESS: 0 for the Japanese voices
int sub_1402b9920();  // GUESS: the language
namespace Menu {
int IsButton800000Pressed(int key);  // 0x140619a00
namespace {

inline void SetPriority(Eva::EmDrawContext* context, unsigned int priority) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetPriorityUser(priority);
    device->ApplyPriority();
}
// A channel from 0 to 255.
inline unsigned int ToByte(float v) {
    if (v < 0.0f) v = 0.0f;
    const unsigned int u = static_cast<unsigned int>(v);
    return u < 255 ? u : 255;
}

enum { kBank_Credits = 0x289, kSlotCount = 60 };

const char* s_files[] = {  // 0x1414c0270
    "data/msg/FutureSaga_credit",
    "data/ui/texture/texture_cregit_fs.emb",
    "data/ui/sprite/STAFF",
    "data/ui/sprite/STAFF",
    "data/ui/sprite/STAFF_name",
    "data/ui/sprite/STAFF_name",
};

}  // namespace

StaffRoll_FS::StaffRoll_FS()
    : m_state(kState_Load),
      m_unk002c(0),
      m_is_visible(0),
      m_is_skipped(0),
      m_is_finished(0),
      m_chara_files(7),
      m_head(nullptr),
      m_lines(nullptr),
      m_unk18d0(-1),
      m_next_line(-1),
      m_unk18ec(-1),
      m_is_background_shown(0),
      m_speed(0.0f),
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
      m_logo_textures(nullptr),
      m_unk1ba0(100),
      m_unk1ba4(-1),
      m_unk1ba8(-1) {
    static_assert(offsetof(StaffRoll_FS, m_text) == 0x1960, "text member offset");
    static_assert(offsetof(StaffRoll_FS, m_picture) == 0x1b58, "next known member");
    static_assert(offsetof(StaffRoll_FS, m_sampler) == 0x1b88, "sampler offset");
    static_assert(offsetof(StaffRoll_FS, m_unk1ba0) == 0x1ba0, "FS tail controls");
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

StaffRoll_FS::~StaffRoll_FS() {
    g_room_sys_81f0->Func364350(0x289);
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
    Sound::StopBankType(0x289, 0);
}

void StaffRoll_FS::ReadLines(void* file) {
    m_head = static_cast<StaffRollHead*>(file);
    const unsigned char* data = reinterpret_cast<const unsigned char*>(m_head + 1);
    m_lines = XG_NEW StaffRollLine[m_head->m_num];
    for (int i = 0; i < m_head->m_num; ++i) {
        m_lines[i].m_id = *reinterpret_cast<const int*>(data);
        int size = *reinterpret_cast<const int*>(data + 4);
        data += 8;
        m_lines[i].m_left = L' ';
        std::wstring& left = m_lines[i].m_left;
        left.append(reinterpret_cast<const wchar_t*>(data), wcslen(reinterpret_cast<const wchar_t*>(data)));
        m_lines[i].m_left += L' ';
        data += size;
        size = *reinterpret_cast<const int*>(data);
        data += 4;
        m_lines[i].m_right = L' ';
        std::wstring& right = m_lines[i].m_right;
        right.append(reinterpret_cast<const wchar_t*>(data), wcslen(reinterpret_cast<const wchar_t*>(data)));
        m_lines[i].m_right += L' ';
        data += size;
        m_lines[i].m_kind = *reinterpret_cast<const int*>(data);
        m_lines[i].m_option = *reinterpret_cast<const int*>(data + 4);
        m_lines[i].m_value = *reinterpret_cast<const int*>(data + 8);
        data += 12;
    }
    m_speed = m_head->m_speed * 0.0001f;
    m_line_space = m_head->m_line_space * 0.0001f;
}

void StaffRoll_FS::Load(int can_skip) {
    reinterpret_cast<Sound::System*>(g_room_sys_81f0)->RequestBank(kBank_Credits, "BGM/CAR_TU22_StaffRoll", 1);
    std::string text = s_files[0];
    text += ".cdt";
    Battle::SetCharacterFile(&m_chara_files, 1, text.c_str(), 1, 0x80);
    Battle::SetCharacterFile(&m_chara_files, 2, s_files[1], 1, 0x80);
    {
        std::string base = s_files[2];
        std::string texture;
        std::string sprite;
        std::string suffix = "";
        if (!sub_1402b9ad0()) suffix = "_jp";
        texture = base + suffix + ".emb";
        sprite = base + ".ems";
        Battle::SetCharacterFile(&m_chara_files, 3, sprite.c_str(), 1, 0x80);
        Battle::SetCharacterFile(&m_chara_files, 4, texture.c_str(), 1, 0x80);
    }
    {
        std::string base = s_files[4];
        std::string texture;
        std::string sprite;
        std::string suffix = "";
        switch (sub_1402b9920()) {
            case 8:
            case 9:
            case 10:
                suffix = "_noto";
                break;
            case 11:
            case 12:
                suffix = "_bng";
                break;
            default:
                suffix = "_rodin";
                break;
        }
        texture = base + suffix + ".emb";
        sprite = base + ".ems";
        Battle::SetCharacterFile(&m_chara_files, 5, sprite.c_str(), 1, 0x80);
        Battle::SetCharacterFile(&m_chara_files, 6, texture.c_str(), 1, 0x80);
    }
    Battle::RequestCharacterFiles(&m_chara_files);
    m_can_skip = can_skip;
    m_was_skipped = 0;
    m_text.Initialize(kSlotCount);
    m_text.ConfigureBuffer(0x500, 0x2d0, 0x500, 0x48);
    for (int i = 0; i < kSlotCount; ++i) m_text.ConfigureEntryCache(0, i, 1, 0, 0);
    m_text.CallMovieSlot32(0, 0, 0, 0);
    for (int i = 0; i < kSlotCount; ++i) m_used_slots[i] = 0;
    m_sampler.Initialize(1);
    m_sampler.CreateSampler(0, static_cast<Eva::EmTextureAddress>(3), static_cast<Eva::EmTextureAddress>(3),
                            static_cast<Eva::EmTextureFilter>(2), static_cast<Eva::EmTextureFilter>(2),
                            static_cast<Eva::EmTextureFilter>(2));
}

void StaffRoll_FS::Draw(Job::HandlePrefix* job) {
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
        Eva::EmColor32 color((level << 16) | (level << 8) | level);
        color.SetA(alpha);
        Eva::EmDrawUtil::DrawFullScreenRect2D(context, color.value, 0.0f);
    }
    device->PopPriority();
    Job::HandlePrefix* handle = job;
    handle->Detach();
    m_list.remove(handle);
}

void StaffRoll_FS::Update() {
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
    if (m_state != kState_End && m_can_skip && IsButton800000Pressed(14)) {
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
                   &StaffRoll_FS::Draw, nullptr);
    }
}

void StaffRoll_FS::DrawBackground(Eva::EmDrawContext* context) {
    const int index = m_background;
    const Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    unsigned int height = info.viewport_height;
    unsigned int width = info.viewport_width;
    const float screen_width = static_cast<float>(width);
    float screen_height = static_cast<float>(height);
    m_background_textures->GetTexture(index - 1)->GetPixelSize(&width, &height);
    float scaled_width = screen_height / height * width;
    Eva::EmVector position = Eva::EmMathConst::vZero;
    switch (m_background_align) {
        case 2:
            position.x = screen_width - scaled_width;
            break;
        case 3:
            position.x = (screen_width - scaled_width) * 0.5f;
            break;
        case 4:
            screen_height *= 0.5f;
            scaled_width *= 0.5f;
            position.y = screen_height - screen_height * 0.5f;
            break;
        case 5:
            screen_height *= 0.5f;
            scaled_width *= 0.5f;
            position.x = screen_width - scaled_width;
            position.y = screen_height - screen_height * 0.5f;
            break;
        case 6:
            screen_height *= 0.5f;
            scaled_width *= 0.5f;
            position.x = screen_width * 0.5f - scaled_width * 0.5f;
            position.y = screen_height - screen_height * 0.5f;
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

}  // namespace Menu
}  // namespace Game
}  // namespace XG
