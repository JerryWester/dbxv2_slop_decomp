// The game marks its operator new noexcept here, as in Demo/Stage.
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/Heap.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "Game/Demo/Actor.h"
#include "Eva/Animation.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/Model.h"
#include "Eva/Skeleton.h"
#include "DynToon/DynToonMaterialBlockMapper.h"
#include "Game/Battle/MobCharacterFiles.h"
#include "Game/Common/AvatarDataManager.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Demo/FileName.h"
#include "Job/Functor.h"
#include "render_pass_x64/Game/Common/GameRenderPass.h"
#include "render_pass_x64/Game/Common/Scene.h"

// The game calls this member in FindAnimation. Where it expands it, the length is passed.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
}

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
namespace Job {
inline Helper::~Helper() { Clear(); }
inline void Helper::Remove(HandlePrefix* handle) {
    handle->Detach();
    m_jobs.remove(handle);
}
}
namespace Game {
namespace Battle {
void SetRotationXYZ(Eva::EmMatrix* matrix, float x, float y, float z);
void SetRotationFromBasis(Eva::EmVector* rotation, const Eva::EmMatrix* basis);
void GetEulerAngles(const Eva::EmQuat* q, float* x, float* y, float* z);
}
extern Common::AvatarDataManager* g_141568240;
int sub_140290000(const char* code);  // character code to id
int sub_1402900c0(int chara);         // nonzero for created characters
namespace Demo {

namespace {
inline Job::QueuePrefix* GetSection(int section) {
    return reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(section));
}
inline float GetStep(float speed, float delta) {
    const float frames = Common::GetRenderFrameRate() * delta;
    return speed * frames;
}
inline const Eva::EmQuat& AsQuat(const Eva::EmVector& v) { return reinterpret_cast<const Eva::EmQuat&>(v); }
inline void SetSubBuffer(Common::IChara* chara, int type, const unsigned int& id) {
    chara->vf133(type, reinterpret_cast<const int*>(&id));
}
inline float ToRadians(float degrees) { return degrees * 0.0174532924f; }
inline void SetRotationY(Eva::EmMatrix* m, float angle) {
    const float c = cosf(angle);
    const float s = sinf(angle);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m->Row(0) = identity.Row(0);
    m->Row(1) = identity.Row(1);
    m->Row(2) = identity.Row(2);
    m->Row(3) = identity.Row(3);
    m->m[0][0] = c;
    m->m[0][2] = -s;
    m->m[2][0] = s;
    m->m[2][2] = c;
}
inline bool IsEqual(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
inline float Saturate(float value) { return value < 0.0f ? 0.0f : value < 1.0f ? value : 1.0f; }
inline float Lerp(float to, float from, float rate) { return (to - from) * rate + from; }
inline float GetRed(const Eva::EmColor32& color) { return (color.value >> 16 & 0xff) * (1.0f / 255.0f); }
inline float GetGreen(const Eva::EmColor32& color) { return (color.value >> 8 & 0xff) * (1.0f / 255.0f); }
inline float GetBlue(const Eva::EmColor32& color) { return (color.value & 0xff) * (1.0f / 255.0f); }
inline float GetAlpha(const Eva::EmColor32& color) { return (color.value >> 24) * (1.0f / 255.0f); }
inline unsigned int PackChannel(float value) {
    unsigned int v = static_cast<unsigned int>(value * 255.0f > 0.0f ? value * 255.0f : 0.0f);
    return v < 255 ? v : 255;
}
inline unsigned int PackColor(float red, float green, float blue, float alpha) {
    unsigned int r = PackChannel(red);
    unsigned int g = PackChannel(green);
    unsigned int b = PackChannel(blue);
    unsigned int a = PackChannel(alpha);
    return (((a << 8) | (r & 0xff)) << 16) | (((g << 8) | b) & 0xffffff);
}
inline DynToon::TRUColorCustomizer* GetEyeCustomizer(Common::IChara* chara) {
    DynToon::DynToonRUController* controller = chara->vf168(2);
    return controller ? controller->GetColorCustomizer() : nullptr;
}
inline Eva::EmMaterialContainer* GetEyeMaterials(Common::IChara* chara) {
    Eva::Skeleton* skeleton = chara->vf166();
    Eva::Model* model = skeleton ? skeleton->GetModel(2) : nullptr;
    return model ? model->GetMaterial() : nullptr;
}
inline Common::RenderPassSubSceneId SubScene(int id) { return static_cast<Common::RenderPassSubSceneId>(id); }
inline Eva::EmDrawContext* GetContext(Job::HandlePrefix* job) {
    const unsigned int id = job->GetContextId();
    return Eva::EmDraw::GetInstance()->GetContext(id);
}
}

// The same function expanded and on its own, as in Demo/Stage.
__forceinline Job::HandlePrefix* Actor::RegisterJobImpl(Job::QueuePrefix* queue, Actor* receiver,
                                                        JobCallback callback, void* owner) {
    Job::HandlePrefix* job =
        queue->Submit(new (nullptr, -1, nullptr) Job::Functor<Actor>(receiver, callback), owner);
    if (job) m_jobs.push_back(job);
    return job;
}

Job::HandlePrefix* Actor::RegisterJob(Job::QueuePrefix* queue, Actor* receiver, JobCallback callback, void* owner) {
    return RegisterJobImpl(queue, receiver, callback, owner);
}

int FindAnimation(const char* name, Common::IChara* chara, int slot, int is_long) {
    std::string text;
    int result = -1;
    if (!name) return result;
    text.assign(name);
    if (text.empty()) return result;
    Common::CharaAnimation* animation = chara->vf104(static_cast<short>(slot));
    if (!animation) return result;
    if (slot == 10 || slot == 11 || slot == 5) {
        // The names of these start with the code of a character.
        int skip = 4;
        if (is_long && (slot == 10 || slot == 11)) skip = 8;
        std::string rest(name);
        if (static_cast<int>(rest.size()) >= skip) {
            rest.erase(0, skip);
            if (Eva::AnimationSequencer* sequencer = animation->m_current) {
                for (int i = 0; i < static_cast<int>(sequencer->GetAnimationNum()); ++i) {
                    std::string entry(sequencer->GetAnimationName(i));
                    if (entry.find(rest) != std::string::npos) return i;
                }
            }
        }
    }
    if (Eva::AnimationSequencer* sequencer = animation->m_current) {
        for (int i = 0; i < static_cast<int>(sequencer->GetAnimationNum()); ++i) {
            if (_stricmp(text.c_str(), sequencer->GetAnimationName(i)) == 0) {
                result = i;
                break;
            }
        }
    }
    return result;
}

Actor::Actor() : m_visible_c18(1), m_monitor_c20(0) {
    memset(m_slots18, 0, sizeof(m_slots18));
}

ActorChara::ActorChara()
    : m_id00(-1), m_chara08(nullptr), m_entry10(nullptr), m_resource18(nullptr), m_given20(0), m_code24(0),
      m_unknown28(0), m_unknown2c(0), m_avatar30(-1), m_created34(0), m_second38(0), m_third3c(0),
      m_rotation_x40(0.0f), m_rotation_y44(0.0f), m_rotation_z48(0.0f),
      m_position50(Eva::EmMathConst::vW), m_fade_num88(0), m_fade_from8c(0.0f), m_fade90(0.0f), m_fade_now94(0.0f),
      m_fade_time98(0.0f), m_fade_frames9c(0.0f), m_eye_time1f0(0.0f), m_eye_state1f4(0), m_height520(0.0f),
      m_unknown524(0), m_unknown528(0), m_has_suffix52c(0), m_has_suffix530(0),
      m_move_from540(Eva::EmMathConst::vW), m_move_to550(Eva::EmMathConst::vW), m_move_time560(-1.0f),
      m_move_frames564(-1.0f), m_turn_from568(0.0f), m_turn_to56c(0.0f), m_turn_time570(-1.0f),
      m_turn_frames574(-1.0f) {}

Actor::~Actor() { Release(); }

// Brings the motions to their last frame, for a scene that is skipped.
static inline Eva::AnimationSequencer* GetSequencer(const Common::CharaAnimation* animation) {
    return animation != nullptr ? animation->GetCurrent() : nullptr;
}

void Actor::SkipMotions() {
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_chara00) continue;
        if (Common::IChara* chara = slot.m_chara00->m_chara08) {
            Common::CharaAnimation* animation = chara->vf104(-1);
            Eva::AnimationSequencer* sequencer = GetSequencer(animation);
            if (sequencer) {
                animation->SetFrame(sequencer->GetFrameNum());
                animation->Calculate(1.0f / 30.0f);
            }
        }
        slot.m_chara00->Animate(1.0f / 30.0f);
        ActorChara* actor = slot.m_chara00;
        if (actor->m_chara08 && actor->m_chara08->vf162() != -1) actor->m_chara08->vf04(1.0f / 30.0f, 0);
    }
}

void Actor::ResetFades() {
    for (int i = 0; i < kSlots; ++i) {
        ActorChara* actor = m_slots18[i].m_chara00;
        if (!actor) continue;
        const float value = actor->m_fade_num88 <= 0 ? 0.0f : actor->m_fade90;
        if (actor->m_chara08) {
            for (unsigned int j = 0; j < 10; ++j) actor->m_chara08->vf91(j, value, 3);
        }
        actor->m_fade_num88 = 0;
        actor->m_fade_from8c = 0.0f;
        actor->m_fade90 = 0.0f;
        actor->m_fade_now94 = 0.0f;
        actor->m_fade_time98 = 0.0f;
        actor->m_fade_frames9c = 0.0f;
    }
}

void Actor::FinishMorphs() {
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        Morph* morph = slot.m_morph48;
        if (!morph) continue;
        Common::IChara* chara = slot.m_chara00 ? slot.m_chara00->m_chara08 : nullptr;
        if (!chara) continue;
        chara->vf39(morph->m_from00);
        chara->vf41(morph->m_to04);
        chara->vf42(morph->m_end0c);
        if (slot.m_morph48) {
            delete slot.m_morph48;
            slot.m_morph48 = nullptr;
        }
    }
}

// Adds the code of the character to the name of a file of the kinds 23 and 24.
void ActorChara::AddCodeSuffix(int kind, std::string& name) {
    if (kind == 23) {
        if (m_has_suffix52c) {
            name.append("_");
            name.append(GetCharacterCode(m_code24));
        }
    } else if (kind == 24) {
        if (m_has_suffix530) {
            name.append("_");
            name.append(GetCharacterCode(m_code24));
        }
    }
}

void Actor::QueueDraw(Job::HandlePrefix* job) {
    if (!job || !m_visible_c18) return;
    GetContext(job);
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_chara00) continue;
        RegisterJob(GetSection(23), this, &Actor::DrawJob, &slot);
    }
}

void Actor::QueueDraw2(Job::HandlePrefix* job) {
    if (!job || !m_visible_c18) return;
    GetContext(job);
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_chara00) continue;
        RegisterJob(GetSection(23), this, &Actor::Draw2Job, &slot);
    }
}

void Actor::DrawEdges(Eva::EmDrawContext* context, int kind) {
    if (!m_visible_c18) return;
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    for (unsigned int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28) continue;
        if (kind) {
            if (!slot.m_kind2c) continue;
        } else {
            if (slot.m_kind2c) continue;
        }
        if (scene) scene->ApplyCharaEdgeParam(context, i, i, i);
        if (slot.m_chara00 && slot.m_chara00->m_chara08) slot.m_chara00->m_chara08->vf13(context);
    }
}

void Actor::QueueDraw1(Job::HandlePrefix* job) {
    if (!job || !m_visible_c18) return;
    GetContext(job);
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_chara00) continue;
        RegisterJob(GetSection(23), this, &Actor::Draw1Job, &slot);
    }
}

void Actor::Draw7(Eva::EmDrawContext* context) {
    if (!m_visible_c18) return;
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_unknown30) continue;
        if (slot.m_chara00 && slot.m_chara00->m_chara08) slot.m_chara00->m_chara08->vf11(context);
    }
}

void Actor::QueueDraw7(Job::HandlePrefix* job) {
    if (!job || !m_visible_c18) return;
    GetContext(job);
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_unknown30 || !slot.m_chara00) continue;
        RegisterJob(GetSection(23), this, &Actor::Draw7Job, &slot);
    }
}

void Actor::QueueDraw20(Job::HandlePrefix* job) {
    if (!job || !m_visible_c18) return;
    GetContext(job);
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_chara00) continue;
        RegisterJob(GetSection(23), this, &Actor::Draw20Job, &slot);
    }
}

void Actor::QueueDraw22(Job::HandlePrefix* job) {
    if (!job || !m_visible_c18) return;
    GetContext(job);
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_chara00) continue;
        RegisterJob(GetSection(23), this, &Actor::Draw22Job, &slot);
    }
}

void Actor::QueueDraw21(Job::HandlePrefix* job) {
    if (!job || !m_visible_c18) return;
    GetContext(job);
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_draws20 || !slot.m_visible28 || !slot.m_chara00) continue;
        RegisterJob(GetSection(23), this, &Actor::Draw21Job, &slot);
    }
}

ActorChara* Actor::GetActor(int index) {
    if (!IsSlot(index)) return nullptr;
    return m_slots18[index].m_chara00;
}

int Actor::GetCode(int index) {
    if (IsSlot(index)) {
        ActorChara* actor = m_slots18[index].m_chara00;
        if (actor && actor->m_chara08) return actor->m_chara08->vf30();
    }
    return -1;
}

Common::IChara* Actor::sub_140370680(int index) {
    if (IsSlot(index)) {
        Slot& slot = m_slots18[index];
        if (slot.m_visible28 && slot.m_chara00 && slot.m_chara00->m_chara08) return slot.m_chara00->m_chara08;
    }
    return nullptr;
}

Eva::EmVector Actor::GetNodePosition(int index, int node) {
    Eva::EmVector position = Eva::EmMathConst::vW;
    if (IsSlot(index)) {
        ActorChara* actor = m_slots18[index].m_chara00;
        if (actor && actor->m_chara08) actor->m_chara08->vf66(position, node);
    }
    return position;
}

int Actor::GetUnknown28(int index) {
    if (IsSlot(index)) {
        ActorChara* actor = m_slots18[index].m_chara00;
        if (actor && actor->m_chara08) return actor->m_chara08->vf29();
    }
    return -1;
}

void* Actor::GetUnknown10(int index) {
    if (!IsSlot(index)) return nullptr;
    return m_slots18[index].m_unknown10;
}

void* Actor::GetUnknown50(int index) {
    if (IsSlot(index) && m_slots18[index].m_visible28) return m_slots18[index].m_unknown50;
    return nullptr;
}

int Actor::IsCreated(int index) {
    if (!IsSlot(index)) return -1;
    ActorChara* actor = m_slots18[index].m_chara00;
    return actor ? actor->m_created34 : 0;
}

int Actor::IsLoaded() {
    for (unsigned int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_chara00) continue;
        if (slot.m_chara00->m_resource18) slot.m_chara00->m_resource18->Poll();
        if (slot.m_chara00->m_resource18 && slot.m_chara00->m_resource18->m_state16c != 8) return 0;
    }
    return 1;
}

namespace {
// GUESS: names of the records.
struct CharacterRecord {
    std::uint64_t m_name00;
    int m_unknown08;
    unsigned char m_unknown0c[0x34];
};
struct AvatarRecord {
    short m_code00;
    unsigned char m_unknown02[0x4e];
};
inline const FileRecord* AsRecord(const void* record) { return static_cast<const FileRecord*>(record); }
inline const CharacterRecord* GetCharacterRecords(const FileHeader* file) {
    const void* scene = file->GetSection30();
    if (!scene) return nullptr;
    return reinterpret_cast<const CharacterRecord*>(GetName78(AsRecord(scene), reinterpret_cast<const char*>(file)));
}
inline const char* GetCharacterName(const FileHeader* file, int index) {
    const char* texts = reinterpret_cast<const char*>(file);
    const void* scene = file->GetSection30();
    if (scene && index >= 0 && index < static_cast<const int*>(scene)[0x1d]) {
        const CharacterRecord* records =
            reinterpret_cast<const CharacterRecord*>(GetName78(AsRecord(scene), texts));
        if (records) return GetName00(AsRecord(&records[index]), texts);
    }
    return nullptr;
}
}

// Makes the characters that the file names. One is there already if the
// caller gave it, the name AVT_n stands for a created character.
void Actor::Load(const FileHeader* file) {
    if (!file) return;
    g_mob_files->GetFile(0);
    int created = 0;
    for (unsigned int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        int avatar = -1;
        int second = 0;
        int third = 0;
        slot.m_named18 = GetCharacterName(file, i) != nullptr;
        if (!slot.m_named18 || slot.m_chara00 || slot.m_refused24) continue;
        slot.m_chara00 = new (nullptr, -1, nullptr) ActorChara;
        if (!slot.m_chara00) continue;
        const CharacterRecord* records = GetCharacterRecords(file);
        if (!records) continue;
        if (slot.m_given08) {
            if (sub_1402900c0(slot.m_given08->vf30())) {
                ++created;
                second = created == 2;
                if (created == 3) third = 1;
            }
            ActorChara* actor = slot.m_chara00;
            if (Common::IChara* chara = slot.m_given08) {
                actor->Release();
                actor->m_id00 = i;
                actor->m_code24 = chara->vf30();
                actor->m_unknown28 = chara->vf29();
                actor->m_unknown2c = chara->vf155();
                actor->m_created34 = sub_1402900c0(actor->m_code24);
                actor->m_second38 = second;
                actor->m_third3c = third;
                actor->m_resource18 = new (nullptr, -1, nullptr) Common::CharaResourceBase;
                actor->m_chara08 = chara;
                actor->m_given20 = 1;
            }
            slot.m_chara00->sub_140371040(file, i);
        } else {
            std::string prefix("AVT_", 4);
            const char* text = GetName00(AsRecord(&records[static_cast<int>(i)]), reinterpret_cast<const char*>(file));
            std::string name;
            name.assign(text, strlen(text));
            int code;
            int unknown28;
            if (name.find(prefix) != std::string::npos) {
                std::string number(std::move(name));
                number.erase(0, prefix.size());
                const int index = atoi(number.c_str());
                if (index >= 0 && index < static_cast<int>(file->m_unknown10[0])) {
                    code = static_cast<const AvatarRecord*>(file->GetSection38())[index].m_code00;
                    avatar = index;
                } else {
                    code = 100;
                }
                unknown28 = 0;
            } else if (name == "XEG") {
                code = sub_140290000("HUM");
                unknown28 = 0;
            } else {
                code = sub_140290000(name.c_str());
                unknown28 = records[i].m_unknown08;
            }
            if (sub_1402900c0(code) && avatar < 0) {
                ++created;
                second = created == 2;
                if (created == 3) third = 1;
            }
            ActorChara* actor = slot.m_chara00;
            actor->Release();
            actor->m_id00 = i;
            actor->m_code24 = code;
            actor->m_unknown28 = unknown28;
            actor->m_unknown2c = 0;
            actor->m_created34 = sub_1402900c0(code);
            actor->m_second38 = second;
            actor->m_third3c = third;
            actor->m_resource18 = new (nullptr, -1, nullptr) Common::CharaResourceBase;
            actor->m_given20 = 0;
            actor->m_avatar30 = avatar;
            if (actor->m_second38 || actor->m_third3c) {
                actor->m_code24 = sub_140290000("FOF");
                actor->m_created34 = 0;
                actor->m_unknown28 = 0;
            }
        }
    }
    const char* title = static_cast<const char*>(file->GetSection20());
    m_name_c48.assign(title, strlen(title));
}

void Actor::Update(float delta) {
    for (unsigned int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_moves1c || !slot.m_visible28) continue;
        slot.m_delta58 = delta;
        RegisterJobImpl(GetSection(7), this, &Actor::AnimateJob, &slot);
        RegisterJobImpl(GetSection(8), this, &Actor::MoveJob, &slot);
        RegisterJobImpl(GetSection(11), this, &Actor::PoseJob, &slot);
    }
    UpdateSubBuffer(delta);
}

void ActorChara::MoveTo(const Eva::EmVector& from, const Eva::EmVector& to, int frames) {
    m_move_from540 = Eva::EmMathConst::vW;
    m_move_to550 = Eva::EmMathConst::vW;
    m_move_time560 = -1.0f;
    m_move_frames564 = -1.0f;
    if (frames > 0) {
        const float time = static_cast<float>(frames);
        m_move_from540 = from;
        m_move_to550 = to;
        m_move_time560 = time;
        m_move_frames564 = time;
    } else {
        m_position50 = to;
    }
}

void Actor::SetDraws(int index, int draws) { m_slots18[index].m_draws20 = draws; }

void Actor::SetUnknown30(int index, int value) { m_slots18[index].m_unknown30 = value; }

// Moves a character with the one that it hangs on, and turns its head.
void ActorChara::Move(float delta) {
    if (!m_chara08) return;
    if (m_parent_a0.m_chara08 && m_parent_a0.m_frames30 > 0.0f) {
        Eva::EmVector own;
        Eva::EmVector place;
        m_chara08->vf66(own, m_parent_a0.m_node00);
        m_parent_a0.m_chara08->vf66(place, m_parent_a0.m_parent_node10);
        place.v = _mm_add_ps(_mm_add_ps(place.v, _mm_sub_ps(m_position50.v, own.v)), m_parent_a0.m_offset20.v);
        place.w = 1.0f;
        m_position50 = place;
        m_parent_a0.m_frames30 -= delta * 60.0f;
        if (m_parent_a0.m_frames30 <= 1.0f) {
            m_parent_a0.m_frames30 = 0.0f;
            m_position50 = m_parent_a0.m_end40;
        }
        const Eva::EmVector position = m_position50;
        Eva::EmMatrix rotation;
        Battle::SetRotationXYZ(&rotation, m_rotation_x40, m_rotation_y44, m_rotation_z48);
        m_chara08->vf60(rotation);
        m_chara08->vf59(position);
        if (m_chara08->vf162() != -1) {
            m_chara08->vf02(0.0f);
            m_chara08->vf03(0.0f);
            Common::ApplyGaze(m_chara08, &m_gaze60);
            m_gaze60.Advance(0.0f);
            UpdateEyeColor(0.0f);
        }
    }
    if (m_look150.m_mode00 == 1 && !(m_look150.m_flags34 & 0x10000) && m_look150.m_chara08) {
        int node = m_look150.m_node10;
        if (node < 0) node = m_look150.m_chara08->vf65(3);
        m_look150.m_chara08->vf67(m_look150.m_place20, node);
        m_look150.m_flags34 |= 0x10000;
    }
    const float turn = GetStep(m_look150.m_speed30, delta);
    m_chara08->vf92(turn, 0.0f, m_look150.m_flags34,
                    m_look150.m_chara08, m_look150.m_node10, m_look150.m_place20);
}

void Actor::sub_1403722c0(int index, Common::IChara* chara) {
    if (!IsSlot(index)) return;
    if (chara) {
        m_slots18[index].m_given08 = chara;
        m_slots18[index].m_refused24 = 0;
    } else {
        m_slots18[index].m_refused24 = 1;
    }
}

void Actor::sub_1403722f0(int index, void* owner) {
    if (!IsSlot(index)) return;
    if (owner) {
        m_slots18[index].m_given08 = *reinterpret_cast<Common::IChara**>(static_cast<char*>(owner) + 0x4d8);
        m_slots18[index].m_unknown10 = owner;
        m_slots18[index].m_refused24 = 0;
    } else {
        m_slots18[index].m_refused24 = 1;
    }
}

void ActorChara::Release() {
    RestoreEyeColors();
    if (m_entry10) {
        g_141568240->RemoveEntry(m_entry10);
        m_entry10 = nullptr;
    }
    if (m_given20 == 0) {
        if (m_chara08) {
            delete m_chara08;
            m_chara08 = nullptr;
        }
        if (m_resource18) {
            delete m_resource18;
            m_resource18 = nullptr;
        }
    }
    if (m_given20 == 1) {
        if (m_chara08) {
            m_chara08->vf25(23);
            m_chara08->vf25(24);
        }
        if (m_resource18) {
            delete m_resource18;
            m_resource18 = nullptr;
        }
    }
}

void Actor::Reset() {
    for (unsigned int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (ActorChara* actor = slot.m_chara00) {
            actor->m_position50 = Eva::EmMathConst::vW;
            actor->m_rotation_x40 = 0.0f;
            actor->m_rotation_y44 = 0.0f;
            actor->m_rotation_z48 = 0.0f;
            if (actor->m_chara08) {
                for (unsigned int j = 0; j < 10; ++j) actor->m_chara08->vf91(j, 0.0f, 3);
            }
            actor->m_fade_num88 = 0;
            actor->m_fade_from8c = 0.0f;
            actor->m_fade90 = 0.0f;
            actor->m_fade_now94 = 0.0f;
            actor->m_fade_time98 = 0.0f;
            actor->m_fade_frames9c = 0.0f;
            actor->m_eye_color_f0.m_active00 = 0;
            actor->RestoreEyeColors();
            if (actor->m_chara08) {
                const int value = actor->m_unknown28;
                if (actor->m_chara08->vf29() != value) actor->m_chara08->vf26(value);
                actor->m_chara08->vf43();
                Eva::EmMatrix rotation;
                Battle::SetRotationXYZ(&rotation, actor->m_rotation_x40, actor->m_rotation_y44,
                                       actor->m_rotation_z48);
                actor->m_chara08->vf60(rotation);
                actor->m_chara08->vf59(actor->m_position50);
                actor->m_chara08->vf01(0.0f, 0);
                actor->m_chara08->vf51(0, 0.0f);
                actor->m_chara08->vf04(0.0f, 0);
            }
        }
        if (slot.m_morph48) {
            delete slot.m_morph48;
            slot.m_morph48 = nullptr;
        }
        StopSubBuffer(i);
    }
}

void ActorChara::TurnTo(float from, float to, int frames) {
    m_turn_from568 = 0.0f;
    m_turn_to56c = 0.0f;
    m_turn_time570 = -1.0f;
    m_turn_frames574 = -1.0f;
    if (frames > 0) {
        m_turn_from568 = from;
        m_turn_frames574 = m_turn_time570 = static_cast<float>(frames);
        m_turn_to56c = to;
        return;
    }
    if (!m_chara08) return;
    Eva::EmMatrix rotation;
    m_chara08->vf62(rotation);
    SetRotationY(&rotation, ToRadians(to));
    Eva::EmQuat turn;
    Battle::SetRotationFromBasis(reinterpret_cast<Eva::EmVector*>(&turn), &rotation);
    Eva::EmVector angles;
    Battle::GetEulerAngles(&turn, &angles.x, &angles.y, &angles.z);
    m_rotation_x40 = angles.x;
    m_rotation_y44 = angles.y;
    m_rotation_z48 = angles.z;
}

void ActorChara::SetLook(int mode, Common::IChara* target, int node, const Eva::EmVector& place, float speed,
                         unsigned int flags) {
    int id = -1;
    if (target && node >= 0) id = target->vf65(node);
    m_look150.m_mode00 = mode;
    m_look150.m_chara08 = target;
    m_look150.m_node10 = id;
    m_look150.m_place20 = place;
    m_look150.m_speed30 = speed;
    m_look150.m_flags34 = flags;
}

void Actor::SetParent(int index, int node, int parent, int parent_node, const Eva::EmVector& offset, int frames) {
    if (!IsSlot(index)) return;
    ActorChara* actor = m_slots18[index].m_chara00;
    if (!actor) return;
    ActorChara* other = m_slots18[parent].m_chara00;
    Common::IChara* chara = other ? other->m_chara08 : nullptr;
    if (!chara) return;
    const float time = static_cast<float>(frames);
    ActorChara::Parent& link = actor->m_parent_a0;
    link.m_node00 = node;
    link.m_chara08 = chara;
    link.m_parent_node10 = parent_node;
    link.m_offset20 = offset;
    link.m_frames30 = time;
    link.m_total34 = time;
    actor->m_parent_a0.m_end40 = actor->m_position50;
}

void ActorChara::StartFade(int num, float from, float to, int frames) {
    m_fade_num88 = num;
    m_fade_from8c = from;
    m_fade90 = to;
    m_fade_frames9c = m_fade_time98 = static_cast<float>(frames);
    if (m_fade_num88 <= 0) {
        for (unsigned int i = 0; i < 10; ++i) m_chara08->vf91(i, 0.0f, 3);
    }
}

void Actor::StartMorph(int index, const Morph& morph) {
    if (!IsSlot(index)) return;
    Slot& slot = m_slots18[index];
    if (slot.m_morph48) {
        delete slot.m_morph48;
        slot.m_morph48 = nullptr;
    }
    slot.m_morph48 = new (nullptr, -1, nullptr) Morph;
    if (!slot.m_morph48) return;
    slot.m_morph48->m_from00 = morph.m_from00;
    slot.m_morph48->m_to04 = morph.m_to04;
    slot.m_morph48->m_start08 = morph.m_start08;
    slot.m_morph48->m_end0c = morph.m_end0c;
    slot.m_morph48->m_frames10 = morph.m_frames10;
    slot.m_morph48->m_time14 = 0.0f;
}

void ActorChara::StartGaze(int a, int from, int to, int frames, int fade) {
    m_gaze60.m_active00 = 1;
    m_gaze60.m_unk04 = a;
    m_gaze60.m_from08 = from;
    m_gaze60.m_to0c = to;
    m_gaze60.m_frames1c = m_gaze60.m_time18 = static_cast<float>(frames);
    m_gaze60.m_hold20 = static_cast<float>(fade);
    m_gaze60.m_elapsed24 = 0.0f;
}

void ActorChara::StartEyeColor(const Eva::EmColor32& from, const Eva::EmColor32& to, int frames) {
    m_eye_color_f0.m_active00 = 1;
    m_eye_color_f0.m_from04 = from;
    m_eye_color_f0.m_to08 = to;
    m_eye_color_f0.m_frames10 = m_eye_color_f0.m_time0c = static_cast<float>(frames);
}

void ActorChara::SetShake(int part, const Unknown200& shake) {
    if (part >= 10) {
        for (int i = 0; i < 10; ++i) {
            m_unknown200[i] = shake;
            m_unknown200[i].m_time40 = 0.0f;
        }
    } else if (part >= 0 && part <= 9) {
        m_unknown200[part] = shake;
        m_unknown200[part].m_time40 = 0.0f;
    }
}

void Actor::SetWorld(Common::CharaWorld778* world) {
    if (!world) return;
    for (int i = 0; i < kSlots; ++i) {
        ActorChara* actor = m_slots18[i].m_chara00;
        if (!actor) continue;
        if (Common::IChara* chara = actor->m_chara08) {
            chara->vf34(nullptr);
            chara->vf34(world);
        }
    }
}

void Actor::sub_140373380(int index, int visible) {
    if (IsSlot(index)) m_slots18[index].m_visible28 = visible;
}

void ActorChara::SetEyes(const Unknown190Base& eyes) {
    static_cast<Unknown190Base&>(m_unknown190) = eyes;
    m_eye_time1f0 = 0.0f;
    m_eye_state1f4 = 1;
}

// Brings the characters into the pose that the scene starts with.
void Actor::StartPoses() {
    for (int i = 0; i < kSlots; ++i) {
        ActorChara* actor = m_slots18[i].m_chara00;
        if (!actor || !actor->m_chara08) continue;
        if (actor->m_chara08->vf162() == -1) {
            actor->m_chara08->vf21(5, 0, 0.0f, 0);
            Common::CharaAnimation* animation = actor->m_chara08->vf104(-1);
            if (animation && !animation->m_current) actor->m_chara08->vf21(23, 0, 0.0f, 0);
        }
        if (Common::CharaAnimation* animation = actor->m_chara08->vf104(-1)) animation->SetFrame(0.0f);
        actor->m_chara08->vf95(AsQuat(Eva::EmVector(0.0f, 0.0f, 0.0f, 1.0f)));
        actor->Animate(0.0f);
        actor->m_chara08->vf51(0, 0.0f);
        if (actor->m_created34) {
            actor->m_chara08->vf21(10, 0, 0.0f, 0);
            actor->m_chara08->vf21(11, 0, 0.0f, 0);
            if (Common::CharaAnimation* animation = actor->m_chara08->vf104(-1)) {
                animation->SetFrame(0.0f);
                animation->Calculate(1.0f / 30.0f);
            }
            actor->Animate(0.0f);
        }
    }
}

// Draws a character through its own sub buffer, blended in by step.
void Actor::StartSubBuffer(int index, int mode, float blend, float step) {
    if (!IsSlot(index)) return;
    Slot* slot = &m_slots18[index];
    StopSubBuffer(index);
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::CharaSubBufferDrawLegacyParam legacy;
        scene->GetCharaSubBufferDrawLegacy(legacy);
        legacy.unk08 = step;
        legacy.blend = blend;
        legacy.mode = mode;
        scene->SetCharaSubBufferDrawLegacy(legacy);
        if (slot && slot->m_chara00 && slot->m_chara00->m_chara08) {
            SetSubBuffer(slot->m_chara00->m_chara08, 1, index);
            Common::CharaSubBufferDrawParam param;
            scene->GetCharaSubBufferDraw(index, param);
            param.unk10.Set(1.0f, 1.0f, 1.0f, 1.0f);
            scene->SetCharaSubBufferDraw(index, param);
        }
    }
    slot->m_kind2c = 1;
}

void Actor::StartBlink(int index, int num, float speed) {
    if (IsBlinking(index) || !IsSlot(index)) return;
    Slot& slot = m_slots18[index];
    slot.m_blink_speed3c = speed;
    slot.m_blink34 = 1;
    slot.m_blink_num38 = num;
    slot.m_blink_time40 = 0.0f;
}

void Actor::StopSubBuffer(int index) {
    if (!IsSlot(index)) return;
    Slot& slot = m_slots18[index];
    if (!slot.m_kind2c) return;
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        if (slot.m_chara00 && slot.m_chara00->m_chara08) slot.m_chara00->m_chara08->vf134();
        Common::CharaSubBufferDrawLegacyParam param;
        scene->SetCharaSubBufferDrawLegacy(param);
    }
    slot.m_kind2c = 0;
}

void Actor::StopBlink(int index) {
    if (IsSlot(index)) m_slots18[index].m_blink34 = 0;
}

void ActorChara::Animate(float delta) {
    if (!m_chara08) return;
    if (m_fade_num88 > 0) {
        float value = 1.0f;
        if (m_fade_time98 > 0.0f && m_fade_frames9c > 0.0f) {
            const float rate = Saturate(1.0f - m_fade_time98 / m_fade_frames9c);
            value = Lerp(m_fade90, m_fade_from8c, rate);
        }
        m_fade_time98 -= delta * 60.0f;
        if (m_fade_time98 < 0.0f) m_fade_time98 = 0.0f;
        for (unsigned int i = 0; i < 10; ++i) m_chara08->vf91(i, value, 3);
        m_fade_now94 = value;
    }
    UpdateEyes(delta);
    UpdateShake(delta);
    if (m_move_time560 >= 0.0f) {
        const float rate = m_move_frames564 > 0.0f ? m_move_time560 / m_move_frames564 : 0.0f;
        Eva::EmVector position;
        position.v = _mm_add_ps(
            _mm_mul_ps(_mm_sub_ps(m_move_from540.v, m_move_to550.v), _mm_set1_ps(rate)), m_move_to550.v);
        m_position50 = position;
        m_move_time560 -= Common::GetRenderFrameRate() * delta;
    }
    if (m_turn_time570 >= 0.0f) {
        const float rate = m_turn_frames574 > 0.0f ? m_turn_time570 / m_turn_frames574 : 0.0f;
        const float to = m_turn_to56c;
        if (m_chara08) {
            const float from = m_turn_from568;
            Eva::EmMatrix rotation;
            m_chara08->vf62(rotation);
            SetRotationY(&rotation, ToRadians(Lerp(from, to, rate)));
            Eva::EmQuat turn;
            Battle::SetRotationFromBasis(reinterpret_cast<Eva::EmVector*>(&turn), &rotation);
            Eva::EmVector angles;
            Battle::GetEulerAngles(&turn, &angles.x, &angles.y, &angles.z);
            m_rotation_x40 = angles.x;
            m_rotation_y44 = angles.y;
            m_rotation_z48 = angles.z;
        }
        m_turn_time570 -= Common::GetRenderFrameRate() * delta;
    }
    const Eva::EmVector base = m_position50;
    Eva::EmVector position;
    position.v = base.v;
    Eva::EmMatrix rotation;
    Battle::SetRotationXYZ(&rotation, m_rotation_x40, m_rotation_y44, m_rotation_z48);
    position.y = base.y;
    m_height520 = 0.0f;
    if (m_created34 && m_unknown524 && m_parent_a0.m_frames30 <= 0.0f) {
        g_141568240->FindEntry(0);
        const float scale = m_chara08->vf97();
        const int low = m_chara08->vf65(0);
        const int high = m_chara08->vf65(4);
        const Eva::Transform& from = m_chara08->vf166()->GetNodeGlobalTransform(low);
        const Eva::Transform& to = m_chara08->vf166()->GetNodeGlobalTransform(high);
        position.y += (to.translate.y - from.translate.y) * (scale - 1.0f);
        m_height520 = position.y - base.y;
    }
    m_chara08->vf60(rotation);
    m_chara08->vf59(position);
    if (delta > 0.0f && m_chara08->vf162() != -1) {
        m_chara08->vf02(delta);
        m_chara08->vf03(delta);
    }
    Common::ApplyGaze(m_chara08, &m_gaze60);
    m_gaze60.Advance(delta);
    UpdateEyeColor(delta);
}

void ActorChara::Pose(float delta) {
    if (m_chara08 && delta > 0.0f && m_chara08->vf162() != -1) m_chara08->vf04(delta, 0);
}

void Actor::UpdateMorph(int index, float delta) {
    if (IsSlot(index)) UpdateMorph(&m_slots18[index], delta);
}

void Actor::RemoveJob(Job::HandlePrefix* job) {
    m_monitor_c20.Lock();
    Remove(job);
    m_monitor_c20.Unlock();
}

void Actor::DrawJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    Slot* slot = static_cast<Slot*>(job->GetTarget());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(28);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    if (slot->m_chara00->m_chara08) slot->m_chara00->m_chara08->vf09(context);
    device->PopPriority();
    RemoveJob(job);
}

void ActorChara::RestoreEyeColors() {
    if (!m_chara08 || m_unknown108.m_unknown20.size() == 0) return;
    m_unknown108.m_name00.clear();
    DynToon::TRUColorCustomizer* customizer = GetEyeCustomizer(m_chara08);
    Eva::EmMaterialContainer* materials = GetEyeMaterials(m_chara08);
    if (!customizer || !materials) return;
    const int num = static_cast<int>(m_unknown108.m_unknown20.size());
    for (int i = 0; i < num; ++i) {
        const Unknown108::Entry& entry = m_unknown108.m_unknown20.at(i);
        customizer->SetColorCustomizeColors(entry.m_block00, entry.m_colors04);
    }
    customizer->SetColorCustomizeEnable(m_unknown108.m_unknown38);
}

static void DrawSubScene2(Eva::EmDrawContext* context, void* user) {  // 0x1403745c0
    const Actor::Slot* slot = static_cast<const Actor::Slot*>(user);
    if (!slot) return;
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        if (!slot->m_chara00) return;
        const int id = slot->m_chara00->m_id00;
        scene->ApplyCharaEdgeParam(context, id, id, id);
    }
    if (slot->m_chara00 && slot->m_chara00->m_chara08) slot->m_chara00->m_chara08->vf14(context);
}
static void DrawSubScene1(Eva::EmDrawContext* context, void* user) {  // 0x140374630
    const Actor::Slot* slot = static_cast<const Actor::Slot*>(user);
    if (!slot) return;
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        if (!slot->m_chara00) return;
        const int id = slot->m_chara00->m_id00;
        scene->ApplyCharaEdgeParam(context, id, id, id);
    }
    if (slot->m_chara00 && slot->m_chara00->m_chara08) slot->m_chara00->m_chara08->vf13(context);
}
static void DrawSubScene7(Eva::EmDrawContext* context, void* user) {  // 0x1403746a0
    const Actor::Slot* slot = static_cast<const Actor::Slot*>(user);
    if (slot && slot->m_chara00 && slot->m_chara00->m_chara08) slot->m_chara00->m_chara08->vf11(context);
}
static void DrawSubScene20(Eva::EmDrawContext* context, void* user) {  // 0x1403746d0
    const Actor::Slot* slot = static_cast<const Actor::Slot*>(user);
    if (slot && slot->m_chara00 && slot->m_chara00->m_chara08) slot->m_chara00->m_chara08->vf16(context);
}
static void DrawSubScene22(Eva::EmDrawContext* context, void* user) {  // 0x140374700
    const Actor::Slot* slot = static_cast<const Actor::Slot*>(user);
    if (slot && slot->m_chara00 && slot->m_chara00->m_chara08) slot->m_chara00->m_chara08->vf18(context);
}
static void DrawSubScene21(Eva::EmDrawContext* context, void* user) {  // 0x140374730
    const Actor::Slot* slot = static_cast<const Actor::Slot*>(user);
    if (slot && slot->m_chara00 && slot->m_chara00->m_chara08) slot->m_chara00->m_chara08->vf17(context);
}

void ActorChara::SaveEyeColors() {
    if (!m_chara08 || m_unknown108.m_unknown20.size() != 0) return;
    std::string& prefix = m_unknown108.m_name00;
    prefix.assign("eye_", 4);
    DynToon::TRUColorCustomizer* customizer = GetEyeCustomizer(m_chara08);
    Eva::EmMaterialContainer* materials = GetEyeMaterials(m_chara08);
    if (!customizer || !materials) return;
    DynToon::DynToonMaterialBlockMapper mapper;
    mapper.Build(materials);
    for (int i = 0; i < materials->GetSize(); ++i) {
        const char* text = materials->GetMaterial(i)->GetMaterialName();
        std::string name;
        name.assign(text, strlen(text));
        if (name.find(prefix) == std::string::npos) continue;
        Unknown108::Entry entry;
        entry.m_block00 = mapper.GetBlockIndex(i);
        customizer->GetColorCustomizeColors(entry.m_colors04, entry.m_block00);
        m_unknown108.m_unknown20.push_back(entry);
    }
    m_unknown108.m_unknown38 = customizer->GetColorCustomizeEnable();
}

void ActorChara::UpdateEyeColor(float delta) {
    if (m_eye_color_f0.m_active00 <= 0) return;
    if (m_eye_color_f0.m_time0c <= 0.0f) m_eye_color_f0.m_active00 = 0;
    float left = 1.0f;
    if (m_eye_color_f0.m_time0c > 0.0f && m_eye_color_f0.m_frames10 > 0.0f) {
        left -= m_eye_color_f0.m_time0c / m_eye_color_f0.m_frames10;
    }
    const float rate = Saturate(left);
    const Eva::EmColor32& from = m_eye_color_f0.m_from04;
    const Eva::EmColor32& to = m_eye_color_f0.m_to08;
    const float red = Lerp(GetRed(to), GetRed(from), rate);
    const float green = Lerp(GetGreen(to), GetGreen(from), rate);
    const float blue = Lerp(GetBlue(to), GetBlue(from), rate);
    const float alpha = Lerp(GetAlpha(to), GetAlpha(from), rate);
    {
        std::string prefix("eye_", 4);
        DynToon::TRUColorCustomizer* customizer = GetEyeCustomizer(m_chara08);
        Eva::EmMaterialContainer* materials = GetEyeMaterials(m_chara08);
        if (customizer && materials) {
            DynToon::DynToonMaterialBlockMapper mapper;
            mapper.Build(materials);
            for (int i = 0; i < materials->GetSize(); ++i) {
                const char* text = materials->GetMaterial(i)->GetMaterialName();
                std::string name;
                name.assign(text, strlen(text));
                if (name.find(prefix) == std::string::npos) continue;
                const unsigned int block = mapper.GetBlockIndex(i);
                DynToon::TRUColorCustomizer::BlockCustomColors colors;
                customizer->GetColorCustomizeColors(colors, block);
                const unsigned int color = PackColor(red, green, blue, alpha);
                colors.colors[0] = 0;
                colors.colors[1] = 0;
                colors.colors[2] = 0;
                colors.colors[3] = color;
                colors.enable = 1;
                customizer->SetColorCustomizeEnable(1);
                customizer->SetColorCustomizeColors(block, colors);
            }
        }
    }
    m_eye_color_f0.m_time0c -= delta * 60.0f;
    if (m_eye_color_f0.m_time0c < 0.0f) m_eye_color_f0.m_time0c = 0.0f;
}

void Actor::Draw2Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* slot = job->GetTarget();
    if (Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(2), DrawSubScene2, slot);
    }
    RemoveJob(job);
}

void Actor::Draw1Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* slot = job->GetTarget();
    if (Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(1), DrawSubScene1, slot);
    }
    RemoveJob(job);
}

void Actor::Draw7Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* slot = job->GetTarget();
    if (Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(7), DrawSubScene7, slot);
    }
    RemoveJob(job);
}

void Actor::Draw20Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* slot = job->GetTarget();
    if (Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(20), DrawSubScene20, slot);
    }
    RemoveJob(job);
}

void Actor::Draw22Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* slot = job->GetTarget();
    if (Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(22), DrawSubScene22, slot);
    }
    RemoveJob(job);
}

void Actor::Draw21Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* slot = job->GetTarget();
    if (Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr()) {
        pass->CallRenderPassSubSceneProcedure(context, SubScene(21), DrawSubScene21, slot);
    }
    RemoveJob(job);
}

void Actor::MoveJob(Job::HandlePrefix* job) {
    Slot* slot = static_cast<Slot*>(job->GetTarget());
    if (slot->m_chara00) slot->m_chara00->Move(slot->m_delta58);
    RemoveJob(job);
}

void ActorChara::UpdateShake(float delta) {
    if (!m_chara08) return;
    for (int i = 0; i < 10; ++i) {
        Unknown200& shake = m_unknown200[i];
        if (!shake.m_active00) continue;
        shake.m_time40 -= delta;
        if (shake.m_time40 > 0.0f) continue;
        float value = shake.m_value30;
        Eva::EmVector offset;
        offset.x = shake.m_base10.x;
        offset.y = shake.m_base10.y;
        offset.z = shake.m_base10.z;
        offset.w = 0.0f;
        if (!IsEqual(shake.m_random20, Eva::EmMathConst::vZero)) {
            Eva::EmRandom* random = &m_random578;
            offset.x += random->GetFlt() * shake.m_random20.x;
            offset.y += random->GetFlt() * shake.m_random20.y;
            offset.z += random->GetFlt() * shake.m_random20.z;
        }
        if (shake.m_random34 > 0.0f) {
            Eva::EmRandom* random = &m_random578;
            value += random->GetFlt() * shake.m_random34;
        }
        m_chara08->vf50(&offset, value, 1 << i);
        if (IsEqual(shake.m_base10, Eva::EmMathConst::vZero) && IsEqual(shake.m_random20, Eva::EmMathConst::vZero) &&
            shake.m_value30 == 0.0f && shake.m_random34 == 0.0f && shake.m_interval38 == 0.0f &&
            shake.m_random3c == 0.0f) {
            shake.m_active00 = 0;
        } else {
            shake.m_time40 = shake.m_interval38;
            if (shake.m_random3c > 0.0f) {
                Eva::EmRandom* random = &m_random578;
                shake.m_time40 += random->GetFlt() * shake.m_random3c;
            }
        }
    }
}

void Actor::AnimateJob(Job::HandlePrefix* job) {
    Slot* slot = static_cast<Slot*>(job->GetTarget());
    const float delta = slot->m_delta58;
    UpdateBlink(slot, delta);
    UpdateMorph(slot, delta);
    if (slot->m_chara00) slot->m_chara00->Animate(delta);
    RemoveJob(job);
}

void Actor::PoseJob(Job::HandlePrefix* job) {
    Slot* slot = static_cast<Slot*>(job->GetTarget());
    ActorChara* actor = slot->m_chara00;
    if (actor && actor->m_chara08) {
        const float delta = slot->m_delta58;
        if (delta > 0.0f && actor->m_chara08->vf162() != -1) actor->m_chara08->vf04(delta, 0);
    }
    RemoveJob(job);
}

void ActorChara::UpdateEyes(float delta) {
    if (!m_chara08 || m_eye_state1f4 <= 0) return;
    m_unknown190.m_frames58 -= Common::GetRenderFrameRate() * delta;
    if (m_unknown190.m_frames58 <= 0.0f) {
        m_unknown190.m_frames58 = 0.0f;
        if (m_eye_state1f4 == 1 || m_eye_state1f4 == 2) m_eye_state1f4 = 3;
    }
    switch (m_eye_state1f4) {
    case 1: {
        const int current = m_unknown190.m_current24;
        Common::CharaAnimation::PlayParameter play;
        const Unknown190::Motion* motion = &m_unknown190.m_motions00[current];
        play.blend_rate = motion->m_blend08;
        play.id = motion->m_id00;
        m_chara08->vf20(10, play, 0);
        m_chara08->vf01(0.0f, 0);
        m_chara08->vf51(0, 0.0f);
        m_chara08->vf04(0.0f, 0);
        m_eye_time1f0 = static_cast<float>(m_unknown190.m_motions00[current].m_frames04);
        m_eye_state1f4 = 2;
        break;
    }
    case 2:
        m_eye_time1f0 -= Common::GetRenderFrameRate() * delta;
        if (m_eye_time1f0 <= 0.0f) {
            m_eye_time1f0 = 0.0f;
            const size_t num = m_unknown190.m_name28.size();
            if (num == 0) {
                ++m_unknown190.m_current24;
                if (static_cast<unsigned int>(m_unknown190.m_current24) >= 3) m_unknown190.m_current24 = 0;
            } else {
                int position = m_unknown190.m_position48 + 1;
                m_unknown190.m_position48 = position;
                if (static_cast<size_t>(position) >= num) position = m_unknown190.m_position48 = 0;
                switch (m_unknown190.m_name28.at(position)) {
                case 'A': m_unknown190.m_current24 = 0; break;
                case 'B': m_unknown190.m_current24 = 1; break;
                case 'C': m_unknown190.m_current24 = 2; break;
                }
            }
            m_eye_state1f4 = 1;
        }
        break;
    case 3:
        m_unknown190.m_delay4c -= Common::GetRenderFrameRate() * delta;
        if (m_unknown190.m_delay4c <= 0.0f) {
            m_unknown190.m_delay4c = 0.0f;
            m_eye_state1f4 = 4;
        }
        break;
    case 4: {
        Common::CharaAnimation::PlayParameter play;
        play.id = m_unknown190.m_id50;
        play.blend_rate = m_unknown190.m_blend54;
        m_chara08->vf20(10, play, 0);
        m_chara08->vf01(0.0f, 0);
        m_chara08->vf51(0, 0.0f);
        m_chara08->vf04(0.0f, 0);
        m_eye_state1f4 = 0;
        break;
    }
    }
}

void Actor::UpdateMorph(Slot* slot, float delta) {
    Morph* morph = slot->m_morph48;
    if (!morph || !slot->m_chara00) return;
    Common::IChara* chara = slot->m_chara00->m_chara08;
    if (morph->m_time14 > morph->m_frames10) {
        if (morph->m_end0c >= 1.0f) {
            chara->vf39(morph->m_to04);
            chara->vf42(0.0f);
        } else {
            chara->vf39(morph->m_from00);
            chara->vf41(morph->m_to04);
            chara->vf42(morph->m_end0c);
        }
        if (slot->m_morph48) {
            delete slot->m_morph48;
            slot->m_morph48 = nullptr;
        }
    } else {
        const float rate = morph->m_frames10 == 0.0f ? 1.0f : morph->m_time14 / morph->m_frames10;
        const float value = (morph->m_end0c - morph->m_start08) * rate + morph->m_start08;
        chara->vf39(morph->m_from00);
        chara->vf41(morph->m_to04);
        chara->vf42(value);
        if (delta > 0.0f) morph->m_time14 += delta * 60.0f;
    }
}

void Actor::UpdateSubBuffer(float delta) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (!scene) return;
    Common::CharaSubBufferDrawLegacyParam param;
    scene->GetCharaSubBufferDrawLegacy(param);
    const float frames = Common::GetRenderFrameRate() * delta;
    const float blend = param.unk08 * frames + param.blend;
    if (blend < 0.0f) {
        param.blend = 0.0f;
    } else {
        param.blend = blend < 1.0f ? blend : 1.0f;
    }
    scene->SetCharaSubBufferDrawLegacy(param);
}

// Closes and opens the eyes by the motion of the face with "_BLINK" in its name.
void Actor::UpdateBlink(Slot* slot, float delta) {
    if (!slot->m_chara00) return;
    Common::IChara* chara = slot->m_chara00->m_chara08;
    if (!chara) return;
    switch (slot->m_blink34) {
    case 1: {
        int id = -1;
        Common::CharaAnimation* animation = chara->vf104(10);
        Eva::AnimationSequencer* sequencer = animation ? animation->m_current : nullptr;
        if (sequencer) {
            for (unsigned int i = 0; i < sequencer->GetAnimationNum(); ++i) {
                const char* text = sequencer->GetAnimationName(i);
                std::string name;
                name.assign(text, strlen(text));
                if (name.find("_BLINK") != std::string::npos) {
                    id = i;
                    break;
                }
            }
        }
        Common::CharaAnimation::PlayParameter play;
        play.id = id;
        play.blend_rate = slot->m_blink_speed3c;
        chara->vf20(10, play, 0);
        slot->m_blink34 = 2;
        slot->m_blink_time40 = 0.0f;
        break;
    }
    case 2:
        slot->m_blink_time40 += slot->m_blink_speed3c * delta * 60.0f;
        if (slot->m_blink_time40 > 1.0f) {
            slot->m_blink_time40 = 1.0f;
            if (--slot->m_blink_num38 < 0) {
                Common::CharaAnimation::PlayParameter play;
                play.blend_rate = slot->m_blink_speed3c;
                chara->vf20(10, play, 0);
                slot->m_blink34 = 3;
                slot->m_blink_num38 = 0;
                slot->m_blink_time40 = 0.0f;
            }
        }
        break;
    case 3:
        slot->m_blink_time40 += delta * slot->m_blink_speed3c * 60.0f;
        if (slot->m_blink_time40 > 1.0f) {
            slot->m_blink_time40 = 1.0f;
            slot->m_blink34 = 0;
        }
        break;
    }
}

} } }  // namespace XG::Game::Demo
