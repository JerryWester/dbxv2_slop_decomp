#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

class PartnerPoly {
public:
    virtual ~PartnerPoly() {}
};

struct PartnerSub2F8 {
    void Finalize();     // sub_1408614a0
    ~PartnerSub2F8();    // sub_14085f750
};

struct PartnerSub280 {
    ~PartnerSub280();    // 0x1400577f0
    unsigned char m_data[0x18];
};

struct PartnerSys8230 {
    void Func17AB80(int arg);  // sub_14017ab80
    void Func7D760(int arg);   // shared_vfunc_14007D760
};
extern PartnerSys8230* g_partner_sys_8230;  // dat_141568230

class PartnerCustomize
    : public OggyBaseSe,
      public Common::Procedure::Single<PartnerCustomize> {
public:
    virtual ~PartnerCustomize();
    void vf09(float elapsed) override;

private:
    void Finalize();  // sub_14064b280

    unsigned char m_pad238[0x08];  // +0x238
    unsigned char* m_buf240;       // +0x240
    unsigned char* m_buf248;       // +0x248
    unsigned char m_pad250[0x10];  // +0x250
    unsigned char* m_buf260;       // +0x260
    unsigned char* m_buf268;       // +0x268
    unsigned char m_pad270[0x08];  // +0x270
    OggyBase* m_obj278;           // +0x278
    PartnerSub280 m_sub280;        // +0x280 (0x18B)
    OggyBase* m_obj298;           // +0x298
    OggyBase* m_obj2a0;           // +0x2a0
    OggyBase* m_obj2a8;           // +0x2a8
    OggyBase* m_obj2b0;           // +0x2b0
    OggyBase* m_obj2b8;           // +0x2b8
    OggyBase* m_obj2c0;           // +0x2c0
    OggyBase* m_obj2c8;           // +0x2c8
    OggyBase* m_obj2d0;           // +0x2d0
    OggyBase* m_obj2d8;           // +0x2d8
    unsigned char m_pad2e0[0x10];  // +0x2e0
    PartnerPoly* m_obj2f0;         // +0x2f0
    PartnerSub2F8* m_sub2f8;       // +0x2f8
    unsigned char m_pad300[0x08];  // +0x300
    int m_unk308;                  // +0x308
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
