#pragma once
#include <cstring>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Job/Helper.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Common {
class AttachResource;
class IChara;
class ModelPartSet;
struct CharaResourceBase;
}  // namespace Common
namespace Menu {
class CharacterPart;

// What a figure wears. GUESS: all names.
struct CharacterLook {
    enum { PART_NUM = 10, COLOR_NUM = 32 };

    CharacterLook() : m_body_shape_ac(0) {  // 0x14065ae50
        for (int i = 0; i < sizeof(m_parts00) / sizeof(m_parts00[0]); ++i) m_parts00[i] = -1;
        m_costume28 = -1;
        std::memset(m_colors2c, 0, sizeof(m_colors2c));
    }
    int HasSameParts(const CharacterLook& other) const {
        for (std::ptrdiff_t i = 0; i < PART_NUM; ++i) {
            if (m_parts00[i] != other.m_parts00[i]) return 0;
        }
        return 1;
    }
    int HasSameColors(const CharacterLook& other) const {
        for (int i = 0; i < sizeof(m_colors2c) / sizeof(m_colors2c[0]); ++i) {
            if (m_colors2c[i] != other.m_colors2c[i]) return 0;
        }
        return 1;
    }

    int m_parts00[PART_NUM];    // part set of each body part, -1 for none
    int m_costume28;            // +0x28 part set whose accessories are worn, -1 for none
    int m_colors2c[COLOR_NUM];  // +0x2c color of each color set, below 0: the one of the parts
    int m_body_shape_ac;        // +0xac
};
static_assert(sizeof(CharacterLook) == 0xb0, "copied as a whole");

// A character that a menu shows: loads its files, plays its motions and
// changes its clothes, colors and body shape.
// Name from the RTTI of its job functor. GUESS: all other names.
class Character : public Job::Helper {
public:
    enum Flag {
        FLAG_LOADED = 1 << 0,
        FLAG_SHOWN = 1 << 1,
    };
    // What SetLook did.
    enum LookResult {
        LOOK_SAME = 0,
        LOOK_CHANGED = 1,
        LOOK_STORED = 3,    // another change is going on, this one follows
        LOOK_REPLACED = 4,  // as LOOK_STORED, instead of an older one
        LOOK_PENDING = 5,   // the look is being loaded already
        LOOK_NO_CHARA = 6,
    };

    Character(int quality, const Eva::EmVector& position);  // 0x14065aec0
    ~Character();                                           // 0x14065b120, not read

    // Color sets are groups of materials.
    int SetColor(int set, int color, int is_forced);               // 0x14065b1f0
    int SetColor(const char* name, int color, int is_forced);      // 0x14065b510, set whose name contains `name`
    void DrawAfter(Eva::EmDrawContext* context);                   // 0x14065b7c0
    void DrawShadow(Eva::EmDrawContext* context);                  // 0x14065b810
    void Clear();                                                  // 0x14065b880
    Common::IChara* GetChara();                                    // 0x14065bad0
    const Eva::EmVector& GetPosition();                            // 0x14065bae0
    int HasFlag(int flag);                                         // 0x14065bb00
    int GetEntry();                                                // 0x14065bb10
    Common::CharaResourceBase* GetResource();                      // 0x14065bb30, null while something loads
    void Create(int chara, int costume, int entry, int is_updated);  // 0x14065bb50
    int IsVisible();                                               // 0x14065bc70
    int IsLoaded();                                                // 0x14065bc90
    int SetFile(int slot, const char* path);                       // 0x14065c680
    int LoadCostume(int costume);                                  // 0x14065c6c0
    int Load(int chara, int costume, int entry);                   // 0x14065cc20
    int Reload(int costume, int entry);                            // 0x14065cdd0
    int SetLook(const CharacterLook& look, int is_shape_forced, int is_color_forced, int is_costume_forced);  // 0x14065cf60
    int RestartMotion();                                           // 0x14065d580
    int SetEye(int is_last);                                       // 0x14065d5d0
    int PlayMotion(int motion, float loop_start, float loop_end);  // 0x14065d690
    void SetMotion(int bank, int motion);                          // 0x14065d720
    void SetFade(float a, float b, float c, float ratio);          // 0x14065d740
    void SetPosition(const Eva::EmVector& position);               // 0x14065d770
    void SetFlag(int flag, int is_set);                            // 0x14065d790

private:
    enum State {
        STATE_IDLE = 0,
        STATE_CHARA = 1,
        STATE_COSTUME = 2,
        STATE_PARTS = 3,
        STATE_LOOK = 4,
    };
    enum { JOB_NUM = 4 };

    void UpdateState();                                    // 0x14065d7b0
    void UpdateMotion(float delta);                        // 0x14065da00
    void CreateChara();                                    // 0x14065dcd0
    void Draw(Job::HandlePrefix* job);                     // 0x14065de90, section 0x17
    void UpdateAnimation(Job::HandlePrefix* job);          // 0x14065e0d0, section 7
    void UpdatePhysics(Job::HandlePrefix* job);            // 0x14065e220, section 0xd
    void Update(Job::HandlePrefix* job);                   // 0x14065e260, section 6
    int ShowCostume();                                     // 0x14065e290, 0 while it loads
    int ShowParts();                                       // 0x14065e6d0, 0 while one loads
    void UpdateFace(const void* file, int bank, float frame, float step);  // 0x14065e7b0

    int IsDrawn() const {
        if (!(m_flags100 & FLAG_LOADED)) return 0;
        if (!(m_flags100 & FLAG_SHOWN)) return 0;
        return 1;
    }
    int RequestParts(const CharacterLook& look);
    int GetOther() const { return m_current_b0 == 0 ? 1 : 0; }  // the costume that is taken off

    Common::CharaResourceBase* m_resource18;             // +0x018
    std::vector<Common::AttachResource*> m_attachments20[2];  // +0x020 the accessories, owned
    std::vector<int> m_attachment_parts50[2];            // +0x050 the body part of each
    std::vector<Common::ModelPartSet*> m_part_sets80[2];  // +0x080 owned
    int m_current_b0;                                    // +0x0b0 which of the two is worn or loads
    Common::IChara* m_chara_b8;                          // +0x0b8
    Battle::CharacterFileTable m_files_c0;               // +0x0c0 a .bac with the faces of the motions
    Job::HandlePrefix* m_jobs_e0[JOB_NUM];               // +0x0e0
    int m_flags100;                                      // +0x100 Flag
    int m_quality104;                                    // +0x104
    int m_state108;                                      // +0x108 State
    int m_chara_id10c;                                   // +0x10c
    int m_bank110;                                       // +0x110 the motion
    int m_motion114;                                     // +0x114
    int m_once_bank118;                                  // +0x118 a motion that plays once, -1: none
    int m_once_motion11c;                                // +0x11c
    float m_loop_start120;                               // +0x120
    float m_loop_end124;                                 // +0x124
    int m_is_restarted128;                               // +0x128
    Eva::EmTuple m_fade130;                              // +0x130 three gray values and the ratio
    int m_is_center_unknown140;                          // +0x140
    Eva::EmTuple m_center150;                            // +0x150 GUESS: where node slot 2 is
    CharacterPart* m_part160;                            // +0x160
    CharacterLook m_look168;                             // +0x168
    Monitor m_monitor218;                                // +0x218
    int m_has_next_look240;                              // +0x240
    CharacterLook m_next_look244;                        // +0x244
    int m_loaded_parts2f4[CharacterLook::PART_NUM];      // +0x2f4
    int m_body_shape31c;                                 // +0x31c
    int m_is_color_changed320;                           // +0x320
    int m_is_costume_changed324;                         // +0x324
    int m_is_shape_forced328;                            // +0x328
    Eva::EmVector m_position330;                         // +0x330
};
static_assert(sizeof(Character) == 0x340, "layout");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
