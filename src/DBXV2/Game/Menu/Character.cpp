#include "XG/Heap.h"
#include <string.h>
#include <string>
#include "Game/Menu/Character.h"
#include "Eva/Animation.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmShaderContext.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/ModelPartSet.h"
#include "Game/Menu/CharacterPart.h"
#include "Job/Functor.h"
#include "XG/MapWorld.h"

namespace std {
extern template void vector<int>::_Tidy();  // 0x1400577f0
}

namespace XG {
namespace Job {

inline void Helper::Remove(HandlePrefix* handle) {
    handle->Detach();
    m_jobs.remove(handle);
}

}  // namespace Job

namespace Game {
namespace Battle {
const BacEntry* sub_140195cb0(const BacFile* bac);
const BacTypeList* sub_1400bdfe0(const BacFile* bac, const BacEntry* entry, int bacType);
const void* sub_140195cf0(const BacTypeList* list, const BacFile* bac);
void ComputeMotionBlendParams(float* outBlend, float* rate);  // 0x1400bdc80
}  // namespace Battle

namespace Menu {

namespace {

// GUESS: view of the menu service.
struct CharacterMenu {
    int sub_1406694b0();  // 0: figures are not drawn
};

inline MapWorld* GetMap(int index) {
    return static_cast<int>(g_141587a58.size()) > index ? g_141587a58[index] : nullptr;
}

template <class T>
inline void DeleteAll(std::vector<T*>& items) {
    for (unsigned int i = 0; i < items.size(); ++i) {
        items[i]->Release();
        if (items[i] != nullptr) {
            delete items[i];
            items[i] = nullptr;
        }
    }
    items.clear();
}

inline Eva::EmVector GetGray(float value) {
    Eva::EmVector scaled;
    scaled.v = _mm_mul_ps(_mm_loadu_ps(&Eva::EmMathConst::vOne.x), _mm_set1_ps(value));
    Eva::EmVector gray;
    gray.x = scaled.x;
    gray.y = scaled.y;
    gray.z = scaled.z;
    gray.w = 1.0f;
    return gray;
}

template <int I>
inline __m128 Splat(__m128 value) {
    return _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(value, value, _MM_SHUFFLE(I, I, I, I))));
}

inline __m128 Transform(const Eva::EmVector& position, const Eva::EmMatrix& matrix) {
    const __m128 point = _mm_loadu_ps(&position.x);
    return _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(Splat<1>(point), matrix.r[1]), _mm_mul_ps(Splat<0>(point), matrix.r[0])),
                                 _mm_mul_ps(Splat<2>(point), matrix.r[2])),
                      matrix.r[3]);
}

}  // namespace

extern CharacterMenu* g_1415681d0;

enum {
    BANK_FACE = 10,
    BANK_EYE = 11,
};

Character::Character(int quality, const Eva::EmVector& position)
    : m_resource18(nullptr), m_current_b0(0), m_chara_b8(nullptr), m_files_c0(1), m_flags100(0), m_quality104(quality),
      m_state108(STATE_IDLE), m_chara_id10c(-1), m_bank110(-1), m_motion114(-1), m_once_bank118(-1), m_once_motion11c(-1),
      m_loop_start120(-1.0f), m_loop_end124(-1.0f), m_is_restarted128(0), m_fade130(), m_is_center_unknown140(1),
      m_center150(), m_part160(nullptr), m_monitor218(0), m_has_next_look240(0), m_body_shape31c(7),
      m_is_color_changed320(0), m_is_costume_changed324(0), m_is_shape_forced328(0) {
    m_position330.v = position.v;
    std::memset(m_jobs_e0, 0, sizeof(m_jobs_e0));
    m_fade130.v = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    m_center150.v = _mm_setzero_ps();
    m_part160 = XG_NEW CharacterPart();
    if (m_part160 != nullptr) m_part160->Create(1);
    std::memset(m_loaded_parts2f4, -1, sizeof(m_loaded_parts2f4));
}

int Character::SetColor(int set, int color, int is_forced) {
    if (!is_forced && m_state108 != STATE_IDLE) return 0;
    Common::IChara* chara = m_chara_b8;
    if (chara == nullptr) return 0;
    const Common::CharaDataFile* data = m_resource18->m_data;
    if (data == nullptr) return 0;
    const Common::CharaColorSet* color_set = data->GetColorSet(set);
    if (color_set == nullptr) return 0;
    const char* name = color_set->GetName();
    if (name == nullptr) return 0;
    Common::CharaColor none;
    if (color < 0) {
        for (int i = 0; i < CharacterLook::PART_NUM; ++i) {
            const Common::CharaDataPartSet* part_set = data->GetPartSet(m_loaded_parts2f4[i]);
            if (part_set == nullptr) continue;
            const Common::CharaDataPart* part = part_set->GetPart(i);
            if (part == nullptr) continue;
            for (unsigned int j = 0; j < part->color_count; ++j) {
                const Common::CharaColorSet* part_color_set = data->GetColorSet(part->GetColorSet(j));
                if (part_color_set == nullptr) continue;
                const char* part_name = part_color_set->GetName();
                if (strcmp(name, part_name) == 0) {
                    const Common::CharaColor* colors = color_set->GetColor(part->GetColor(j));
                    chara->vf57(part_name, colors != nullptr ? colors : &none, 1);
                    return 1;
                }
            }
        }
    }
    const Common::CharaColor* colors = color_set->GetColor(color);
    chara->vf57(name, colors != nullptr ? colors : &none, 1);
    return 1;
}

int Character::SetColor(const char* name, int color, int is_forced) {
    if (!is_forced && m_state108 != STATE_IDLE) return 0;
    if (m_chara_b8 == nullptr) return 0;
    const Common::CharaDataFile* data = m_resource18->m_data;
    if (data == nullptr) return 0;
    for (int i = 0; i < data->color_set_count; ++i) {
        const Common::CharaColorSet* color_set = data->GetColorSet(i);
        if (color_set == nullptr) continue;
        if (std::string(color_set->GetName()).find(name) == std::string::npos) continue;
        const Common::CharaColor* colors = color_set->GetColor(color);
        if (colors == nullptr) return 0;
        m_chara_b8->vf57(name, colors, 1);
        return 1;
    }
    return 0;
}

void Character::DrawAfter(Eva::EmDrawContext* context) {
    if (m_chara_b8 != nullptr && IsDrawn()) {
        m_chara_b8->vf14(context);
        m_chara_b8->vf18(context);
    }
}

void Character::DrawShadow(Eva::EmDrawContext* context) {
    if (m_chara_b8 != nullptr && IsDrawn()) {
        m_chara_b8->vf13(context);
        m_chara_b8->vf16(context);
        m_chara_b8->vf17(context);
    }
}

void Character::Clear() {
    for (int i = 0; i < JOB_NUM; ++i) {
        if (m_jobs_e0[i] != nullptr) {
            Remove(m_jobs_e0[i]);
            m_jobs_e0[i] = nullptr;
        }
    }
    if (m_chara_b8 != nullptr) {
        delete m_chara_b8;
        m_chara_b8 = nullptr;
    }
    if (m_resource18 != nullptr) {
        m_resource18->Unload();
        if (m_resource18 != nullptr) {
            delete m_resource18;
            m_resource18 = nullptr;
        }
    }
    for (int i = 0; i < 2; ++i) DeleteAll(m_attachments20[i]);
    for (int i = 0; i < 2; ++i) {
        std::vector<Common::ModelPartSet*>& sets = m_part_sets80[i];
        for (unsigned int j = 0; j < sets.size(); ++j) {
            sets[j]->Clear();
            if (sets[j] != nullptr) {
                delete sets[j];
                sets[j] = nullptr;
            }
        }
        sets.clear();
    }
    Battle::ReleaseCharacterFiles(&m_files_c0);
    m_has_next_look240 = 0;
}

Common::IChara* Character::GetChara() { return m_chara_b8; }

const Eva::EmVector& Character::GetPosition() {
    if (m_chara_b8 == nullptr) return Eva::EmMathConst::vZero;
    return m_position330;
}

int Character::HasFlag(int flag) { return (m_flags100 & flag) != 0; }

int Character::GetEntry() {
    if (m_resource18 == nullptr) return -1;
    return m_resource18->m_unkc8;
}

Common::CharaResourceBase* Character::GetResource() {
    if (m_state108 != STATE_IDLE) return nullptr;
    return m_resource18;
}

void Character::Create(int chara, int costume, int entry, int is_updated) {
    Clear();
    Load(chara, costume, entry);
    if (is_updated) {
        m_jobs_e0[0] = RegisterJob(
            reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(6)), this,
            &Character::Update, nullptr);
        m_jobs_e0[1] = RegisterJob(
            reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(7)), this,
            &Character::UpdateAnimation, nullptr);
        m_jobs_e0[2] = RegisterJob(
            reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0xd)), this,
            &Character::UpdatePhysics, nullptr);
        m_jobs_e0[3] = RegisterJob(
            reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this,
            &Character::Draw, nullptr);
    }
}

int Character::IsVisible() {
    if (m_chara_b8 == nullptr) return 1;
    return m_chara_b8->vf113();
}

int Character::IsLoaded() {
    if (m_resource18 != nullptr) {
        m_resource18->Poll();
        if (m_resource18->m_state16c != Common::CharaResourceBase::STATE_LOADED) return 0;
        if (!Battle::AreCharacterFilesReady(&m_files_c0)) return 0;
        if (m_part160 != nullptr) {
            for (int i = 0; i < CharacterLook::PART_NUM; ++i) {
                if (!m_part160->IsReady(i)) return 0;
            }
        }
        for (std::vector<Common::ModelPartSet*>::iterator it = m_part_sets80[m_current_b0].begin();
             it != m_part_sets80[m_current_b0].end(); ++it) {
            Common::ModelPartSet* set = *it;
            if (set != nullptr) {
                set->Update();
                if (!set->IsReady()) return 0;
            }
        }
        for (unsigned int i = 0; i < m_attachments20[m_current_b0].size(); ++i) {
            m_attachments20[m_current_b0][i]->Update();
            if (!m_attachments20[m_current_b0][i]->IsReady()) return 0;
        }
    }
    return 1;
}

int Character::SetFile(int slot, const char* path) {
    if (m_state108 == STATE_CHARA && slot != -1 && m_resource18 != nullptr && path != nullptr) {
        m_resource18->SetFile(slot, path, 0x80);
        return 1;
    }
    return 0;
}

int Character::LoadCostume(int costume) {
    if (m_state108 != STATE_IDLE || m_resource18 == nullptr) return 0;
    m_current_b0 = m_current_b0 == 0;
    if (costume < 0) {
        m_state108 = STATE_COSTUME;
        return 1;
    }
    const Common::CharaDataFile* data = m_resource18->m_data;
    if (data == nullptr) return 0;
    const Common::CharaDataPartSet* data_set = data->GetPartSet(costume);
    if (data_set == nullptr) return 0;
    Common::ModelPartSet* parts = m_resource18->Func8150(0);
    if (parts == nullptr) return 0;
    Common::ModelPartSet* own = nullptr;
    for (int i = 0; i < CharacterLook::PART_NUM; ++i) {
        const Common::CharaDataPart* part = data_set->GetPart(i);
        if (part == nullptr || !(part->flags & 4)) continue;
        if (own == nullptr) own = XG_NEW Common::ModelPartSet();
        own->LoadPart(i, reinterpret_cast<const Common::ModelPartData*>(data_set->GetPart(i)), m_quality104, 0x80);
    }
    if (own != nullptr) {
        m_part_sets80[m_current_b0].push_back(own);
        parts = own;
    }
    for (int i = 0; i < data_set->part_count; ++i) {
        const Common::CharaDataPart* part = data_set->GetPart(i);
        if (part == nullptr) continue;
        Common::ModelPartResource* resource = parts->GetPart(i);
        if (resource == nullptr) continue;
        for (int j = 0; j < part->variant_count; ++j) {
            const Common::CharaDataPartVariant* variant = part->GetVariant(j);
            if (variant == nullptr || !(variant->flags & Common::CharaDataPartVariant::FLAG_ALWAYS)) continue;
            Common::AttachResource* attachment = XG_NEW Common::AttachResource();
            attachment->Load(reinterpret_cast<const Common::AttachModelData*>(variant), i, 0, resource->GetController(),
                             nullptr, 0x80);
            m_attachments20[m_current_b0].push_back(attachment);
            m_attachment_parts50[m_current_b0].push_back(i);
        }
    }
    for (int i = 0; i < data_set->variant_count; ++i) {
        Common::ModelPartResource* resource = parts->GetPart(i);
        if (resource == nullptr) continue;
        const Common::CharaDataPartVariant* variant = data_set->GetVariant(i);
        if (variant == nullptr) continue;
        Common::AttachResource* attachment = XG_NEW Common::AttachResource();
        attachment->Load(reinterpret_cast<const Common::AttachModelData*>(variant), i, 0, resource->GetController(),
                         nullptr, 0x80);
        m_attachments20[m_current_b0].push_back(attachment);
        m_attachment_parts50[m_current_b0].push_back(i);
    }
    m_state108 = STATE_COSTUME;
    return m_part_sets80[m_current_b0].size() != 0 || m_attachments20[m_current_b0].size() != 0;
}

int Character::Load(int chara, int costume, int entry) {
    const int previous = m_chara_id10c;
    if (previous == chara) return 0;
    m_chara_id10c = chara;
    if (Reload(costume, entry)) return 1;
    m_chara_id10c = previous;
    return 0;
}

int Character::Reload(int costume, int entry) {
    if (m_state108 != STATE_IDLE) return 0;
    if (m_chara_b8 != nullptr) {
        delete m_chara_b8;
        m_chara_b8 = nullptr;
    }
    if (m_resource18 != nullptr) {
        m_resource18->Unload();
        if (m_resource18 != nullptr) {
            delete m_resource18;
            m_resource18 = nullptr;
        }
    }
    m_resource18 = XG_NEW Common::CharaResourceBase();
    m_resource18->m_unkc8 = entry;
    Common::CharaResourceParam param(m_chara_id10c, costume, m_quality104);
    m_resource18->Setup(&param);
    m_state108 = STATE_CHARA;
    m_flags100 &= ~(FLAG_LOADED | FLAG_SHOWN);
    m_is_center_unknown140 = 1;
    if (m_part160 != nullptr) m_part160->SetData(nullptr);
    std::memset(m_loaded_parts2f4, -1, sizeof(m_loaded_parts2f4));
    return 1;
}

inline int Character::RequestParts(const CharacterLook& look) {
    if (m_state108 != STATE_IDLE) return 0;
    if (m_resource18 == nullptr) return 0;
    if (m_part160 == nullptr) return 0;
    int is_changed = 0;
    m_look168 = look;
    for (int i = 0; i < CharacterLook::PART_NUM; ++i) {
        if (m_loaded_parts2f4[i] != m_look168.m_parts00[i]) {
            m_part160->Load(i, m_look168.m_parts00[i], m_quality104);
            m_loaded_parts2f4[i] = m_look168.m_parts00[i];
            is_changed = 1;
        }
    }
    return is_changed != 0;
}

int Character::SetLook(const CharacterLook& look, int is_shape_forced, int is_color_forced, int is_costume_forced) {
    if (m_chara_b8 == nullptr) return LOOK_NO_CHARA;
    MonitorLock lock(m_monitor218);
    if (m_state108 != STATE_IDLE && m_state108 != STATE_CHARA) {
        if (m_has_next_look240) {
            if (look.HasSameParts(m_next_look244) && look.m_costume28 == m_next_look244.m_costume28 &&
                look.m_body_shape_ac == m_next_look244.m_body_shape_ac && look.HasSameColors(m_next_look244)) return LOOK_PENDING;
            m_next_look244 = look;
            return LOOK_REPLACED;
        }
        if (look.HasSameParts(m_look168) && look.m_costume28 == m_look168.m_costume28 &&
                look.m_body_shape_ac == m_look168.m_body_shape_ac && look.HasSameColors(m_look168)) return LOOK_PENDING;
        m_has_next_look240 = 1;
        m_next_look244 = look;
        return LOOK_STORED;
    }
    const CharacterLook previous = m_look168;
    m_look168 = look;
    const int is_part_changed = RequestParts(look);
    m_state108 = STATE_IDLE;
    int is_costume_changed = 0;
    if (look.m_costume28 != previous.m_costume28 || (is_part_changed && is_costume_forced)) {
        is_costume_changed = LoadCostume(look.m_costume28);
        m_is_costume_changed324 = is_costume_changed;
    }
    const int body_shape = m_look168.m_body_shape_ac;
    m_state108 = STATE_IDLE;
    m_is_color_changed320 = is_color_forced;
    for (int i = 0; i < sizeof(previous.m_colors2c) / sizeof(previous.m_colors2c[0]); ++i) {
        if (previous.m_colors2c[i] != m_look168.m_colors2c[i]) {
            m_is_color_changed320 = 1;
            break;
        }
    }
    if (is_part_changed || is_costume_changed) m_is_color_changed320 = 1;
    m_is_shape_forced328 = is_shape_forced;
    if (!is_part_changed && m_body_shape31c == body_shape && !is_costume_changed && !m_is_color_changed320) {
        m_state108 = STATE_IDLE;
        m_look168 = previous;
        return LOOK_SAME;
    }
    m_state108 = STATE_LOOK;
    return LOOK_CHANGED;
}

int Character::RestartMotion() {
    if (m_chara_b8 != nullptr && m_chara_b8->vf104(m_bank110) != nullptr) {
        m_is_restarted128 = 1;
        return 1;
    }
    return 0;
}

int Character::SetEye(int is_last) {
    Common::CharaAnimation* animation = m_chara_b8->vf104(BANK_EYE);
    if (animation == nullptr) return 0;
    Eva::AnimationSequencer* sequencer = animation->m_current;
    if (sequencer == nullptr) return 0;
    if (is_last) {
        const unsigned int num = sequencer->GetAnimationNum();
        m_chara_b8->vf21(BANK_EYE, num - 1, 0.0f, 0);
    } else {
        m_chara_b8->vf21(BANK_EYE, 0, 0.0f, 0);
    }
    return 1;
}

int Character::PlayMotion(int motion, float loop_start, float loop_end) {
    if (m_state108 == STATE_IDLE && m_chara_b8 != nullptr && m_chara_b8->vf104(m_bank110) != nullptr) {
        m_loop_start120 = loop_start;
        m_loop_end124 = loop_end;
        if (m_bank110 != -1 && motion >= 0) m_motion114 = motion;
        return 1;
    }
    return 0;
}

void Character::SetMotion(int bank, int motion) {
    if (bank != -1 && motion >= 0) {
        m_bank110 = bank;
        m_motion114 = motion;
    }
}

void Character::SetFade(float a, float b, float c, float ratio) {
    m_fade130.x = a;
    m_fade130.y = b;
    m_fade130.z = c;
    m_fade130.w = ratio;
}

void Character::SetPosition(const Eva::EmVector& position) {
    if (m_chara_b8 != nullptr) m_position330.v = position.v;
}

void Character::SetFlag(int flag, int is_set) {
    if (is_set) {
        m_flags100 |= flag;
    } else {
        m_flags100 &= ~flag;
    }
}

void Character::UpdateState() {
    if (m_resource18 == nullptr) return;
    switch (m_state108) {
    case STATE_CHARA:
        CreateChara();
        break;
    case STATE_COSTUME:
        if (!ShowCostume()) return;
        break;
    case STATE_PARTS:
        if (!ShowParts()) return;
        break;
    case STATE_LOOK: {
        MonitorLock lock(m_monitor218);
        if (!ShowParts() || !ShowCostume()) return;
        const int is_blended = m_is_shape_forced328 == 0;
        if (m_body_shape31c != m_look168.m_body_shape_ac || m_is_shape_forced328) {
            if (m_chara_b8 != nullptr) m_chara_b8->vf58(m_look168.m_body_shape_ac, is_blended, 0.0f);
            m_body_shape31c = m_look168.m_body_shape_ac;
            m_is_shape_forced328 = 0;
        }
        if (m_is_color_changed320) {
            for (int i = 0; i < sizeof(m_look168.m_colors2c) / sizeof(m_look168.m_colors2c[0]); ++i) {
                SetColor(i, m_look168.m_colors2c[i], 1);
            }
        }
        m_state108 = STATE_IDLE;
        m_is_costume_changed324 = 0;
        if (m_has_next_look240) {
            m_has_next_look240 = 0;
            SetLook(m_next_look244, 0, 0, 0);
            m_next_look244 = CharacterLook();
            return;
        }
        break;
    }
    }
    m_state108 = STATE_IDLE;
}

void Character::UpdateMotion(float delta) {
    if (m_chara_b8 == nullptr || !(m_flags100 & FLAG_LOADED)) return;
    m_chara_b8->vf59(m_position330);
    if (m_chara_b8->vf162() == -1) return;
    Common::CharaAnimation* animation = m_chara_b8->vf104(-1);
    if (animation == nullptr) return;
    if (m_once_bank118 != -1) {
        if (m_resource18->m_state16c != Common::CharaResourceBase::STATE_LOADED) return;
        if (m_chara_b8->vf104(m_once_bank118) == nullptr) {
            m_chara_b8->vf24(m_once_bank118, m_resource18->Func8090(m_once_bank118));
            m_chara_b8->vf21(m_once_bank118, m_once_motion11c, 0.0f, 0);
        } else if (animation->m_flagsa4 & Common::CharaAnimation::FLAG_FINISHED) {
            m_chara_b8->vf25(m_once_bank118);
            m_resource18->vf04(m_once_bank118);
            m_once_bank118 = -1;
        }
        return;
    }
    if (m_chara_b8->vf162() != m_bank110 || animation->m_play.id != m_motion114 ||
        (animation->m_flagsa4 & Common::CharaAnimation::FLAG_FINISHED) || m_is_restarted128) {
        Common::CharaAnimation::PlayParameter play;
        play.blend_rate = 1.0f / 16.0f;
        play.id = m_motion114;
        play.start = m_is_restarted128 ? animation->m_play.loop_end : 0.0f;
        play.loop_start = m_loop_start120;
        play.loop_end = m_loop_end124;
        if (m_bank110 == 7) {
            play.flags = 0x1c00;
            play.blend = 1.0f;
        }
        m_chara_b8->vf20(m_bank110, play, 0);
        m_loop_start120 = -1.0f;
        m_loop_end124 = -1.0f;
        m_is_restarted128 = 0;
        if (m_chara_b8->vf162() != m_bank110 || animation->m_play.id != m_motion114) m_is_center_unknown140 = 1;
    }
    const void* file = Battle::GetLoadedCharacterFile(&m_files_c0, 0);
    if (file != nullptr) UpdateFace(file, BANK_FACE, animation->m_frame78, animation->m_speed84);
}

void Character::CreateChara() {
    if (!IsLoaded()) return;
    m_chara_b8 = XG_NEW Common::Chara(m_resource18, Eva::EmMatrix(Eva::EmMathConst::mIdentity), 1, 0);
    m_chara_b8->vf23();
    MapWorld* map = GetMap(0);
    if (map == nullptr || map->m_physics == nullptr) m_chara_b8->vf51(0, 0.0f);
    if (m_bank110 == -1) {
        m_bank110 = 0;
        m_motion114 = 0;
    }
    m_chara_b8->vf21(m_bank110, m_motion114, 0.0f, 0);
    m_chara_b8->vf21(BANK_EYE, 0, 0.0f, 0);
    m_chara_b8->vf21(BANK_FACE, 0, 0.0f, 0);
    m_flags100 |= FLAG_LOADED;
    m_chara_b8->vf43();
    if (m_part160 != nullptr) m_part160->SetData(m_resource18->m_data);
    m_body_shape31c = m_chara_b8->vf155();
}

void Character::Draw(Job::HandlePrefix* job) {
    if (!g_1415681d0->sub_1406694b0()) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1c);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    if (m_chara_b8 != nullptr && IsDrawn()) {
        Eva::EmShaderContext* shader = context->GetShaderContext();
        Eva::EmVector a, b, c;
        float ratio;
        shader->GetFadeColor(&a, &b, &c, &ratio);
        const Eva::EmVector fade_a = GetGray(m_fade130.x);
        const Eva::EmVector fade_b = GetGray(m_fade130.y);
        const Eva::EmVector fade_c = GetGray(m_fade130.z);
        shader->SetFadeColor(fade_a, fade_b, fade_c, m_fade130.w, 0);
        m_chara_b8->vf09(context);
        shader->SetFadeColor(a, b, c, ratio, 0);
    }
    device->PopPriority();
}

void Character::UpdateAnimation(Job::HandlePrefix* job) {
    const float delta = Common::GetFrameDelta();
    UpdateMotion(delta);
    if (m_chara_b8 == nullptr || !(m_flags100 & FLAG_LOADED)) return;
    if (m_chara_b8->vf162() == -1) return;
    Common::CharaAnimation* animation = m_chara_b8->vf104(-1);
    if (animation == nullptr) return;
    m_chara_b8->vf02(delta);
    m_chara_b8->vf03(delta);
    const float frame = animation->m_frame78;
    if (static_cast<int>(frame) == static_cast<int>(60.0f / Common::GetNominalFrameRate()) &&
        m_is_center_unknown140) {
        m_is_center_unknown140 = 0;
        Eva::EmMatrix node;
        m_chara_b8->vf72(node, 2);
        m_center150.v = Transform(Eva::EmMathConst::vZero, node);
    }
}

void Character::UpdatePhysics(Job::HandlePrefix* job) {
    const float delta = Common::GetFrameDelta();
    if (m_chara_b8 != nullptr && (m_flags100 & FLAG_LOADED)) m_chara_b8->vf04(delta, 0);
}

void Character::Update(Job::HandlePrefix* job) {
    if (IsLoaded()) UpdateState();
}

int Character::ShowCostume() {
    if (!m_is_costume_changed324) return 1;
    if (!IsLoaded()) return 0;
    MapPhysicsWorld* physics = nullptr;
    if (MapWorld* map = GetMap(0)) physics = map->m_physics;
    if (m_attachments20[GetOther()].size() != 0) {
        m_chara_b8->vf116();
        for (unsigned int i = 0; i < m_attachments20[GetOther()].size(); ++i) {
            m_attachments20[GetOther()][i]->Release();
            if (m_attachments20[GetOther()][i] != nullptr) {
                delete m_attachments20[GetOther()][i];
                m_attachments20[GetOther()][i] = nullptr;
            }
        }
        m_attachments20[GetOther()].clear();
        m_attachment_parts50[GetOther()].clear();
        m_chara_b8->vf118();
        if (physics == nullptr) m_chara_b8->vf51(0, 0.0f);
    }
    if (m_part_sets80[GetOther()].size() != 0) {
        for (std::vector<Common::ModelPartSet*>::iterator it = m_part_sets80[GetOther()].begin();
             it != m_part_sets80[GetOther()].end(); ++it) {
            for (int i = 0; i < CharacterLook::PART_NUM; ++i) {
                if ((*it)->GetPart(i) == nullptr) continue;
                m_part160->ResetTaken(i);
                Common::ModelPartResource* resource = m_part160->Take(i, m_loaded_parts2f4[i]);
                m_chara_b8->vf109(i, reinterpret_cast<Common::CharaSub370*>(resource));
                if (physics == nullptr) m_chara_b8->vf51(0, 0.0f);
            }
            (*it)->Clear();
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
        }
        m_part_sets80[GetOther()].clear();
    }
    for (std::vector<Common::ModelPartSet*>::iterator it = m_part_sets80[m_current_b0].begin();
         it != m_part_sets80[m_current_b0].end(); ++it) {
        Common::ModelPartSet* set = *it;
        if (set == nullptr) continue;
        for (int i = 0; i < CharacterLook::PART_NUM; ++i) {
            Common::ModelPartResource* resource = set->GetPart(i);
            if (resource == nullptr) continue;
            m_chara_b8->vf109(i, reinterpret_cast<Common::CharaSub370*>(resource));
            if (physics == nullptr) m_chara_b8->vf51(0, 0.0f);
        }
    }
    if (m_attachments20[m_current_b0].size() != 0) {
        for (unsigned int i = 0; i < m_attachments20[m_current_b0].size(); ++i) {
            m_chara_b8->vf114(i, m_attachments20[m_current_b0][i]);
            m_chara_b8->vf115(i, m_attachment_parts50[m_current_b0][i]);
        }
        if (m_is_costume_changed324) {
            m_chara_b8->vf118();
            if (physics == nullptr) m_chara_b8->vf51(0, 0.0f);
        }
    }
    return 1;
}

int Character::ShowParts() {
    if (m_part160 == nullptr) return 1;
    int is_ready = 1;
    for (int i = 0; i < CharacterLook::PART_NUM; ++i) {
        if (m_loaded_parts2f4[i] < 0) continue;
        if (!m_part160->IsReady(i)) {
            is_ready = 0;
            continue;
        }
        Common::ModelPartResource* resource = m_part160->Take(i, m_loaded_parts2f4[i]);
        if (resource == nullptr) continue;
        m_chara_b8->vf109(i, reinterpret_cast<Common::CharaSub370*>(resource));
        MapWorld* map = static_cast<MapWorld*>(Battle::GetGlobalActionAux(0));
        if (map == nullptr || map->m_physics == nullptr) m_chara_b8->vf51(0, 0.0f);
    }
    return is_ready;
}

void Character::UpdateFace(const void* file, int bank, float frame, float step) {
    if (file == nullptr) return;
    const Battle::BacFile* bac = static_cast<const Battle::BacFile*>(file);
    const Battle::BacEntry* entry = Battle::sub_140195cb0(bac);
    entry += m_motion114;
    const Battle::BacTypeList* list = Battle::sub_1400bdfe0(bac, entry, 0);
    if (list == nullptr) return;
    const Battle::BacType00Animation* items = static_cast<const Battle::BacType00Animation*>(Battle::sub_140195cf0(list, bac));
    const float previous = frame - step;
    for (int i = 0; i < list->m_count02; ++i) {
        const Battle::BacType00Animation& item = items[i];
        if (item.m_eanType08 != bank) continue;
        const float start = static_cast<unsigned short>(item.m_hdr.m_startTime00);
        const float end = start + static_cast<unsigned short>(item.m_hdr.m_duration02);
        if (previous < start && start <= frame) {
            Common::CharaAnimation::PlayParameter play;
            play.id = item.m_eanIndex0a;
            play.flags = item.m_flags0c;
            play.start = static_cast<unsigned short>(item.m_frameStart10);
            play.end = item.m_frameEnd12;
            play.loop_start = item.m_frameLoop14;
            play.speed = item.m_speed18;
            play.blend = item.m_blendWeight1c;
            play.blend_rate = item.m_blendTime20;
            Battle::ComputeMotionBlendParams(&play.blend, &play.blend_rate);
            if (item.m_flags0c & 0x10000) {
                m_chara_b8->vf22(item.m_eanType08);
            } else {
                m_chara_b8->vf20(bank, play, 0);
            }
        } else if (previous < end && end <= frame) {
            Common::CharaAnimation::PlayParameter play;
            play.blend_rate = 0.2f;
            Battle::ComputeMotionBlendParams(&play.blend, &play.blend_rate);
            m_chara_b8->vf20(bank, play, 0);
        }
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
