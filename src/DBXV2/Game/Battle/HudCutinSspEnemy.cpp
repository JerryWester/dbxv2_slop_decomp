#include "XG/Heap.h"
#include "Game/Battle/HudCutinSspEnemy.h"
#include <cmath>
#include <cstring>

namespace XG { namespace Game {
void sub_1402c8290(Common::OggyBase* ui, int value);  // meaning open

namespace Battle {

// Values of the movie.
enum { kValueDirection, kValuePage, kValueIndex, kValueKind, kValueIsShown, kValue5, kValues = 10 };

static const float kPi = 3.1415927f;

HudCutinSspEnemy::HudCutinSspEnemy()
    : Common::OggyBase(2, kValues), m_state1b0(0), m_time1b4(0.0f), m_direction1b8(0), m_page1bc(0), m_index1c0(-1),
      m_kind1c4(-1) {
    vf03();
}

HudCutinSspEnemy::~HudCutinSspEnemy() {
    vf04();
}

void HudCutinSspEnemy::vf03() {
    Common::OggyBase::vf03();
    m_time1b4 = 0.0f;
    m_direction1b8 = 0;
    m_page1bc = 0;
    m_index1c0 = -1;
    m_kind1c4 = -1;
    m_state1b0 = kStateIdle;
}

void HudCutinSspEnemy::vf09(float elapsed) {
    if (IsIdle() || m_ui40 == nullptr) return;
    Common::OggyBase::vf09(elapsed);
    m_time1b4 += elapsed;
    if (m_time1b4 >= 1.0f && (m_state1b0 & kStateStarting)) {
        m_state1b0 &= ~kStateStarting;
        sub_1402c8290(this, 46);
        SetIntegerSlotValue(kValueIsShown, 0);
    }
}

void HudCutinSspEnemy::vf11(Eva::EmDrawContext* ctx) {
    if (!IsIdle()) Common::OggyBase::vf11(ctx);
}

inline void HudCutinSspEnemy::Start(int direction, int count, int index, int kind, int value5) {
    m_state1b0 = (m_state1b0 & ~kStateIdle) | kStateStarting;
    m_time1b4 = 0.0f;
    m_direction1b8 = (direction < 0 ? 0 : direction) % kDirections;
    SetIntegerSlotValue(kValueDirection, m_direction1b8);
    m_page1bc = count % kPages;
    SetIntegerSlotValue(kValuePage, m_page1bc);
    m_index1c0 = index;
    m_kind1c4 = kind;
    SetIntegerSlotValue(kValueIndex, m_index1c0);
    SetIntegerSlotValue(kValueKind, m_kind1c4);
    SetIntegerSlotValue(kValue5, value5);
    sub_1402c8290(this, 2);
}

HudCutinSspEnemyManager::HudCutinSspEnemyManager() {
    memset(m_items08, 0, sizeof(m_items08));
    Create();
}

HudCutinSspEnemyManager::~HudCutinSspEnemyManager() {
    Release();
}

void HudCutinSspEnemyManager::Setup(int first, int index, unsigned int second, unsigned int third) {
    if (static_cast<unsigned int>(index) > kCount - 1) return;
    if (m_items08[index] != nullptr) m_items08[index]->vf08(first, second, third);
}

void HudCutinSspEnemyManager::Draw(Eva::EmDrawContext* ctx, int page) {
    for (int i = 0; i < kCount; ++i) {
        if (m_items08[i] != nullptr && m_items08[i]->GetPage() == page) m_items08[i]->vf11(ctx);
    }
}

void HudCutinSspEnemyManager::Stop(int index) {
    if (static_cast<unsigned int>(index) > kCount - 1) return;
    m_is_used68[index] = false;
    if (m_items08[index] != nullptr) m_items08[index]->Stop();
}

void HudCutinSspEnemyManager::Release() {
    for (int i = 0; i < kCount; ++i) {
        if (m_items08[i] != nullptr) {
            delete m_items08[i];
            m_items08[i] = nullptr;
        }
    }
}

void HudCutinSspEnemyManager::Create() {
    Release();
    memset(m_is_used68, 0, sizeof(m_is_used68));
    for (int i = 0; i < kCount; ++i) {
        m_items08[i] = new (nullptr, -1, nullptr) HudCutinSspEnemy();
    }
    memset(m_counts48, 0, sizeof(m_counts48));
}

int HudCutinSspEnemyManager::IsLoaded() {
    for (int i = 0; i < kCount; ++i) {
        if (m_items08[i] != nullptr && !m_items08[i]->vf07()) return 0;
    }
    return 1;
}

void HudCutinSspEnemyManager::SetFile(int file, const char* path) {
    for (int i = 0; i < kCount; ++i) {
        if (m_items08[i] != nullptr) m_items08[i]->SetFile(file, path);
    }
}

// Number of the eighth of a circle; the 8 keeps the value positive.
static inline int ToStep(const float& angle) {
    return static_cast<int>(angle / (kPi / 4.0f) + 8.0f) % 8;
}

int HudCutinSspEnemyManager::ShowOnScreen(int index, const Eva::EmVector& offset, int kind, int value5, int avoided,
                                          int forced) {
    static const int s_directions[] = {5, 4, 3, 2, 1, 0, 7, 6};
    if (static_cast<unsigned int>(index) > kCount - 1) return -1;
    m_is_used68[index] = true;
    if (m_items08[index] == nullptr) return -1;
    const float angle = atan2f(offset.y, offset.x);
    const int step = ToStep(angle + kPi / 8.0f);
    int direction = s_directions[step];
    if (avoided >= 0 && direction == avoided) direction = s_directions[(step + 1) % 8];
    if (forced >= 0) direction = forced;
    Show(index, direction, kind, value5);
    return direction;
}

void HudCutinSspEnemyManager::ShowOnGround(int index, const Eva::EmVector& offset, int kind, float angle, int value5) {
    static const int s_directions[] = {3, 2, 1, 0, 7, 6, 5, 4};
    if (static_cast<unsigned int>(index) > kCount - 1) return;
    m_is_used68[index] = true;
    if (m_items08[index] == nullptr) return;
    const float relative = atan2f(offset.x, offset.z) - angle;
    const int step = ToStep(relative + (kPi + kPi / 8.0f));
    Show(index, s_directions[step], kind, value5);
}

void HudCutinSspEnemyManager::Show(int index, int direction, int kind, int value5) {
    if (static_cast<unsigned int>(index) > kCount - 1) return;
    m_is_used68[index] = true;
    HudCutinSspEnemy* item = m_items08[index];
    if (item == nullptr || !item->IsIdle()) return;
    // The first mark of a direction starts on the first page.
    bool is_shared = false;
    for (int i = 0; i < kCount; ++i) {
        if (i == index) continue;
        const HudCutinSspEnemy* other = m_items08[i];
        if (other != nullptr && !other->IsIdle() && other->GetDirection() == direction) {
            is_shared = true;
            break;
        }
    }
    if (!is_shared) m_counts48[direction] = 0;
    item->Start(direction, m_counts48[direction], index, kind, value5);
    ++m_counts48[direction];
}

void HudCutinSspEnemyManager::Load() {
    for (int i = 0; i < kCount; ++i) {
        HudCutinSspEnemy* item = m_items08[i];
        if (item != nullptr) {
            item->SetFileIndices(0, 1);
            item->vf05();
        }
    }
}

void HudCutinSspEnemyManager::Update(float elapsed) {
    for (int i = 0; i < kCount; ++i) {
        if (m_items08[i] != nullptr) m_items08[i]->vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Battle
