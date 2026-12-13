#include "Game/Quest/Event/ChangeFadeBlow.h"
#include "Game/Quest/Event/ChangeView.h"
#include "Eva/EmMath.h"
#include "XG/Heap.h"
#include <cstring>

void sub_140183ff0(const char* format, ...);  // debug print

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The battle character, seen as a placed object.
struct BlowChara {
    void SetPosition(const Eva::EmVector& pos, int mode);   // sub_1400d9290
    void SetDirection(const Eva::EmVector& dir, int mode);  // sub_1400d8e90

    unsigned char m_unknown00[0x78];
    unsigned int m_flags78;
};

// GUESS: names. Finds a map object by name and returns its position and
// direction (sub_140815c00); builds a direction (sub_1402792a0).
void* FindMapObject(const char* name, Eva::EmVector* pos, Eva::EmVector* dir);
void MakeDirection(Eva::EmVector* dir, float* out, const float* angle, float* out2);

// GUESS: names. The quest's map view and its current camera.
struct BlowView {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void vf39() = 0;
    virtual void vf40() = 0;
    virtual void vf41() = 0;
    virtual void vf42() = 0;
    virtual void vf43() = 0;
    virtual void vf44() = 0;
    virtual void vf45() = 0;
    virtual void vf46() = 0;
    virtual void vf47() = 0;
    virtual void vf48() = 0;
    virtual void vf49() = 0;
    virtual void vf50() = 0;
    virtual void vf51() = 0;
    virtual void vf52() = 0;
    virtual void vf53() = 0;
    virtual void vf54() = 0;
    virtual void vf55() = 0;
    virtual void vf56() = 0;
    virtual void vf57() = 0;
    virtual void vf58() = 0;
    virtual void vf59() = 0;
    virtual void vf60() = 0;
    virtual void vf61() = 0;
    virtual void vf62() = 0;
    virtual void vf63() = 0;
    virtual void Refresh() = 0;  // [64]
};
struct BlowMap {
    BlowView* GetView();  // sub_1407e3290
};

namespace Event {

ChangeFadeBlow::ChangeFadeBlow() {
    m_value30 = -1;
    ChangeBlowEntry entry;
    memset(&entry, 0, sizeof(entry));
    for (int i = 0; i < 10; ++i) {
        m_entries34[i] = entry;
    }
}

void ChangeFadeBlow::ApplySkills(ChangeChara* chara) {
    if (m_name18 == nullptr) {
        sub_140183ff0("Warning! AreaChangeBlow ApperNotName");
        return;
    }
    Eva::EmVector pos;
    Eva::EmVector dir;
    if (FindMapObject(m_name18, &pos, &dir) == nullptr) {
        sub_140183ff0("Warning! AreaChangeBlow NotObject [%s]", m_name18);
        return;
    }
    if (static_cast<unsigned int>(m_player08) < 14) {
        BlowChara* player = reinterpret_cast<BlowChara*>(g_1415681c0->m_players3a58[m_player08]);
        if (player != nullptr) {
            player->SetPosition(pos, 0);
            float angle = 0.0f;
            MakeDirection(&dir, nullptr, &angle, nullptr);
            player->SetDirection(dir, 1);
            player->m_flags78 &= ~0x100u;
            if (g_1415681b8 != nullptr) {
                BlowMap* map = *reinterpret_cast<BlowMap**>(reinterpret_cast<char*>(g_1415681b8) + 0x960);
                if (map != nullptr) {
                    BlowView* view = map->GetView();
                    if (view != nullptr) {
                        view->Refresh();
                    }
                }
            }
            return;
        }
    }
    sub_140183ff0("Warning! AreaChangeBlow NotMob [%s]", m_name18);
}

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
