#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {
// Allocation view for the externally implemented dialog. RTTI/constructor
// establish BaseSe inheritance and callers allocate 0x3a0 bytes. The member
// layout, complete virtual interface and alignment are not recovered here.
class CmnDialog : public OggyBaseSe {
public:
    CmnDialog();
    ~CmnDialog() override;
    void vf09(float elapsed) override;

    void SetLayer(int layer, unsigned int flags);
    void Close();
    void SetInputTarget(int player);
    void Open(int mode, const char* text, int p3, void* p4, void* p5, int p6, int p7, int p8);
    void Open(int mode, const wchar_t* text, int p3, const wchar_t* p4, const wchar_t* p5, int p6, int p7, int p8);
    int IsOk();
    int IsDone();

    // SysMsg clears this observed common-prefix word; ownership/meaning unknown.
    int& Unk178() {
        return *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(this) + 0x178);
    }
private:
    unsigned char m_unknown1f0[0x1b0];
};
static_assert(sizeof(CmnDialog) == 0x3a0, "observed dialog allocation");
}  // namespace Menu
}  // namespace Game
}  // namespace XG
