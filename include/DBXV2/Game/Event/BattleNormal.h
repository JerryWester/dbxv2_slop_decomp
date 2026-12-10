#pragma once

namespace XG {
namespace Game {
namespace Event {

class BattleNormalOwnedPoly {
public:
    virtual ~BattleNormalOwnedPoly();
};

class BattleNormalOwned90 {
public:
    ~BattleNormalOwned90();  // sub_140194070
};

class BattleEventBase {
public:
    virtual ~BattleEventBase() {}
    virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08();
    virtual void vf09(); virtual void vf10(); virtual void vf11(); virtual void vf12();
    virtual void vf13(); virtual void vf14(); virtual void vf15(); virtual void vf16();
    virtual void vf17(); virtual void vf18(); virtual void vf19(); virtual void vf20();
    virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28();
    virtual void vf29(); virtual void vf30(); virtual void vf31(); virtual void vf32();
    virtual void vf33(); virtual void vf34(); virtual void vf35(); virtual void vf36();

protected:
    unsigned int m_unk08;  // 0x08
    unsigned int m_unk0c;  // 0x0c
    unsigned int m_unk10;  // 0x10
};

class BattleNormal : public BattleEventBase {
public:
    virtual ~BattleNormal();
    virtual void vf10() override;
    virtual void vf12() override;
    virtual void vf36() override;

private:
    BattleNormalOwnedPoly* m_unk18;  // 0x18
    BattleNormalOwnedPoly* m_unk20;  // 0x20
    BattleNormalOwnedPoly* m_unk28;  // 0x28
    BattleNormalOwnedPoly* m_unk30;  // 0x30
    BattleNormalOwnedPoly* m_unk38;  // 0x38
    BattleNormalOwnedPoly* m_unk40;  // 0x40
    unsigned char m_pad48[0x24];     // 0x48..0x6b
    int m_unk6c;                     // 0x6c
    unsigned char m_pad70[0x20];     // 0x70..0x8f
    BattleNormalOwned90* m_unk90;    // 0x90
    unsigned char m_pad98[0x48];     // 0x98..0xdf
    BattleNormalOwnedPoly* m_unke0;  // 0xe0
    BattleNormalOwnedPoly* m_unke8;  // 0xe8
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
