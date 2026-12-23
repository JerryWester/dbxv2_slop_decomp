#include "Game/Battle/CameraMotion.h"
#include "Game/Battle/CameraInternal.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/Scene.h"
#include "MassPtcl/MassiveParticlesInterface.h"
#include "Eva/CameraAnimator.h"

void sub_1402d10f0(EventCameraRequestOwner* owner, int a, int b, int c);  // sets the fog (GUESS)
int sub_140290000(const char* code);                                      // character code to id

namespace XG { namespace Game { namespace Common {
float GetRenderFrameRate();  // 0x1402a7150
}}}

namespace XG { namespace Game { namespace Battle {

// Partial views of other classes; names are GUESSES.
struct CameraMotionHook {
    virtual void Update(float dt, unsigned __int64 pad);
    virtual void v01();
    virtual void v02();
    virtual ~CameraMotionHook();
};
struct CameraHitParam {
    unsigned char unk00[8];
    int m_flags08;
    unsigned char unk0c[2];
    unsigned char m_value0e;
};
struct CameraDemo {
    unsigned char unk00[0x28];
    float m_frame28;
    unsigned char unk2c[8];
    int m_state34;
};
// One player of the battle, 0x1f0 bytes.
struct CameraPlayer {
    unsigned char unk000[0x15c];
    int m_skills15c[9];
    unsigned char unk180[0x1f0 - 0x180];

    int GetSkill(int slot) const {
        if (slot >= 0 && static_cast<unsigned int>(slot) < 9) return m_skills15c[slot];
        return 0;
    }
    // By the index of the owner (GUESS).
    const int* GetSkillsOf(int slot) const {
        return reinterpret_cast<const int(*)[14]>(reinterpret_cast<const unsigned char*>(this) + 0x248)[slot];
    }
};
struct CameraBattle {
    int IsDemo();  // 0x140155e40 (GUESS: name)

    CameraPlayer m_players0[29];
    unsigned char unk3830[0x4a80 - 0x3830];
    CameraDemo* m_demo4a80;
};
static inline CameraBattle* GetBattle() { return reinterpret_cast<CameraBattle*>(g_1415681c0); }

int sub_1400b94e0(CameraMobManager* manager);
int sub_1400b94f0(CameraMobManager* manager, unsigned int flags);
void sub_1400b8d30(CameraMobManager* manager, unsigned int flags);
void sub_1400b97f0(CameraMobManager* manager, int player, int value);
void sub_140096150(const Mob* mob, Eva::EmMatrix* out);  // world matrix of the mob
int sub_140120520(Mob* mob);
extern int g_bacSlotBaseIds_14157f988[15];

static inline float FixedToFloat(int fixed) {
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}
static inline Eva::EmVector Scale(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_mul_ps(r.v, b.v);
    return r;
}
static inline Eva::EmVector Turned(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]),
                                _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}
static inline Eva::EmVector TurnedY(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]),
                                _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}
static inline Eva::EmQuat QuatFromAxis(const Eva::EmVector& axis, float angle) {
    const float s = sinf(angle * 0.5f);
    Eva::EmQuat q;
    q.v = _mm_setr_ps(axis.x * s, axis.y * s, axis.z * s, cosf(angle * 0.5f));
    return q;
}

inline CameraMobBody* CameraMotion::GetBody() const {
    if (m_body3c8) return m_body3c8;
    if (m_subject3c0) return View(m_subject3c0)->m_body4d8;
    return nullptr;
}

static inline MobAction* GetMobAction(Mob* mob) {
    return reinterpret_cast<MobAction*>(reinterpret_cast<unsigned char*>(mob) + 0x11d0);
}
inline MobAction* CameraMotion::GetAction() const {
    if (m_action3f0) return m_action3f0;
    if (m_subject3c0) return GetMobAction(m_subject3c0);
    return nullptr;
}

CameraMotion::CameraMotion()
    : m_hook3d8(nullptr), m_skill3e8(0), m_action3f0(nullptr), m_endAtLast3f8(0),
      m_matrix400(Eva::EmMathConst::mIdentity), m_hasMatrix440(0), m_center450(Eva::EmMathConst::vW),
      m_hasCenter460(0) {
    CameraMotion::vf01();
}

CameraMotion::~CameraMotion() {
    if (m_hook3d8) {
        delete m_hook3d8;
        m_hook3d8 = nullptr;
    }
}

void CameraMotion::Start(Eva::AnimationSequencer* animation, Mob* subject, int bone, float frameOffset,
                         float endFrame, CameraMobBody* body, MobAction* action) {
    m_animation3a0 = animation;
    m_subject3c0 = subject;
    m_action3f0 = action;
    if (!action && subject) action = GetMobAction(subject);
    m_actionId3d0 = action->m_actionIdB8;
    m_body3c8 = body;
    m_frameOffset3b0 = frameOffset;
    m_endFrame3b4 = endFrame;
    m_bone3d4 = bone;
    if (animation) {
        vf19();
        vf64();
        m_animation3a0->SetId(0);
        m_startFrame3ac = 0.0f;
        m_flags3b8 = 0;
    }
    if (subject) {
        Eva::EmMatrix world;
        sub_140096150(subject, &world);
        const Eva::EmVector up = TurnedY(Eva::EmMathConst::vY, world);
        m_camera008->SetUpVector(up);
        const int slot = action->GetActiveSkillSlot();
        const CameraPlayer* player = &GetBattle()->m_players0[(unsigned int)View(m_subject3c0)->m_index44];
        m_skill3e8 = player->GetSkill(slot);
        const int owner = GetBody()->GetSkillOwner();
        if (owner >= 0 && View(m_subject3c0)->m_index44 != owner) {
            m_skill3e8 = player->GetSkillsOf(GetBody()->GetSkillSlot() - 4)[owner];
        }
    }
}

int CameraMotion::vf25() { return m_animation3a0 != nullptr; }

void CameraMotion::vf01() {
    CameraBase::vf01();
    m_positionRate040 = 1.0f;
    m_interestRate044 = 1.0f;
    m_animation3a0 = nullptr;
    m_word3a8 = 0;
    m_startFrame3ac = 0.0f;
    m_frameOffset3b0 = 0.0f;
    m_endFrame3b4 = 1.0f;
    m_flags3b8 = 0;
    m_subject3c0 = nullptr;
    m_body3c8 = nullptr;
    m_actionId3d0 = -1;
    m_bone3d4 = 0;
    m_forceUnderGround3e0 = 0;
    m_wallDistance3e4 = 3.0f;
    m_endAtLast3f8 = 0;
    m_matrix400 = Eva::EmMathConst::mIdentity;
    m_hasMatrix440 = 0;
    m_center450 = Eva::EmMathConst::vW;
    m_hasCenter460 = 0;
    m_hasHitParam464 = 0;
    m_hitParam468 = 0;
    if (m_hook3d8) {
        delete m_hook3d8;
        m_hook3d8 = nullptr;
    }
}

void CameraMotion::SetCenter(const Eva::EmVector* center) {
    if (center) {
        m_hasCenter460 = 1;
        m_center450 = *center;
    } else {
        m_hasCenter460 = 0;
        m_center450 = Eva::EmMathConst::vW;
    }
}

void CameraMotion::SetHitParam(const CameraHitParam* param) {
    m_hasHitParam464 = 0;
    m_hitParam468 = 0;
    if (param && (param->m_flags08 & 0x80)) {
        m_hasHitParam464 = 1;
        m_hitParam468 = param->m_value0e;
    }
}

void CameraMotion::vf26(int) { m_forceUnderGround3e0 = 1; }

void CameraMotion::SetSubject(Mob* mob) { m_subject3c0 = mob; }

void CameraMotion::vf65() {
    if (sub_1400b94f0(g_14157f168, 0x40000)) {
        m_word364 = 1;
        m_vector370 = m_camera008->GetPosition();
        m_vector380 = m_camera008->GetInterest();
        m_vector390 = m_camera008->GetUpVector();
    }
}

void CameraMotion::SetMatrix(const Eva::EmMatrix* matrix) {
    if (matrix) {
        m_hasMatrix440 = 1;
        m_matrix400 = *matrix;
    } else {
        m_hasMatrix440 = 0;
        m_matrix400 = Eva::EmMathConst::mIdentity;
    }
}

void CameraMotion::Change(int animation, float frame, int flags) {
    if (!m_animation3a0) return;
    vf19();
    vf64();
    if (animation < 0) {
        m_animation3a0 = nullptr;
        m_startFrame3ac = 0.0f;
        m_flags3b8 = 0;
    } else {
        m_animation3a0->SetId(animation);
        m_startFrame3ac = frame;
        m_flags3b8 = flags;
    }
}

void CameraMotion::vf02(float dt, unsigned __int64 pad, void* view) {
    if (!m_subject3c0) return;
    MobAction* action = GetMobAction(m_subject3c0);
    if (m_action3f0) action = m_action3f0;
    CameraDemo* demo = GetBattle() ? GetBattle()->m_demo4a80 : nullptr;
    CameraMobManager* manager = g_14157f168;
    int inDemo = 0;
    if (sub_1400b94f0(manager, 0x2000)) {
        inDemo = 1;
    } else if (m_actionId3d0 != action->m_actionIdB8) {
        vf65();
        m_animation3a0 = nullptr;
        return;
    }
    if (m_animation3a0) {
        float frame = m_startFrame3ac;
        float time = FixedToFloat(action->m_frameD0);
        if (inDemo) {
            if (demo) time = demo->m_frame28;
            if (time > m_endFrame3b4) {
                vf65();
                m_animation3a0 = nullptr;
                sub_1400b8d30(manager, 0x2000);
                return;
            }
        } else if (time > m_endFrame3b4) {
            vf65();
            m_animation3a0 = nullptr;
            return;
        }
        time *= Common::GetRenderFrameRate() * (1.0f / 30.0f);
        time -= m_frameOffset3b0;
        frame += time;
        const float last = m_animation3a0->GetFrameNum() - 1.0f;
        if (frame >= last) {
            if (m_endAtLast3f8) return;
            frame = last;
        }
        m_animation3a0->SetFrame(frame);
        m_animation3a0->Calculate();
        Eva::CameraAnimator animator(m_animation3a0);
        animator.Visit(m_camera008);
        Eva::EmVector position = m_camera008->GetPosition();
        Eva::EmVector interest = m_camera008->GetInterest();
        Eva::EmVector up = Eva::EmMathConst::vY;
        CameraMobBody* body;
        if (m_subject3c0 && (body = GetBody()) != nullptr) {
            if (!(m_flags3b8 & FLAG_MOVE_ONLY) && !m_skill3e8 && !m_hasCenter460) {
                Eva::EmVector scale = Eva::EmMathConst::vW;
                float height = body->GetHeight();
                const int slot = action->GetCurrentBacSlotIndex();
                float interestRate = 1.0f;
                body->GetBoneScale(&scale, m_bone3d4);
                int adjust = 1;
                if (View(m_subject3c0)->m_charaId0bc == sub_140290000("BUL") ||
                    View(m_subject3c0)->m_charaId0bc == sub_140290000("BUZ") ||
                    View(m_subject3c0)->m_charaId0bc == sub_140290000("MAM")) {
                    if (View(m_subject3c0)->m_charaId0bc == sub_140290000("BUL")) {
                        const float cameraScale = body->GetCameraScale();
                        float rate = 0.5f;
                        const int size = body->GetBodySize();
                        if (size == 0) {
                            rate = 0.403f;
                            if (slot == 3) rate = 0.7f;
                            if (action->m_actionIdB8 == g_bacSlotBaseIds_14157f988[0] + 0x1d6) rate = 0.7f;
                        } else if (size == 2) {
                            rate = 0.53f;
                        }
                        height = (cameraScale + height) * rate;
                    } else {
                        const float cameraScale = body->GetCameraScale();
                        switch (body->GetBodySize()) {
                        case 0: {
                            float rate = 0.403f;
                            if (slot == 3) rate = 0.7f;
                            if (action->m_actionIdB8 == g_bacSlotBaseIds_14157f988[0] + 0x1d6) rate = 0.7f;
                            height = (cameraScale + height) * rate;
                            break;
                        }
                        case 2: {
                            float rate = 0.403f;
                            if (IsMasterChara(View(m_subject3c0)->m_charaId0bc)) {
                                const int id = action->m_actionIdB8;
                                if (id == 0x72bb || id == 0x72bc) {
                                    scale.x = 1.0f;
                                    scale.z = 1.0f;
                                    rate = 0.678f;
                                    interestRate = 0.97f;
                                    if (scale.y > 0.5f) {
                                        scale.y *= 0.78f;
                                    } else {
                                        scale.y *= 0.88f;
                                    }
                                }
                                if (id == 0x72b9 || id == 0x72ba || id == 0x72d2) rate = 0.6f;
                            }
                            height = (cameraScale + height) * rate;
                            break;
                        }
                        case 5:
                        case 6:
                        case 7:
                        case 8: {
                            const float width = 1.0f - height + 1.0f;
                            height = 1.0f;
                            scale.x = width;
                            scale.z = width;
                            break;
                        }
                        }
                    }
                } else if (IsMasterChara(View(m_subject3c0)->m_charaId0bc)) {
                    if (!body->IsPartScaled(-1)) {
                        const float width = 1.0f - height + 1.0f;
                        height = 1.0f;
                        scale.x = width;
                        scale.z = width;
                    }
                } else if (body->IsPartScaled(-1)) {
                    if (View(m_subject3c0)->m_charaId0bc == sub_140290000("GRD") && body->GetBodySize() == 0) {
                        height = (body->GetCameraScale() + height) * 0.43f;
                    }
                    if ((View(m_subject3c0)->m_charaId0bc == sub_140290000("BRL") ||
                         View(m_subject3c0)->m_charaId0bc == sub_140290000("TM1")) &&
                        body->GetBodySize() == 0) {
                        height = (body->GetCameraScale() + height) * 0.45f;
                    }
                } else {
                    adjust = 0;
                }
                if (adjust) {
                    Eva::EmVector base = Eva::EmMathConst::vW;
                    Eva::Skeleton* skeleton = body->GetSkeleton();
                    if (skeleton) {
                        const int bone = body->GetPartBone(0x17);
                        base = Scale(skeleton->GetNodeGlobalTransform(bone > 0 ? bone : 0).translate, scale);
                    }
                    position = Scale(position, scale);
                    position.y = (position.y - base.y) * height + base.y - body->GetBaseHeight();
                    interest = Scale(interest, scale);
                    interest.y = (interest.y - base.y) * height + base.y - body->GetBaseHeight();
                    interest.y *= interestRate;
                    if (height > 1.0f) {
                        Eva::EmVector way = Sub(m_camera008->GetPosition(), m_camera008->GetInterest());
                        Normalize(&way);
                        const Eva::EmVector toBase = Sub(m_camera008->GetPosition(), base);
                        const float distance = sqrtf(toBase.y * toBase.y + toBase.x * toBase.x + toBase.z * toBase.z);
                        way = Mul(distance * (height - 1.0f), way);
                        position = Add(position, way);
                        interest = Add(interest, way);
                    }
                }
            }
            Eva::EmMatrix world;
            if (m_body3c8) {
                Eva::EmQuat rotation = Eva::EmMathConst::qIdentity;
                m_body3c8->GetBoneRotation(&rotation, m_bone3d4);
                MatrixFromQuat(&world, &rotation);
            } else {
                sub_140096150(m_subject3c0, &world);
            }
            Eva::EmMatrix matrix;
            if (m_hasMatrix440) {
                matrix = m_matrix400;
            } else {
                matrix = world;
            }
            position = TurnedY(position, matrix);
            interest = TurnedY(interest, matrix);
            up = TurnedY(up, matrix);
            if (m_flags3b8 & FLAG_TURN_BACK) {
                const Eva::EmQuat rotation = QuatFromAxis(m_subject3c0->GetUp(), 3.1415927f);
                Eva::EmMatrix turn = Eva::EmMathConst::mIdentity;
                MatrixFromQuat(&turn, &rotation);
                position = TurnedY(position, turn);
                interest = TurnedY(interest, turn);
                up = Turned(up, turn);
            }
            Eva::EmVector center = Eva::EmMathConst::vZero;
            body->GetBonePosition(&center, m_bone3d4);
            if (m_hasCenter460) center = m_center450;
            if (!m_body3c8 && Abs(View(m_subject3c0)->m_pitch1cb8) > 0.001f) {
                Eva::EmVector bone;
                Eva::EmVector middle;
                body->GetBonePosition(&bone, m_bone3d4);
                body->GetBonePosition(&middle, 4);
                center = Sub(bone, middle);
                Eva::EmMatrix turn;
                const Eva::EmVector axis = TransformNormal(Eva::EmMathConst::vX, matrix);
                RotationAxis(&turn, &axis, View(m_subject3c0)->m_pitch1cb8);
                center = Add(TurnedY(center, turn), middle);
            }
            if ((m_flags3b8 & FLAG_MOVE_ONLY) &&
                (IsMasterChara(View(m_subject3c0)->m_charaId0bc) ||
                 View(m_subject3c0)->m_charaId0bc == sub_140290000("BUZ"))) {
                if (!body->IsScaled()) {
                    center = Sub(center, *body->GetFlatOffset());
                } else {
                    Eva::EmVector scale = Eva::EmMathConst::vW;
                    body->GetBoneScale(&scale, m_bone3d4);
                    scale.x = 1.0f;
                    scale.z = 1.0f;
                    if (scale.y > 1.0f) {
                        scale.y = 1.0f - scale.y;
                    } else {
                        scale.y *= 0.5f;
                    }
                    if (body->IsScaled()) center = Scale(center, scale);
                }
            }
            position = Add(position, center);
            interest = Add(interest, center);
        }
        position.w = 1.0f;
        interest.w = 1.0f;
        m_camera008->SetPosition(position);
        m_camera008->SetInterest(interest);
        m_camera008->SetUpVector(up);
        if (m_hook3d8) m_hook3d8->Update(dt, pad);
        StopAtStage();
        if (sub_140120520(m_subject3c0)) vf36(dt);
        if (UpdateTracks(dt)) {
            vf65();
            m_animation3a0 = nullptr;
        }
        UpdateUnderGround(m_forceUnderGround3e0);
        if (view && !inDemo) ApplyCameraView(view, m_camera008);
    }
    CopyCamera(m_prevCamera010, m_camera008);
    HideNearMobs();
}

int CameraMotion::IsNearSubject(const Eva::EmVector* position) {
    // By the size of the body.
    static const float s_heights[8] = {0.4f, 0.5f, 0.8f, 0.9f, 1.2f};
    static const float s_radii[8] = {0.3f, 0.3f, 0.4f, 0.4f, 0.7f};
    CameraMobBody* body = GetBody();
    if (!body) return 0;
    const int size = m_subject3c0->Func0C8360();
    const float height = s_heights[size];
    const float radius = s_radii[size];
    if (height < 0.00001f || radius < 0.00001f) return 0;
    const Eva::EmVector point = *position;
    Eva::EmVector center = Eva::EmMathConst::vZero;
    Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
    body->GetBonePosition(&center, 2);
    body->GetBoneMatrix(&matrix, 2);
    Eva::EmVector up = TransformNormal(Eva::EmMathConst::vY, matrix);
    NormalizeParts(&up);
    const Eva::EmVector top = Add(center, Mul(height, up));
    const Eva::EmVector way = Sub(point, center);
    const Eva::EmVector axis = Sub(top, center);
    const float along = Dot(way, axis);
    if (along < 0.0f) return 0;
    if (along > radius * radius) return 0;
    if (LengthSquared(way) - along * along > radius) return 0;
    return 1;
}

void CameraMotion::StopAtStage() {
    CameraBattleSystem* battle = g_1415681c0;
    if (battle && (reinterpret_cast<CameraBattle*>(battle)->IsDemo() || !(battle->m_flags24 & 0x8000))) return;
    MobAction* action = m_action3f0;
    if (!action && m_subject3c0) action = GetMobAction(m_subject3c0);
    const float frame = FixedToFloat(action->m_frameD0);
    if (m_subject3c0->Func0C8770() == 0x1874 && frame < 195.0f) return;
    const Eva::EmVector before = m_camera008->GetPosition();
    Eva::EmVector position = before;
    Eva::EmVector center;
    GetBody()->GetBonePosition(&center, 3);
    const int canEnd = sub_1400b94e0(g_14157f168);
    if (!(View(m_subject3c0)->m_flags54 & 0x30)) {
        const float ground = m_subject3c0->GetGroundHeight();
        if (center.y - ground <= GetWallDistance(0)) center.y = GetWallDistance(0) + ground + 0.01f;
    }
    StopAtWall(&center, &position, GetWallDistance(0));
    const int moved = !IsNear(position, before, 1.1920929e-07f);
    const float distance = Length(Sub(center, position));
    if (canEnd) {
        if (!moved) return;
        int end = 0;
        if (Length(Sub(before, position)) > m_wallDistance3e4) end = 1;
        if (m_subject3c0 && IsNearSubject(&position)) end = 1;
        if (distance / m_subject3c0->GetBcs()->m_value40 < 1.5f || end) {
            m_animation3a0 = nullptr;
            if (m_hasHitParam464) sub_1400b97f0(g_14157f168, View(m_subject3c0)->m_index44, m_hitParam468);
            return;
        }
    }
    if (moved) {
        const Eva::EmVector interest = m_camera008->GetInterest();
        Eva::EmVector way = Sub(center, position);
        NormalizeParts(&way);
        const Eva::EmVector newInterest = Add(interest, Mul(0.2f, way));
        position = Add(Mul(0.2f, way), position);
        m_camera008->SetInterest(newInterest);
        m_camera008->SetPosition(position);
    }
}

void CameraMotion::UpdateUnderGround(int force) {
    if (!m_subject3c0) return;
    EventCameraRequestOwner* owner = g_14157f5b8;
    const Eva::EmVector position = m_camera008->GetPosition();
    m_camera008->GetInterest();
    int under;
    if (GetBattle() && GetBattle()->IsDemo()) {
        CameraRayHit hit;
        Eva::EmVector stop = Eva::EmMathConst::vZero;
        const Eva::EmVector from = position;
        Eva::EmVector to;
        to = position;
        to.y = -200.0f;
        if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit)) GetHitSurface(&hit);
        to.y = 200.0f;
        under = 0;
        if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit) && GetHitSurface(&hit) == 6) under = 1;
    } else {
        const float ground = m_subject3c0->IsOverFloor() ? m_subject3c0->GetFloorHeight() : -9999.0f;
        const float height = position.y;
        under = ground > height;
        if (height > ground && height < ground + 0.05f) {
            under = 0;
        } else if (height < ground && height > ground - 0.05f) {
            under = 1;
        }
    }
    if (force || m_word2f8 != under) {
        if (under) {
            sub_1402d10f0(owner, 1, 0xfffdffff, 0);
        } else {
            sub_1402d10f0(owner, 0, -1, 0);
        }
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        param.force_scene_min_y = under ^ 1;
        scene->SetShadowParam(param);
    }
    if (under) {
        MassPtcl::MassiveParticlesInterface* particles = MassPtcl::MassiveParticlesInterface::GetInstancePtr();
        if (particles) particles->RequestSkipRender();
    }
    m_word2f8 = under;
}
}}}
