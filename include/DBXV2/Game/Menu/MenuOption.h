#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

class MenuOptionChild {
public:
    virtual ~MenuOptionChild();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11(void* arg);
};

class MenuOption : public OggyBaseSe {
public:
    virtual ~MenuOption();
    void vf09(float elapsed) override;
    virtual void vf11(Eva::EmDrawContext* arg) override;
    void vf12() override;
    virtual void vf18(int first, int second);

private:
    unsigned char m_unknown1f0[0x40];  // Derived opaque prefix; ownership unknown.
    std::vector<int> m_unk230;     // 0x230..0x247
    unsigned char m_pad248[0x48];  // 0x248..0x28f
    MenuOptionChild* m_unk290;     // 0x290
    unsigned char m_pad298[0x08];  // 0x298..0x29f
    void* m_unk2a0;                // 0x2a0
    MenuOptionChild* m_unk2a8;     // 0x2a8
    MenuOptionChild* m_unk2b0;     // 0x2b0
    MenuOptionChild* m_unk2b8;     // 0x2b8
    MenuOptionChild* m_unk2c0;     // 0x2c0
    unsigned char m_pad2c8[0x18];  // 0x2c8..0x2df
    std::wstring m_unk2e0;         // 0x2e0..0x2ff
    unsigned char m_pad300[0x08];  // 0x300..0x307
    MenuOptionChild* m_unk308;     // 0x308
    MenuOptionChild* m_unk310;     // 0x310
    MenuOptionChild* m_unk318;     // 0x318
    unsigned char m_pad320[0x10];  // 0x320..0x32f
    MenuOptionChild* m_unk330;     // 0x330
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
