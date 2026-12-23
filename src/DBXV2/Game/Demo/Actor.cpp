// The game marks its operator new noexcept here, as in Demo/Stage.
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/Heap.h"
#include <string.h>
#include <string>
#include "Game/Demo/Actor.h"
#include "Eva/Animation.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Job/Functor.h"
#include "render_pass_x64/Game/Common/GameRenderPass.h"
#include "render_pass_x64/Game/Common/Scene.h"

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
namespace Battle { void SetRotationXYZ(Eva::EmMatrix* matrix, float x, float y, float z); }
namespace Demo {
void sub_1402a1fe0(Common::IChara* chara, ActorChara::Aura* aura);

namespace {
inline Job::QueuePrefix* GetSection(int section) {
    return reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(section));
}
inline float GetStep(float speed, float delta) {
    const float frames = Common::GetRenderFrameRate() * delta;
    return speed * frames;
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
    : m_id00(-1), m_chara08(nullptr), m_unknown10(nullptr), m_unknown18(nullptr), m_unknown20(0), m_code24(0),
      m_unknown28(nullptr), m_unknown30(-1), m_unknown34(0.0f), m_unknown38(0.0f), m_unknown3c(0.0f),
      m_rotation_x40(0.0f), m_rotation_y44(0.0f), m_rotation_z48(0.0f),
      m_position50(Eva::EmMathConst::vW), m_fade_num88(0), m_unknown8c(0), m_fade90(0.0f), m_unknown94(0),
      m_unknown98(0), m_unknown9c(0), m_unknown_f0(nullptr), m_unknown_f8(nullptr), m_unknown100(0),
      m_unknown1f0(nullptr), m_unknown520(0), m_unknown524(0), m_unknown528(0), m_has_suffix52c(0),
      m_has_suffix530(0), m_unknown540(Eva::EmMathConst::vW), m_unknown550(Eva::EmMathConst::vW),
      m_unknown560(-1.0f), m_unknown564(-1.0f), m_unknown568(nullptr), m_unknown570(-1.0f), m_unknown574(-1.0f) {}

Actor::~Actor() { Release(); }

// Brings the motions to their last frame, for a scene that is skipped.
void Actor::SkipMotions() {
    for (int i = 0; i < kSlots; ++i) {
        Slot& slot = m_slots18[i];
        if (!slot.m_chara00) continue;
        if (Common::IChara* chara = slot.m_chara00->m_chara08) {
            Common::CharaAnimation* animation = chara->vf104(-1);
            Eva::AnimationSequencer* sequencer = animation ? animation->m_current : nullptr;
            if (sequencer) {
                animation->SetFrame(sequencer->GetFrameNum());
                animation->Calculate(1.0f / 30.0f);
            }
        }
        slot.m_chara00->sub_1403739e0(1.0f / 30.0f);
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
        actor->m_unknown8c = 0;
        actor->m_fade90 = 0.0f;
        actor->m_unknown94 = 0;
        actor->m_unknown98 = 0;
        actor->m_unknown9c = 0;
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
            sub_1402a1fe0(m_chara08, &m_aura60);
            m_aura60.Advance(0.0f);
            sub_140374a50(0.0f);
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

void Actor::AnimateJob(Job::HandlePrefix* job) {
    Slot* slot = static_cast<Slot*>(job->GetTarget());
    const float delta = slot->m_delta58;
    UpdateBlink(slot, delta);
    UpdateMorph(slot, delta);
    if (slot->m_chara00) slot->m_chara00->sub_1403739e0(delta);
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
                std::string name(sequencer->GetAnimationName(i));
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
