#pragma once
#include "Game/Battle/CameraBase.h"
#include "Eva/Animation.h"
#include <stddef.h>

namespace XG { namespace Game { namespace Battle {
class MobAction;
struct CameraMobBody;
struct CameraMotionHook;
struct CameraHitParam;

// Plays the recorded camera of a move, relative to the mob that does it.
// vfNN names give the vtable slot. Names of the other members are GUESSES.
class CameraMotion : public CameraBase {
public:
    CameraMotion();
    virtual ~CameraMotion();
    virtual void vf01() override;
    virtual void vf02(float dt, unsigned __int64 pad, void* view) override;
    virtual int vf25() override;               // 0x1400b4120
    virtual void vf26(int value) override;     // 0x1400b42a0
    virtual void vf65() override;

    // Frames are those of the animation at 30 per second.
    void Start(Eva::AnimationSequencer* animation, Mob* subject, int bone, float frameOffset,
               float endFrame, CameraMobBody* body, MobAction* action);  // 0x1400b3f30
    void SetCenter(const Eva::EmVector* center);           // 0x1400b4230
    void SetHitParam(const CameraHitParam* param);         // 0x1400b4270
    void SetSubject(Mob* mob);                             // 0x1400b42b0
    void SetMatrix(const Eva::EmMatrix* matrix);           // 0x1400b4330
    void Change(int animation, float frame, int flags);    // 0x1400b43b0
    int IsNearSubject(const Eva::EmVector* position);      // 0x1400b5240
    void StopAtStage();                                    // 0x1400b5480
    void UpdateUnderGround(int force);                     // 0x1400b58a0

    enum Flag {
        FLAG_MOVE_ONLY = 8,      // the camera is not scaled, only moved for the size of the subject
        FLAG_TURN_BACK = 0x4000, // half a turn around the subject's up vector
    };

    Eva::AnimationSequencer* m_animation3a0;
    int m_word3a8;
    float m_startFrame3ac;
    float m_frameOffset3b0;
    float m_endFrame3b4;                // of the action
    int m_flags3b8;                     // Flag
    int m_pad3bc;
    Mob* m_subject3c0;
    CameraMobBody* m_body3c8;           // used in place of the subject's body
    int m_actionId3d0;                  // the camera ends when the action changes
    int m_bone3d4;
    CameraMotionHook* m_hook3d8;        // owned
    int m_forceUnderGround3e0;
    float m_wallDistance3e4;            // the camera ends when a wall moves it by more
    int m_skill3e8;                     // id of the skill in use, or 0
    int m_pad3ec;
    MobAction* m_action3f0;             // used in place of the subject's action
    int m_endAtLast3f8;                 // stops at the last frame in place of holding it
    int m_pad3fc;
    Eva::EmMatrix m_matrix400;          // used in place of the matrix of the subject
    int m_hasMatrix440;
    Eva::EmVector m_center450;          // used in place of the position of the bone
    int m_hasCenter460;
    int m_hasHitParam464;
    int m_hitParam468;

private:
    CameraMobBody* GetBody() const;
    MobAction* GetAction() const;
};
static_assert(offsetof(CameraMotion, m_subject3c0) == 0x3c0, "CameraMotion subject");
static_assert(offsetof(CameraMotion, m_action3f0) == 0x3f0, "CameraMotion action");
static_assert(offsetof(CameraMotion, m_matrix400) == 0x400, "CameraMotion matrix");
static_assert(offsetof(CameraMotion, m_hitParam468) == 0x468, "CameraMotion last field");
}}}
