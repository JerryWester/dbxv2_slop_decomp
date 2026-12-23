#pragma once
#include <list>
#include <string>
#include <vector>
#include "Game/Common/Message/TextDraw.h"
#include "Game/Sprite/Sprite.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {

// Member of HudCockpit without RTTI: shows the moves of a combo that the player
// has to do and marks the ones that are done. Quests start it. GUESS: all names.
class HudSub_34 {
public:
    enum { SPRITE_NUM = 2, STEP_NUM = 14 };

    HudSub_34();   // 0x1401d07f0
    ~HudSub_34();  // 0x1401d08e0

    void DrawTexts(Eva::EmDrawContext* context);  // 0x1401d0ad0
    void DrawSprites();                           // 0x1401d0b90
    int GetId() const;                            // 0x1401d0e60, folded
    int IsDone() const;                           // 0x1401d1070
    int HasFailed() const;                        // 0x1401d1080
    void SetVisible(int is_visible);              // 0x1401d1090, only hides
    void Reset();                                 // 0x1401d10a0
    // Tells about an action of the player. Most arguments pick the kind of the
    // move; the first and the ones without a name are not used.
    void Notify(int, int hits, int action, int type, int flags, int, int category, unsigned int direction, int,
                int previous);         // 0x1401d10f0
    void Load(void* file);             // 0x1401d1900
    void Start(int index, int id);     // 0x1401d1ad0
    void Update(float frames);         // 0x1401d2080

private:
    enum { FLAG_HIDDEN = 1, FLAG_PAUSED = 2 };
    enum { FILE_STEP_NUM = 12 };
    enum { SPECIAL_COMBO_INDEX = 0x22 };  // this combo counts its hits in another way
    enum Kind {
        KIND_NONE = -1,
        KIND_WAITING = 8,
        KIND_UNKNOWN = 0x20,
    };
    struct Step {
        int is_done;
        int kind;
    };
    struct Combo {
        Step steps[STEP_NUM];
    };
    // An action that was taken as a step.
    struct Entry {
        int kind;
        int action;
        int type;
    };

    void Restart();   // 0x1401d09d0
    void Release();   // 0x1401d0da0
    void Init();      // 0x1401d0e70
    void Advance();   // 0x1401d1820
    // Writes the buttons of a step and the width of their text.
    void MakeText(std::wstring* text, int* width, int kind);  // 0x1401d2160
    Combo* GetCombo() const { return m_combos530[m_index548]; }

    static const int kNodes[SPRITE_NUM];  // 0x140f873d0

    int m_flags00;
    int m_unknown04;
    Sprite::Sprite* m_sprites08[SPRITE_NUM];
    int m_parts18[SPRITE_NUM];
    float m_widths20[STEP_NUM];
    float m_time58;
    Common::Message::TextDraw m_texts60[STEP_NUM];
    std::vector<Combo*> m_combos530;
    int m_index548;
    int m_step54c;
    int m_id550;
    float m_alpha554;
    int m_hits558;
    int m_limit55c;  // frames until the next step
    float m_left560;
    int m_unknown564;
    float m_wait568;
    std::list<Entry> m_entries570;
    int m_isDone580;
    int m_hasFailed584;
    int m_isFailing588;
};
static_assert(sizeof(HudSub_34) == 0x590, "member of the cockpit");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
