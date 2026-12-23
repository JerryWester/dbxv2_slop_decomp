#pragma once
#include <string.h>
#include <string>
#include <vector>
#include "Eva/EmRandom.h"
#include "Eva/EmMath.h"
#include "Job/Functor.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Common { class IChara; }
namespace Demo {

// One character of a cutscene. GUESS: all names; the size is not known, the
// class is allocated by 0x140370a40.
struct ActorChara {
    // The same class as Battle::MobSub63F0 without its last member.
    struct Aura {
        Aura() { Reset(); }
        void Reset();                // 0x1402a2290, called only
        void Advance(float seconds);  // 0x1402a22c0, called only
        int m_unknown00[10];
    };
    struct Unknown108 {
        struct Entry { unsigned char m_unknown00[0x18]; };  // size by the destructor of the vector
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
            memset(m_unknown00, 0, sizeof(m_unknown00));
            m_unknown48 = nullptr;
            m_unknown50 = nullptr;
            m_unknown58 = 0;
            m_name28.clear();
        }
        int m_unknown00[10];
        std::string m_name28;
        void* m_unknown48;
        void* m_unknown50;
        int m_unknown58;
    };
    struct Unknown190 : Unknown190Base {
        Unknown190() { Clear(); }
    };
    // Hangs on a node of another character for a time.
    struct Parent {
        Parent() : m_node00(0), m_chara08(nullptr), m_parent_node10(0) {
            m_offset20 = Eva::EmMathConst::vW;
            m_frames30 = 0.0f;
            m_unknown34 = 0;
            m_end40 = Eva::EmMathConst::vW;
        }
        int m_node00;
        Common::IChara* m_chara08;
        int m_parent_node10;
        Eva::EmVector m_offset20;
        float m_frames30;       // how long
        int m_unknown34;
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
    struct Unknown200 {
        Unknown200() : m_unknown00(0) {
            m_unknown10 = Eva::EmMathConst::vZero;
            m_unknown20 = Eva::EmMathConst::vZero;
            m_unknown30 = nullptr;
            m_unknown38 = nullptr;
            m_unknown40 = 0;
        }
        int m_unknown00;
        Eva::EmVector m_unknown10;
        Eva::EmVector m_unknown20;
        void* m_unknown30;
        void* m_unknown38;
        int m_unknown40;
    };

    ActorChara();                                      // 0x14036f710
    void AddCodeSuffix(int kind, std::string& name);   // 0x14036ff70
    void Move(float delta);                            // 0x140372040
    void sub_1403739e0(float delta);                   // 0x1403739e0, called only
    void sub_140374a50(float delta);                   // 0x140374a50, called only

    int m_id00;
    Common::IChara* m_chara08;
    void* m_unknown10;
    void* m_unknown18;
    int m_unknown20;
    int m_code24;  // for GetCharacterCode
    void* m_unknown28;
    int m_unknown30;
    float m_unknown34;
    float m_unknown38;
    float m_unknown3c;
    float m_rotation_x40;
    float m_rotation_y44;
    float m_rotation_z48;
    int m_unknown4c;  // not set by the constructor
    Eva::EmVector m_position50;
    Aura m_aura60;
    int m_fade_num88;
    int m_unknown8c;
    float m_fade90;
    int m_unknown94;
    int m_unknown98;
    int m_unknown9c;
    Parent m_parent_a0;
    void* m_unknown_f0;
    void* m_unknown_f8;
    int m_unknown100;
    Unknown108 m_unknown108;
    void* m_unknown148;
    Look m_look150;
    Unknown190 m_unknown190;
    void* m_unknown1f0;
    Unknown200 m_unknown200[10];
    int m_unknown520;
    int m_unknown524;
    int m_unknown528;
    int m_has_suffix52c;
    int m_has_suffix530;
    Eva::EmVector m_unknown540;
    Eva::EmVector m_unknown550;
    float m_unknown560;
    float m_unknown564;
    void* m_unknown568;
    float m_unknown570;
    float m_unknown574;
    Eva::EmRandom m_random578;
};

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
        unsigned char m_unknown08[0x14];
        int m_moves1c;
        int m_draws20;
        int m_unknown24;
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
    void Update(float delta);                         // 0x140371cf0
    void Release();                                   // 0x140372330, called only

private:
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
