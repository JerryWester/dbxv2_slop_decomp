#pragma once

#include "Eva/EmMath.h"
#include "Game/Quest/QuestStyleInterface.h"

namespace XG {
namespace Game {
namespace Battle {

// The Shenron battle's objects; only the members the quest style uses.
// GUESS: names, except ShenronErodeManager (vtable/RTTI).
class ShenronErodeSubject;

class ShenronErodeManager {  // 0xe8 bytes
public:
    ShenronErodeManager();  // 0x14024c040
    virtual ~ShenronErodeManager();

    void Start();                    // sub_14024cd60
    void Reset();                    // sub_14024ca30
    int GetState();                  // ICF 0x14021c260
    void Show();                     // sub_14024d420
    void Hide();                     // sub_14024d450
    void Update(float dt);           // sub_14024d480
    ShenronErodeSubject* GetSubject();  // sub_14024cc90

private:
    unsigned char m_data08[0xe8 - 0x8];
};

class ShenronBattleResouce {  // 0x68 bytes
public:
    ShenronBattleResouce();   // sub_140249540
    ~ShenronBattleResouce();  // sub_1402495b0
    int IsLoaded();           // sub_1402496f0
    void Load();              // sub_140249700

private:
    unsigned char m_data00[0x68];
};

class ShenronEffect {
public:
    void Play(int a, int b, Eva::EmVector pos, void* owner, int c, int d);  // sub_14024a470
};

class ShenronController {  // 0xf8 bytes (name assumed)
public:
    ShenronController();   // sub_140243f80
    ~ShenronController();  // sub_140244270

    void Setup(ShenronBattleResouce* resource);  // sub_140244fd0
    void Reset();                                // sub_140245910
    void SetTarget(void* chara);                 // sub_1402458c0
    void SetErodeSubject(ShenronErodeSubject* subject);  // 0x140244d10
    void SetPhase(int phase);                    // sub_140245870
    void ClearPoints();                          // sub_140245db0
    void BeginPoints();                          // sub_140245d90
    void SetPoint(int index, const void* point);  // sub_140244810
    void ResetPoints();                          // sub_140244b40
    void Update();                               // sub_140245dd0

    unsigned char m_data00[0xf0];
    ShenronEffect* m_effectf0;
};

}  // namespace Battle

namespace Quest {
namespace Style {

// The Shenron battle quest style (vtable 0x141114390, type 6). It owns the
// erosion manager, the Shenron controller and the battle resources, and
// quest scripts reach the battle through it.
class StyleShenronBattle : public QuestStyleInterface {
public:
    StyleShenronBattle();
    ~StyleShenronBattle() override;
    int vf01() override;   // the resources are loaded
    void vf02() override;  // load the resources
    void vf05() override;  // start the battle
    void Update(float dt) override;
    void vf16() override;  // release everything
    int GetType() override { return 6; }  // ICF 0x14008bd10

    void SetMode(int mode);           // 0x140821280
    void ResetErode();                // 0x140821290
    int GetErodeState();              // 0x140821330
    void Count();                     // 0x140821370
    void PlayEffect(int a, int b, Eva::EmVector pos, void* owner, int c, int d);  // 0x140821380
    void ShowErode(int show);         // 0x1408213e0
    void SetPhase(int kind, int phase);  // 0x140821490
    void SetPoints(const void* first, const void* second, int enable);  // 0x1408214b0

private:
    int m_mode10 = 1;
    int m_count14 = 0;
    Battle::ShenronErodeManager* m_erode18 = nullptr;
    Battle::ShenronController* m_controller20 = nullptr;
    Battle::ShenronBattleResouce* m_resource28 = nullptr;
};

}  // namespace Style
}  // namespace Quest
}  // namespace Game
}  // namespace XG
