#pragma once
#include "Game/Battle/CameraManager.h"
#include "Eva/Animation.h"
#include "XG/Monitor.h"

namespace XG { namespace Game { namespace Battle {
class CameraDefault;
class CameraScouter;
class CameraMotion;
class CameraLocal;
class CameraPhoto;
class MobAction;

// Both are the camera entry of a move (BAC type 10).
struct MobCameraItem : CameraActionEntry {};
struct CameraEffectParam : CameraActionEntry {};

// The ten cameras of one screen, and the change from one to another. It has no
// RTTI; the names of the class and all members are GUESSES.
class CameraSystem {
public:
    enum Index {
        INDEX_DEFAULT = 0,   // CameraDefault
        INDEX_SCOUTER = 1,   // CameraScouter
        INDEX_MOTION = 2,    // CameraMotion
        INDEX_SSP = 3,       // CameraSsp
        INDEX_EVENT = 4,     // CameraEvent
        INDEX_LOCAL = 5,     // CameraLocal
        INDEX_TTL_BATTLE = 6,   // TtlBattleCamera, two of them
        INDEX_TTL_BATTLE2 = 7,
        INDEX_TTL_MENU = 8,  // TtlMenuCamera
        INDEX_PHOTO = 9,     // CameraPhoto
    };
    enum Flag {
        FLAG_CUT = 2,                  // changes take no time
        FLAG_ONLY_SUBJECT = 4,         // no motion camera for the moves of other mobs
        FLAG_CUT_ONCE = 8,
        FLAG_NO_PAD = 0x10,
        FLAG_KEEP_TRACKS = 0x20,       // the camera tracks of the current move stay
        FLAG_RESTART = 0x40,           // the next camera starts anew
        FLAG_FOLLOW_CENTER = 0x80,     // looks at the subject's centre, m_center
        FLAG_LEAVE_DEFAULT = 0x100,    // from the default camera's view, m_leave
        FLAG_KEEP_VIEW = 0x200,        // the default camera takes the last view
        FLAG_10 = 0x400,
        FLAG_KEEP_SIDE = 0x800,        // as FLAG_KEEP_VIEW, with the side of the subject
        FLAG_LEAVE_INTEREST = 0x1000,  // as FLAG_LEAVE_DEFAULT, only the interest
        FLAG_STOP = 0x4000,
        FLAG_VIEW_OFFSET = 0x10000,
        FLAG_SKIP_BLEND = 0x20000,     // no blend in the first frame of the next camera
        FLAG_18 = 0x40000,
    };
    // Time of an extra view that fades.
    struct Fade {
        float duration;
        float rest;
        float delay;

        Fade() : duration(0.0f), rest(0.0f), delay(0.0f) {}
        void Start(float time, float wait) {
            duration = time;
            rest = time;
            delay = wait;
        }
        // Whether the delay is over.
        bool Update(float dt) {
            delay -= dt;
            if (delay > 0.0f) return false;
            rest -= dt;
            delay = 0.0f;
            if (rest < 0.0f) rest = 0.0f;
            return true;
        }
        float GetRate() const {
            float rate = 0.0f;
            if (duration > 0.0f && rest > 0.0f) rate = rest / duration;
            return rate;
        }
    };

    CameraSystem();                                        // 0x1400accd0
    ~CameraSystem();                                       // 0x1400acde0
    void Init(const CameraManager::InitParam* param);      // 0x1400ad3e0
    void Release();                                        // 0x1400ad240
    void Reset();                                          // 0x1400adcb0
    void ResetCamera();                                    // 0x1400add00
    // Takes the view of the current camera without a blend.
    void Snap();                                           // 0x1400ada20
    void Update(float dt);                                 // 0x1400aee80
    void UpdatePhoto(float dt);                            // 0x1400adaa0
    void Calculate();                                      // 0x1400acf20

    // Cameras
    Eva::EmCamera* GetCamera();                            // 0x1400ad310
    int GetIndex(const CameraBase* camera) const;          // 0x1400ad3a0, null: the current one
    void SetCamera(int index, CameraFixed blend);          // 0x1400ad160
    void BlendTo(CameraBase* camera, CameraFixed blend);   // 0x1400adef0
    void SetView(const Eva::EmCamera* camera);             // 0x1400add10, for all cameras
    float GetBlend() const;                                // 0x1400ad2e0, 1 to 0
    Mob* GetTarget() const;                                // 0x1400ad370
    void SetSubject(Mob* mob);                             // 0x1400ad1a0
    void WatchMob(int player);                             // 0x1400adb50
    void SetLinkedMob(int player);                         // 0x1400adc60
    void StopWatching();                                   // 0x1400ad0f0

    // Actions
    void Play(const MobCameraItem* item, Mob* mob);        // 0x1400acf30
    void StopActions();                                    // 0x1400ad0b0
    void Shake(int kind, float time);                      // 0x1400ae8b0
    int IsPlaying(int kind) const;                         // 0x1400ad9d0
    void StartEvent(const CameraEffectParam* param, Mob* mob, Mob* other, int blendFrames,
                    const void* actionParam, void* arg6, CameraMobBody* body,
                    Eva::AnimationSequencer* animation, MobAction* action);  // 0x1400ae8e0

    // Flags
    void AddFlags(unsigned int flags, float time, float delay);  // 0x1400ace20
    void RemoveFlags(unsigned int flags);                  // 0x1400ad210, -1: all but the first
    int IsFlag10() const;                                  // 0x1400ad9f0
    int IsSet(unsigned int flags) const;                   // 0x1400ada00
    int GetValue9c() const;                                // 0x1400ada10
    void* Get08();                                         // 0x140098f00

    // Settings
    void UpdateInputDirection();                           // 0x1400ae500
    void UpdateInputRate();                                // 0x1400ae640
    void UpdateClip();                                     // 0x1400ae720
    void SetViewOffset(float x, float y);                  // 0x1400ae620
    void ClearViewOffset();                                // 0x1400aded0

    // For single cameras
    void SetScouterFilterFlag(int flag);                   // 0x1400acf10
    void SetScouterFilter(int filter);                     // 0x1400ae610
    void GetDefaultVector030(Eva::EmVector* out) const;    // 0x1400ad360
    void SetLocalTarget(const void* target);               // 0x1400ae5d0
    void SetDefaultTurn(const Eva::EmVector* goal);        // 0x1400ae5e0
    void ResetDefault();                                   // 0x1400ae5f0

    Eva::EmCamera* m_camera00;      // the view shown
    Eva::EmCamera* m_lastCamera08;  // that of the last frame
    CameraBase* m_current10;
    CameraBase* m_last18;           // the blend starts from it
    CameraBase* m_return20;         // the camera after the end of the current one
    int m_flipX28;
    int m_flipY2c;
    CameraBase* m_cameras30[CameraManager::kCameraCount];
    CameraFixed m_blend80;          // share of the last camera
    CameraFixed m_blendStep84;
    int m_skipBlend88;
    int m_pad8c;
    Mob* m_subject90;
    int m_value98;                  // 1 during a blend; the cameras get no input
    int m_value9c;
    float m_viewOffsetXa0;
    float m_viewOffsetYa4;
    unsigned int m_flagsa8;         // Flag
    Fade m_centerac;
    Fade m_leaveb8;
    Fade m_leaveInterestc4;
    Monitor m_monitord0;
    CameraFixedView m_view100;

private:
    unsigned __int64 GetPad() const;
    __forceinline void SetClip();
    __forceinline void SetInputDirection();
    __forceinline void SetInputRate();
    void CopyCamera(const Eva::EmCamera* from, Eva::EmCamera* to);  // 0x1400af1a0
    void AddViews(float dt);                               // 0x1400af270
};
static_assert(offsetof(CameraSystem, m_blend80) == 0x80, "CameraSystem blend");
static_assert(offsetof(CameraSystem, m_flagsa8) == 0xa8, "CameraSystem flags");
static_assert(offsetof(CameraSystem, m_monitord0) == 0xd0, "CameraSystem monitor");
static_assert(offsetof(CameraSystem, m_view100) == 0x100, "CameraSystem view");
static_assert(sizeof(CameraSystem) == 0x160, "CameraSystem size");
}}}
