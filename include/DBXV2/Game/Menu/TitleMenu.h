#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <list>
#include <memory>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: owned menu parts (Oggy menus); only the slots TitleMenu calls are named.
class TitlePoly {
public:
    virtual ~TitlePoly() {}
    virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual void vf07(); virtual void vf08();
    virtual void Update(float elapsed);         // [9]
    virtual void vf10();
    virtual void Draw(Eva::EmDrawContext* ctx);  // [11]
    int IsSuspended();                          // sub_14066d5a0 (Menu::OggyBase)
    void Func56490(int a, int b, int c);        // sub_140656490
};

// GUESS: the tutorial window allocated by vf17_at1F0 (0x510 bytes).
struct TitleTutorialParam {
    explicit TitleTutorialParam(int id_)
        : id(id_), unk04(0), unk08(nullptr), unk10(0), unk18(nullptr), unk20(0), unk24(0), unk28(0) {}
    int id;
    int unk04;
    void* unk08;
    int unk10;
    void* unk18;
    int unk20;
    int unk24;
    int unk28;
};
class TitleTutorial : public TitlePoly {
public:
    explicit TitleTutorial(const TitleTutorialParam& param);  // 0x140610fa0
    virtual void vf12(); virtual void vf13(); virtual void vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17();
    virtual void Update(float elapsed, int arg);  // [18]

private:
    unsigned char m_opaque008[0x508];  // OnList allocates 0x510 bytes
};

// GUESS: the title scene object owned through +0x4d0.
class TitleScene : public TitlePoly {
public:
    void Func5FC920();                     // sub_1405fc920
    void Func5FC970();                     // sub_1405fc970
    void Tick(float elapsed);              // sub_1405feb60
    void DrawBack(Eva::EmDrawContext* ctx);   // sub_1405fd220
    void DrawFront(Eva::EmDrawContext* ctx);  // sub_1405fd240
};

// Shared through std::shared_ptr (std::_Ref_count<TitleBackground>).
class TitleBackground {
public:
    void Draw();    // sub_1405fa160
    void Update();  // sub_1405fa490
};

// Secondary base at +0x1f0 (Network::AgentServiceInComponent layout, 0x30 bytes).
class TitleAgentComponent {
public:
    virtual ~TitleAgentComponent();  // AgentServiceInComponent_ctor_or_dtor_2
    // GUESS: slots 16 and 17 of the +0x1f0 vtable.
    virtual void OnSelect(int index);
    virtual void OnList(const void* list);
    void Update();  // sub_1407754e0
    unsigned char m_pad08[0x28];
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

// An 8-byte-element vector with out-of-line helpers.
struct TitleSub488 {
    ~TitleSub488();  // sub_140070770
    TitleSub488& operator=(const TitleSub488& other);  // sub_140318b80
    unsigned __int64 size() const { return m_last - m_first; }
    void** m_first;
    void** m_last;
    void** m_end;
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
    typedef void (TitleMenu::*StateFunc)(float elapsed);

    virtual ~TitleMenu();
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf13(const OggyEventPrefix* event) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void OnSelect(int index) override;
    void OnList(const void* list) override;

private:
    void Func66DDD0();  // sub_14066ddd0
    int Func66D5A0();   // sub_14066d5a0
    void Func66D850(int arg);  // sub_14066d850
    void SetMenu(int menu);    // sub_140606870
    void Func6064D0(int arg);  // sub_1406064d0
    void Func602980();         // sub_140602980
    void Func602D50();         // sub_140602d50
    void Func603E30(float elapsed);       // sub_140603e30
    void Func6074B0(TitleSub488* list);   // sub_1406074b0

    // State procedures stored in m_proc.
    void Proc606EB0(float elapsed);
    void Proc607660(float elapsed);
    void Proc607FF0(float elapsed);
    void Proc6095F0(float elapsed);
    void Proc609760(float elapsed);
    void Proc6099D0(float elapsed);
    void Proc609A90(float elapsed);
    void Proc60AA80(float elapsed);
    void Proc60AF00(float elapsed);
    void Proc60AFB0(float elapsed);
    void Proc60B5D0(float elapsed);
    void Proc60B7A0(float elapsed);
    void Proc60BB40(float elapsed);

    struct Flags {
        unsigned int active : 1;
        unsigned int bit1 : 1;
        unsigned int bit2 : 1;
        unsigned int bit3 : 1;
    };
    Flags m_flags;                          // +0x220
    int m_state;                            // +0x224
    int m_sel;                              // +0x228
    int m_unk22c;                           // +0x22c
    CmnDialog* m_dialog;                    // +0x230
    int m_counter;                          // +0x238
    int m_unk23c;                           // +0x23c
    StateFunc m_proc;                       // +0x240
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
    int m_unk4a8;                           // +0x4a8
    int m_unk4ac;                           // +0x4ac
    TitleTutorial* m_tutorial;              // +0x4b0
    void* m_unk4b8;                         // +0x4b8
    std::shared_ptr<TitleBackground> m_background;  // +0x4c0
    std::unique_ptr<TitleScene> m_scene;    // +0x4d0
    FesReceptionState m_fes4d8;             // +0x4d8 (0xa0B)
    TitleStr m_arr578[3];                   // +0x578
    TitleStr m_arr5d8[3];                   // +0x5d8
    unsigned char m_pad638[0x10];           // +0x638
    TitleSub648 m_sub648;                   // +0x648
    TitlePoly* m_obj680;                    // +0x680
    void* m_unk688;                         // +0x688
    TitleSub20 m_sub690;                    // +0x690
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
