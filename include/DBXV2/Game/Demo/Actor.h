#pragma once
#include <string.h>
#include <string>
#include <vector>
#include "Eva/EmRandom.h"
#include "Eva/EmMath.h"
#include "Eva/EmSprite.h"
#include "DynToon/DynToonRUController.h"
#undef interface  // a macro of the Windows headers, a member name in Job/Helper.h
#include "Job/Functor.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Common {
class IChara;
class CharaWorld778;
struct CharaResourceBase;
}
namespace Lobby { struct LobbyCharaEntry; }
namespace Demo {

struct FileHeader;

// One character of a cutscene. GUESS: all names.
struct ActorChara {
    // The same class as Battle::MobSub63F0 without its last member.
    struct Aura {
        Aura() { Reset(); }
        void Reset();                // 0x1402a2290, called only
        void Advance(float seconds);  // 0x1402a22c0, called only
        int m_active00;
        int m_unknown04;
        int m_unknown08;
        int m_unknown0c;
        int m_unknown10[2];
        float m_time18;
        float m_frames1c;
        float m_fade20;
        int m_unknown24;
    };
    // The colours of the eye materials before the first change.
    struct Unknown108 {
        struct Entry {
            Entry() : m_block00(0) { memset(&m_colors04, 0, sizeof(m_colors04)); }
            int m_block00;
            DynToon::TRUColorCustomizer::BlockCustomColors m_colors04;
        };
        Unknown108() : m_unknown20() { Clear(); }
        void Clear() {
            m_name00.clear();
            m_unknown20.clear();
            m_unknown38 = 0;
        }
        std::string m_name00;
        std::vector<Entry> m_unknown20;
        int m_unknown38;
    };
    // GUESS: a base, because the game clears the whole structure twice.
    struct Unknown190Base {
        Unknown190Base() { Clear(); }
        void Clear() {
            memset(m_motions00, 0, sizeof(m_motions00));
            m_current24 = 0;
            m_position48 = 0;
            m_delay4c = 0.0f;
            m_id50 = 0;
            m_blend54 = 0.0f;
            m_frames58 = 0.0f;
            m_name28.clear();
        }
        struct Motion {
            int m_id00;
            int m_frames04;
            float m_blend08;
        };
        Motion m_motions00[3];
        int m_current24;
        std::string m_name28;  // the order of the motions, a letter A to C for each
        int m_position48;
        float m_delay4c;       // until the last motion
        int m_id50;            // the last motion
        float m_blend54;
        float m_frames58;      // how long the motions change
    };
    struct Unknown190 : Unknown190Base {
        Unknown190() { Clear(); }
    };
    // Hangs on a node of another character for a time.
    struct Parent {
        Parent() : m_node00(0), m_chara08(nullptr), m_parent_node10(0) {
            m_offset20 = Eva::EmMathConst::vW;
            m_frames30 = 0.0f;
            m_total34 = 0.0f;
            m_end40 = Eva::EmMathConst::vW;
        }
        int m_node00;
        Common::IChara* m_chara08;
        int m_parent_node10;
        Eva::EmVector m_offset20;
        float m_frames30;       // how long
        float m_total34;
        Eva::EmVector m_end40;  // where it stands afterwards
    };
    // What the head turns to.
    struct Look {
        Look() : m_mode00(0), m_chara08(nullptr), m_node10(-1) {
            m_place20 = Eva::EmMathConst::vW;
            m_speed30 = 0.7f;
            m_flags34 = 0;
        }
        int m_mode00;  // 1: a place that is taken once
        Common::IChara* m_chara08;
        int m_node10;
        Eva::EmVector m_place20;
        float m_speed30;
        unsigned int m_flags34;  // 0x10000: the place is taken
    };
    // Moves a part of the body at random.
    struct Unknown200 {
        Unknown200() : m_active00(0) {
            m_base10 = Eva::EmMathConst::vZero;
            m_random20 = Eva::EmMathConst::vZero;
            m_value30 = 0.0f;
            m_random34 = 0.0f;
            m_interval38 = 0.0f;
            m_random3c = 0.0f;
            m_time40 = 0.0f;
        }
        int m_active00;
        Eva::EmVector m_base10;
        Eva::EmVector m_random20;
        float m_value30;
        float m_random34;
        float m_interval38;
        float m_random3c;
        float m_time40;
    };
    // Changes the colour of the eyes.
    struct ColorFade {
        ColorFade() : m_active00(0), m_from04(0), m_to08(0), m_time0c(0.0f), m_frames10(0.0f) {}
        int m_active00;
        Eva::EmColor32 m_from04;
        Eva::EmColor32 m_to08;
        float m_time0c;
        float m_frames10;
    };

    ActorChara();                                      // 0x14036f710
    void AddCodeSuffix(int kind, std::string& name);   // 0x14036ff70
    void Move(float delta);                            // 0x140372040
    void sub_140371040(const FileHeader* file, int index);  // 0x140371040, called only
    void MoveTo(Eva::EmVector from, Eva::EmVector to, int frames);  // 0x140371f80
    void Release();                                    // 0x140372950
    void TurnTo(float from, float to, int frames);     // 0x140372bd0, degrees
    void SetLook(int mode, Common::IChara* target, int node, const Eva::EmVector& place, float speed,
                 unsigned int flags);                  // 0x140372d30
    void StartFade(int num, float from, float to, int frames);           // 0x140372e40
    void StartAura(int a, int b, int c, int frames, int fade);           // 0x140372f70
    void StartEyeColor(const Eva::EmColor32& from, const Eva::EmColor32& to, int frames);  // 0x140372fc0
    void SetShake(int part, const Unknown200& shake);  // 0x140373000, 10: all parts
    void SetEyes(const Unknown190& eyes);              // 0x1403733a0
    void Animate(float delta);                         // 0x1403739e0
    void Pose(float delta);                            // 0x140373e70
    void RestoreEyeColors();                           // 0x140374430
    void SaveEyeColors();                              // 0x140374760
    void UpdateEyeColor(float delta);                  // 0x140374a50
    void UpdateShake(float delta);                     // 0x140374f80
    void UpdateEyes(float delta);                      // 0x1403752d0

    int m_id00;
    Common::IChara* m_chara08;
    Lobby::LobbyCharaEntry* m_entry10;
    Common::CharaResourceBase* m_resource18;
    int m_given20;  // 1: the character belongs to somebody else
    int m_code24;  // for GetCharacterCode
    int m_unknown28;
    int m_unknown2c;
    int m_avatar30;   // from the name AVT_n
    int m_created34;  // a created character
    int m_second38;   // the second created one
    int m_third3c;
    float m_rotation_x40;
    float m_rotation_y44;
    float m_rotation_z48;
    int m_unknown4c;  // not set by the constructor
    Eva::EmVector m_position50;
    Aura m_aura60;
    int m_fade_num88;
    float m_fade_from8c;
    float m_fade90;  // the last value
    float m_fade_now94;
    float m_fade_time98;
    float m_fade_frames9c;
    Parent m_parent_a0;
    ColorFade m_eye_color_f0;
    Unknown108 m_unknown108;
    Look m_look150;
    Unknown190 m_unknown190;
    float m_eye_time1f0;
    int m_eye_state1f4;  // 1: starts a motion, 2: waits, 3: waits for the last, 4: starts it
    Unknown200 m_unknown200[10];
    float m_height520;  // added for the scale
    int m_unknown524;
    int m_unknown528;
    int m_has_suffix52c;
    int m_has_suffix530;
    Eva::EmVector m_move_from540;
    Eva::EmVector m_move_to550;
    float m_move_time560;
    float m_move_frames564;
    float m_turn_from568;
    float m_turn_to56c;
    float m_turn_time570;
    float m_turn_frames574;
    Eva::EmRandom m_random578;
};
static_assert(sizeof(ActorChara) == 0x590, "allocated by Actor::Load");

// The characters of a cutscene and the jobs that move and draw them (RTTI name
// from Job::Functor<Actor>). GUESS: all other names.
class Actor : public Job::Helper {
public:
    enum { kSlots = 32 };

    // Blends two clusters of the face.
    struct Morph {
        int m_from00;
        int m_to04;
        float m_start08;
        float m_end0c;
        float m_frames10;
        float m_time14;
    };
    struct Slot {
        ActorChara* m_chara00;
        Common::IChara* m_given08;  // a character that is there already
        void* m_unknown10;
        int m_named18;
        int m_moves1c;
        int m_draws20;
        int m_refused24;
        int m_visible28;
        int m_kind2c;
        int m_unknown30;
        int m_blink34;         // 1: starts, 2: closes, 3: opens
        int m_blink_num38;
        float m_blink_speed3c;
        float m_blink_time40;
        Morph* m_morph48;
        void* m_unknown50;
        float m_delta58;
        int m_unknown5c;
    };

    Actor();                                          // 0x14036f680
    ~Actor();                                         // 0x14036fc40
    void SkipMotions();                               // 0x14036fd30
    void ResetFades();                                // 0x14036fe00
    void FinishMorphs();                              // 0x14036fec0
    void QueueDraw(Job::HandlePrefix* job);           // 0x140370010
    void QueueDraw2(Job::HandlePrefix* job);          // 0x1403700c0
    void DrawEdges(Eva::EmDrawContext* context, int kind);  // 0x140370170
    void QueueDraw1(Job::HandlePrefix* job);          // 0x140370230
    void Draw7(Eva::EmDrawContext* context);          // 0x1403702e0
    void QueueDraw7(Job::HandlePrefix* job);          // 0x140370350
    void QueueDraw20(Job::HandlePrefix* job);         // 0x140370410
    void QueueDraw22(Job::HandlePrefix* job);         // 0x1403704c0
    void QueueDraw21(Job::HandlePrefix* job);         // 0x140370570
    ActorChara* GetActor(int index);                  // 0x140370620
    int GetCode(int index);                           // 0x140370640, -1: none
    Common::IChara* sub_140370680(int index);         // 0x140370680
    Eva::EmVector GetNodePosition(int index, int node);  // 0x1403706b0
    int GetUnknown28(int index);                      // 0x140370710, -1: none
    void* GetUnknown10(int index);                    // 0x140370750
    void* GetUnknown50(int index);                    // 0x140370770
    int IsCreated(int index);                         // 0x1403709a0
    int IsLoaded();                                   // 0x1403709d0
    void Load(const FileHeader* file);                // 0x140370a40
    void Update(float delta);                         // 0x140371cf0
    void SetDraws(int index, int draws);              // 0x140372000
    void SetUnknown30(int index, int value);          // 0x140372020
    void sub_1403722c0(int index, Common::IChara* chara);  // 0x1403722c0
    void sub_1403722f0(int index, void* owner);       // 0x1403722f0
    void Release();                                   // 0x140372330, called only
    void Reset();                                     // 0x140372a10
    void SetParent(int index, int node, int parent, int parent_node, const Eva::EmVector& offset,
                   int frames);                       // 0x140372db0
    void StartMorph(int index, const Morph& morph);   // 0x140372ec0
    void SetWorld(Common::CharaWorld778* world);      // 0x140373300
    void sub_140373380(int index, int visible);       // 0x140373380
    void StartPoses();                                // 0x1403735a0
    void StartSubBuffer(int index, int mode, float blend, float step);  // 0x140373760
    void StartBlink(int index, int num, float speed);  // 0x1403738e0
    void StopSubBuffer(int index);                    // 0x140373920
    void StopBlink(int index);                        // 0x1403739c0
    void UpdateMorph(int index, float delta);         // 0x140373ec0

private:
    static bool IsSlot(int index) { return static_cast<unsigned int>(index) < kSlots; }
    bool IsBlinking(int index) const { return IsSlot(index) && m_slots18[index].m_blink34 != 0; }

    typedef Job::Functor<Actor>::Callback JobCallback;
    Job::HandlePrefix* RegisterJob(Job::QueuePrefix* queue, Actor* receiver, JobCallback callback,
                                   void* owner);  // 0x14036f5a0
    Job::HandlePrefix* RegisterJobImpl(Job::QueuePrefix* queue, Actor* receiver, JobCallback callback, void* owner);
    void RemoveJob(Job::HandlePrefix* job);           // 0x140373ee0
    void DrawJob(Job::HandlePrefix* job);             // 0x140373fc0
    void Draw2Job(Job::HandlePrefix* job);            // 0x140374090
    void Draw1Job(Job::HandlePrefix* job);            // 0x140374120
    void Draw7Job(Job::HandlePrefix* job);            // 0x1403741b0
    void Draw20Job(Job::HandlePrefix* job);           // 0x140374240
    void Draw22Job(Job::HandlePrefix* job);           // 0x1403742d0
    void Draw21Job(Job::HandlePrefix* job);           // 0x140374360
    void MoveJob(Job::HandlePrefix* job);             // 0x1403743f0
    void AnimateJob(Job::HandlePrefix* job);          // 0x1403751d0
    void PoseJob(Job::HandlePrefix* job);             // 0x140375250
    void UpdateMorph(Slot* slot, float delta);        // 0x1403755f0
    void UpdateSubBuffer(float delta);                // 0x140375750
    void UpdateBlink(Slot* slot, float delta);        // 0x1403757f0

    Slot m_slots18[kSlots];
    int m_visible_c18;
    Monitor m_monitor_c20;
    std::string m_name_c48;
};

// The number of an animation by name, -1 if there is none.
int FindAnimation(const char* name, Common::IChara* chara, int slot, int is_long);  // 0x14036f120

} } }  // namespace XG::Game::Demo
