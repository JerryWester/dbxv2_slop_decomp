#pragma once
#include "Game/Battle/CameraInternal.h"
#include "Eva/Animation.h"
#include "XG/Singleton.h"
#include <stddef.h>
#include <list>

namespace XG { namespace Game { namespace Battle {

class CameraBase;
class CameraSystem;
class Mob;
class MobAction;
struct CameraEffectParam;
struct MobCameraItem;

// 16.16 fixed point, passed by value as a class.
struct CameraFixed {
    CameraFixed() {}
    explicit CameraFixed(int raw) : value(raw) {}
    CameraFixed(const CameraFixed& other) : value(other.value) {}
    float ToFloat() const { return (value & 0xffff) * (1.0f / 65536.0f) + (value >> 16); }
    int value;
};

// The cameras of the battle: one camera system for the player, and two more for
// a versus scene, in which the screen can be divided. Names are GUESSES.
class CameraManager : public XG::Singleton<CameraManager> {
public:
    enum { kScreenCount = 2, kCameraCount = 10, kMobCount = 14 };
    enum Mode { MODE_NORMAL = 1, MODE_VERSUS = 2 };

    struct InitParam {
        int m_camera00;         // index of the first one
        unsigned int m_flags04;
        Mob* m_mob08;
        int m_flip10;           // 1: input to the side, 2: up and down
    };
    // A mob whose camera action is left out, with the number of the action.
    struct Ignored {
        Ignored(int player, int action) : player00(player), action04(action) {}
        bool operator==(const Ignored& other) const { return player00 == other.player00 && action04 == other.action04; }
        int player00;
        int action04;
    };
    struct Versus {
        Versus() {
            m_active00 = 0;
            m_divided04 = 0;
            m_mobs08[0] = -1;
            m_mobs08[1] = -1;
            m_other10 = -1;
            m_angle14 = 0.0f;
            m_offsets18[0][0] = 0.0f;
            m_offsets18[0][1] = 0.0f;
            m_offsets18[1][0] = 0.0f;
            m_offsets18[1][1] = 0.0f;
            m_mode28 = MODE_NORMAL;
        }
        void Clear() {
            m_active00 = 0;
            m_divided04 = 0;
            m_angle14 = 0.0f;
            m_offsets18[0][0] = 0.0f;
            m_offsets18[0][1] = 0.0f;
            m_offsets18[1][0] = 0.0f;
            m_offsets18[1][1] = 0.0f;
            m_mobs08[0] = -1;
            m_mobs08[1] = -1;
            m_other10 = -1;
            m_mode28 = MODE_NORMAL;
        }
        int m_active00;
        int m_divided04;       // two screens are shown
        int m_mobs08[2];       // whose cameras the two screens show
        int m_other10;
        float m_angle14;       // of the dividing line, in degrees
        float m_offsets18[2][2];
        int m_mode28;
    };

    CameraManager();
    virtual ~CameraManager();

    void Init(const InitParam* param);                       // 0x1400b9280
    void Release();                                          // 0x1400b8fb0
    void Snap();                                             // 0x1400b9510
    void SetScouterFilterFlag(int flag);                     // 0x1400b8b40
    void Calculate();                                        // 0x1400b8b50

    // Versus scene
    void StartVersus(int mob, int mob2, int other);          // 0x1400b8e90
    void EndVersus();                                        // 0x1400b8d40
    void Divide(float angle, float x, float y, float x2, float y2);  // 0x1400b9a90
    void EndDivide();                                        // 0x1400b9bc0
    int GetMode() const;                                     // 0x1400b9190
    int IsVersus() const;                                    // 0x1400b9450
    int IsDivided() const;                                   // 0x1400b9400
    int IsScreenMob(Mob* mob) const;                   // 0x1400b93e0
    int IsWatching(Mob* mob) const;                    // 0x1400b9420
    Mob* GetVersusMob(int screen) const;                     // 0x1400b91a0
    Mob* GetOtherMob() const;                                // 0x1400b91d0

    // Screens
    Eva::EmCamera* GetCamera(int screen) const;              // 0x1400b90a0
    void* GetSystem08(int screen) const;                     // 0x1400b90e0
    Mob* GetScreenMob(int screen) const;                     // 0x1400b9120
    int IsShown(Mob* mob) const;                       // 0x1400b93a0

    // The player's camera system
    Eva::EmCamera* GetCamera() const;                        // 0x1400b9180
    CameraBase* GetSlot(int index) const;                    // 0x1400b9ec0
    float GetTime() const;                                   // 0x1400b9160
    void GetDefaultVector030(Eva::EmVector* out);            // 0x1400b9200
    Mob* GetSubject() const;                                 // 0x1400b9210
    int GetLastIndex() const;                                // 0x1400b9230
    Mob* GetTarget() const;                                  // 0x1400b9250
    int GetIndex(const CameraBase* camera) const;            // 0x1400b9260
    int GetValue98() const;                                  // 0x1400b9360
    int IsPlaying(int kind) const;                           // 0x1400b9380
    int IsSubject(Mob* mob) const;                     // 0x1400b9480
    void SetSubject(Mob* mob);                               // 0x1400b8ca0
    void SetCamera(unsigned int index, const CameraFixed& blend);  // 0x1400b8c70
    void BlendTo(CameraBase* camera, CameraFixed blend);     // 0x1400b97a0
    void Reset();                                            // 0x1400b95a0
    void ResetCamera(Mob* mob);                        // 0x1400b9740

    // Flags of the player's camera system
    void AddFlags(unsigned int flags, float a, float b);     // 0x1400b8b30
    void RemoveFlags(unsigned int flags);                    // 0x1400b8d30
    int IsFlag2() const;                                     // 0x1400b9460
    int IsFlag10() const;                                    // 0x1400b94e0
    int IsSet(unsigned int flags) const;                     // 0x1400b94f0
    int GetValue9c() const;                                  // 0x1400b9500

    // Actions and shakes
    void Play(const MobCameraItem* item, Mob* mob);          // 0x1400b8bb0
    void PlayBoth(const MobCameraItem* item, Mob* mob);      // 0x1400b9cf0
    void StartEvent(const CameraEffectParam* param, Mob* mob, Mob* other, int blendFrames);  // 0x1400b9a00
    void StartEventBoth(const CameraEffectParam* param, Mob* mob, Mob* other, int blendFrames,
                        const void* actionParam, CameraMobBody* body,
                        Eva::AnimationSequencer* animation, MobAction* action);  // 0x1400b9d90
    void StopActions();                                      // 0x1400b8c10
    void StopWatching();                                     // 0x1400b8c60
    void Update(float dt);                                   // 0x1400b9c80
    void ShakeAll(int kind, float time);                     // 0x1400b98f0
    void Shake(int kind, float time, Mob* mob);              // 0x1400b9960
    int IsIgnored(int player, int action) const;             // 0x1400b94b0
    void AddIgnored(int player, int action);                 // 0x1400b97f0
    void RemoveIgnored(int player);                          // 0x1400b8cb0

    // Handed on to the player's camera system, see CameraSystem
    void UpdatePhoto(float dt);                              // 0x1400b9570
    void WatchMob(int player);                               // 0x1400b9580
    void SetLinkedMob(int player);                           // 0x1400b9590
    void SetView(const Eva::EmCamera* camera);               // 0x1400b9790
    void UpdateInputDirection();                             // 0x1400b97d0
    void SetLocalTarget(const void* target);                 // 0x1400b97e0
    void SetDefaultTurn(const Eva::EmVector* goal);          // 0x1400b98a0
    void ResetDefault();                                     // 0x1400b98b0
    void SetScouterFilter(int filter);                       // 0x1400b98c0
    void UpdateInputRate();                                  // 0x1400b98d0
    void UpdateClip();                                       // 0x1400b98e0

    CameraSystem* m_system08;
    int m_player10;
    CameraSystem* m_screens18[kScreenCount];
    Versus m_versus28;
    std::list<Ignored> m_ignored58;

private:
    CameraSystem* GetSystem(Mob* mob) const;
    CameraSystem* GetSystem(int screen) const;
    void PlayOn(const MobCameraItem* item, Mob* mob, CameraSystem* system);  // 0x1400b9ee0
    void StartEventOn(const CameraEffectParam* param, Mob* mob, Mob* other, int blendFrames,
                      CameraSystem* system, const void* actionParam, CameraMobBody* body,
                      Eva::AnimationSequencer* animation, MobAction* action);  // 0x1400b9f60
};
static_assert(offsetof(CameraManager, m_versus28) == 0x28, "CameraManager versus");
static_assert(offsetof(CameraManager, m_ignored58) == 0x58, "CameraManager ignored");
static_assert(sizeof(CameraManager) == 0x68, "CameraManager size");
}}}
