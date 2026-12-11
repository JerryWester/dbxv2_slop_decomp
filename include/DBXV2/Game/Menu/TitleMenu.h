#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <list>
#include <memory>

namespace XG {
namespace Game {
namespace Menu {

class TitlePoly {
public:
    virtual ~TitlePoly() {}
};

class TitleAgentComponent {
public:
    virtual ~TitleAgentComponent();  // AgentServiceInComponent_ctor_or_dtor_2
};

struct TitleStr {
    ~TitleStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct TitleSub20 {
    ~TitleSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct TitleSub278 {
    ~TitleSub278();  // sub_140041a50
    unsigned char m_data[0x20];
};

struct TitleSub328 {
    ~TitleSub328();  // sub_140506d90
    unsigned char m_data[0x78];
};

struct TitleSub3A0Elem {
    ~TitleSub3A0Elem();
    unsigned char m_data[0x20];
};

struct TitleSub488 {
    ~TitleSub488();  // sub_140070770
    unsigned char m_data[0x18];
};

struct TitleSub648Base {
    ~TitleSub648Base();  // sub_140601ad0
    unsigned char m_data[0x18];
};

struct TitleSub648 : TitleSub648Base {
    void Finalize();  // sub_1406069b0
    ~TitleSub648() { Finalize(); }
    TitleSub20 m_sub18;  // +0x18 -> +0x660
};

void TitleFunc775F70();  // sub_140775f70
void TitleFunc782740();  // sub_140782740
void TitleReleaseMsgFile(Common::Message::File* file);  // EgcConverter::vf01

class TitleMenu : public OggyBaseSe, public TitleAgentComponent {
public:
    virtual ~TitleMenu();

private:
    void Func66DDD0();  // sub_14066ddd0

    unsigned char m_pad1f8[0x38];           // +0x1f8
    TitlePoly* m_obj230;                    // +0x230
    unsigned char m_pad238[0x18];           // +0x238
    TitlePoly* m_obj250;                    // +0x250
    TitlePoly* m_obj258;                    // +0x258
    TitlePoly* m_obj260;                    // +0x260
    unsigned char m_pad268[0x10];           // +0x268
    TitleSub278 m_sub278;                   // +0x278
    TitleSub20 m_sub298;                    // +0x298
    unsigned char m_pad2b8[0x08];           // +0x2b8
    Common::Message::File m_msg_files[4];   // +0x2c0
    Battle::CharacterFileTable m_char_files;// +0x300
    unsigned char m_pad320[0x08];           // +0x320
    TitleSub328 m_sub328;                   // +0x328
    std::list<TitleSub3A0Elem> m_list3a0;   // +0x3a0
    unsigned char m_pad3b0[0xd0];           // +0x3b0
    TitlePoly* m_obj480;                    // +0x480
    TitleSub488 m_sub488;                   // +0x488
    TitlePoly* m_obj4a0;                    // +0x4a0
    unsigned char m_pad4a8[0x18];           // +0x4a8
    std::shared_ptr<void> m_shared4c0;      // +0x4c0
    std::unique_ptr<TitlePoly> m_unique4d0; // +0x4d0
    FesReceptionState m_fes4d8;             // +0x4d8 (0xa0B)
    TitleStr m_arr578[3];                   // +0x578
    TitleStr m_arr5d8[3];                   // +0x5d8
    unsigned char m_pad638[0x10];           // +0x638
    TitleSub648 m_sub648;                   // +0x648
    unsigned char m_pad680[0x10];           // +0x680
    TitleSub20 m_sub690;                    // +0x690
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
