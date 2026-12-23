#pragma once
#include "Eva/EmMath.h"
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Battle {

// Mark at the edge of the screen for one enemy that starts a super attack.
// RTTI names OggyBase as the parent. GUESS: method and member names.
class HudCutinSspEnemy : public Common::OggyBase {
public:
    enum { kDirections = 8, kPages = 3 };

    HudCutinSspEnemy();
    ~HudCutinSspEnemy() override;                  // expanded in ??_G 0x1401c7a80
    void vf03() override;                          // 0x1401c7c70
    void vf09(float elapsed) override;             // 0x1401c8220
    void vf11(Eva::EmDrawContext* ctx) override;   // 0x1401c7b90

    void Start(int direction, int count, int index, int kind, int value5);
    void Stop() { m_state1b0 |= kStateIdle; }
    void SetFile(int index, const char* path) { SetSourceCharacterFile(index, path, 1, 0); }
    int IsIdle() const { return m_state1b0 & kStateIdle; }
    int GetDirection() const { return m_direction1b8; }
    int GetPage() const { return m_page1bc; }

private:
    enum { kStateStarting = 1, kStateIdle = 2 };

    int m_state1b0;
    float m_time1b4;
    int m_direction1b8;
    int m_page1bc;  // marks of one direction are spread over three pages
    int m_index1c0;
    int m_kind1c4;
    void* m_unk1c8;  // not written by the class
};
static_assert(sizeof(HudCutinSspEnemy) == 0x1d0, "allocation size");

// The marks of all players, member of the cockpit at +0x1b0e0.
class HudCutinSspEnemyManager {
public:
    enum { kCount = 8 };

    HudCutinSspEnemyManager();           // 0x1401c78c0
    virtual ~HudCutinSspEnemyManager();  // 0x1401c7a20, ??_G 0x1401c7ad0

    void Create();                                         // 0x1401c7cb0
    void Release();                                        // 0x1401c7c20
    void SetFile(int file, const char* path);              // 0x1401c7e30
    void Load();                                           // 0x1401c81c0
    int IsLoaded();                                        // 0x1401c7de0
    void Setup(int first, int index, unsigned int second, unsigned int third);  // 0x1401c7b60
    void Update(float elapsed);                            // 0x1401c82a0
    void Draw(Eva::EmDrawContext* ctx, int page);          // 0x1401c7ba0
    void Stop(int index);                                  // 0x1401c7c00
    // The direction on the screen. A direction equal to `avoided` moves on by
    // one, `forced` replaces it; both are off below zero. Returns the
    // direction or -1.
    int ShowOnScreen(int index, const Eva::EmVector& offset, int kind, int value5, int avoided, int forced);  // 0x1401c7eb0
    // The direction on the ground, relative to the angle of the view.
    void ShowOnGround(int index, const Eva::EmVector& offset, int kind, float angle, int value5);  // 0x1401c7fa0

private:
    void Show(int index, int direction, int kind, int value5);  // 0x1401c8040

    HudCutinSspEnemy* m_items08[kCount];
    int m_counts48[HudCutinSspEnemy::kDirections];  // marks shown per direction
    bool m_is_used68[14];
    void* m_unk78;  // not written by the class
};
static_assert(sizeof(HudCutinSspEnemyManager) == 0x80, "member of the cockpit");
}}}
