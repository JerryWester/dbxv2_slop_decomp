#pragma once

namespace XG {
namespace Game {
namespace Menu {

// GUESS: layout. Only the 0x420-byte allocation, the constructor at
// sub_14057f9a0 and the virtual deleting destructor are relied on here.
class MatchingDialog {
public:
    MatchingDialog();
    virtual ~MatchingDialog();

private:
    unsigned char m_unk08[0x418];
};

}  // namespace Menu

namespace Event {

class BattleNormalOwnedPoly {
public:
    virtual ~BattleNormalOwnedPoly();
};

class BattleNormalOwned90 {
public:
    ~BattleNormalOwned90();  // sub_140194070
};

// GUESS: the event base interface. Slot numbers follow the BattleNormal
// vtable at 0x140fd8d40; parameter types come from the overrides' bodies.
class BattleEventBase {
public:
    virtual ~BattleEventBase() {}
    virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual int vf05();  virtual void vf06(); virtual void vf07(); virtual int vf08(int* team);
    virtual void vf09(); virtual void vf10(); virtual void vf11(); virtual void vf12();
    virtual void vf13(); virtual void vf14(); virtual void vf15(); virtual void vf16();
    virtual void vf17(); virtual void vf18(); virtual void vf19(); virtual void vf20();
    virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28(float dt);
    virtual void vf29(); virtual void vf30(); virtual void vf31(); virtual void vf32(float dt);
    virtual void vf33(); virtual void vf34(); virtual void vf35(); virtual void vf36();
    virtual void vf37(); virtual void vf38(float dt); virtual void vf39(float dt);
};

class BattleNormal : public BattleEventBase {
public:
    // Event factory (referenced from the creator table at 0x140fd9160).
    static BattleEventBase* Create(int mode);

    BattleNormal();
    virtual ~BattleNormal();
    virtual void vf04() override;
    virtual int vf05() override;
    virtual void vf10() override;
    virtual int vf08(int* team) override;
    virtual void vf11() override;
    virtual void vf12() override;
    virtual void vf13() override;
    virtual void vf14() override;
    virtual void vf15() override;
    virtual void vf16() override;
    virtual void vf17() override;
    virtual void vf19() override;
    virtual void vf21() override;
    virtual void vf23() override;
    virtual void vf24() override;
    virtual void vf25() override;
    virtual void vf27() override;
    virtual void vf28(float dt) override;
    virtual void vf31() override;
    virtual void vf32(float dt) override;
    virtual void vf33() override;
    virtual void vf34() override;
    virtual void vf35() override;
    virtual void vf36() override;
    virtual void vf37() override;
    virtual void vf38(float dt) override;
    virtual void vf39(float dt) override;

private:
    float GetFadeTime() const;
    void SetFadeTime(float time);

    unsigned int m_unk08;            // 0x08 flags; bit 0 = running
    unsigned int m_unk0c;            // 0x0c event step
    int m_unk10;                     // 0x10 result

    BattleNormalOwnedPoly* m_unk18;  // 0x18
    BattleNormalOwnedPoly* m_unk20;  // 0x20 loading screen (Menu::Load)
    BattleNormalOwnedPoly* m_unk28;  // 0x28
    BattleNormalOwnedPoly* m_unk30;  // 0x30
    BattleNormalOwnedPoly* m_unk38;  // 0x38
    Menu::MatchingDialog* m_unk40;   // 0x40
    float m_unk48;                   // 0x48 fade time
    int m_unk4c;                     // 0x4c
    int m_unk50;                     // 0x50 retry count
    int m_unk54;                     // 0x54
    float m_unk58;                   // 0x58 dialog timer
    int m_unk5c;                     // 0x5c notifier pending
    int m_unk60;                     // 0x60
    int m_unk64;                     // 0x64 pause requested
    int m_unk68;                     // 0x68
    int m_unk6c;                     // 0x6c fade started
    int m_unk70;                     // 0x70
    int m_unk74;                     // 0x74
    int m_unk78;                     // 0x78
    int m_unk7c;                     // 0x7c
    int m_unk80;                     // 0x80
    int m_unk84;                     // 0x84
    int m_unk88;                     // 0x88
    unsigned char m_pad8c[4];        // 0x8c (not initialized)
    BattleNormalOwned90* m_unk90;    // 0x90
    void* m_unk98;                   // 0x98
    int m_unka0;                     // 0xa0
    int m_unka4;                     // 0xa4
    int m_unka8;                     // 0xa8
    int m_unkac;                     // 0xac
    void* m_unkb0;                   // 0xb0
    void* m_unkb8;                   // 0xb8
    void* m_unkc0;                   // 0xc0
    void* m_unkc8;                   // 0xc8
    void* m_unkd0;                   // 0xd0
    void* m_unkd8;                   // 0xd8
    BattleNormalOwnedPoly* m_unke0;  // 0xe0
    BattleNormalOwnedPoly* m_unke8;  // 0xe8
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
