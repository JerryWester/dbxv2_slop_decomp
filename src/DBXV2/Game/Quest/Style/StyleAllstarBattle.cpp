#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Quest/Style/StyleAllstarBattle.h"
#include <string>

namespace XG {
namespace Game {
namespace Quest {

extern void* g_1415681f0;  // sound system (dat_1415681f0)
void sub_140363320(void* sound, int id, const char* name, int flags);
void sub_140364350(void* sound, int id);

namespace Style {

StyleAllstarBattle::StyleAllstarBattle() {
    m_setting10 = XG_NEW Battle::AllstarBuffSetting();
    m_hud18 = XG_NEW Battle::AllstarHUD();
    std::string name("SE/Sys/AllStarQuest/CAR_AllStarQuest_SE");
    sub_140363320(g_1415681f0, 0x288, name.c_str(), 0);
}

inline StyleAllstarBattle::~StyleAllstarBattle() {
    sub_140364350(g_1415681f0, 0x288);
    if (m_setting10 != nullptr) {
        delete m_setting10;
        m_setting10 = nullptr;
    }
    if (m_hud18 != nullptr) {
        delete m_hud18;
        m_hud18 = nullptr;
    }
}

void StyleAllstarBattle::IncrementCount24() {
    m_count24++;
}

void StyleAllstarBattle::IncrementCount28() {
    m_count28++;
}

void StyleAllstarBattle::vf02() {
    if (m_setting10 != nullptr) {
        m_setting10->Load();
    }
}

int StyleAllstarBattle::vf01() {
    if (m_setting10 != nullptr && !m_setting10->IsLoaded()) {
        return 0;
    }
    return 1;
}

void StyleAllstarBattle::ResetHUD() {
    if (m_hud18 != nullptr) {
        delete m_hud18;
        m_hud18 = nullptr;
    }
    m_hud18 = XG_NEW Battle::AllstarHUD();
}

void StyleAllstarBattle::Update(float dt) {
    if (m_hud18 != nullptr) {
        m_hud18->vf09(dt);
    }
}

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
