#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <string>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: owned menu parts; only the slots Present calls are named.
class PresentPoly {
public:
    virtual ~PresentPoly() {}
    virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10();
    virtual void Draw(Eva::EmDrawContext* ctx);  // [11]
    void Func56490(int a, int b, int c);        // sub_140656490
};

// GUESS: a three-pointer list view (only emptiness is tested).
struct PresentList {
    bool empty() const { return m_first == m_last; }
    void* m_first;
    void* m_last;
    void* m_end;
};

// GUESS: present-service callbacks registered in g_present_mgr_d110 (+0x7620).
// Slot order follows the +0x1f0 vtable; the destructor is slot 6.
class PresentListener1 {
public:
    virtual void vf00() {}
    virtual void OnCount(unsigned short received, unsigned short total);  // [1]
    virtual void vf02();                                                // [2]
    virtual void OnReceive(int result);                                 // [3]
    virtual void vf04();                                                // [4]
    virtual void OnList(int result, const PresentList* list);           // [5]
    virtual ~PresentListener1() {}
};

// GUESS: second callback interface (+0x7_2f0 list); the destructor is slot 15.
class PresentListener2 {
public:
    virtual void vf00() {} virtual void vf01() {} virtual void vf02() {}
    virtual void vf03() {} virtual void vf04() {} virtual void vf05() {}
    virtual void OnCancel();  // [6]
    virtual void vf07() {} virtual void vf08() {} virtual void vf09() {}
    virtual void vf10() {} virtual void vf11() {} virtual void vf12() {}
    virtual void vf13() {} virtual void vf14() {}
    virtual ~PresentListener2() {}
};

struct PresentStr {
    ~PresentStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct PresentSub20 {
    ~PresentSub20();  // sub_1401b9fe0
    PresentSub20& Assign(const wchar_t* text, unsigned __int64 length);  // sub_1401ba050
    unsigned char m_data[0x20];
};

struct PresentItem148 {
    ~PresentItem148();  // sub_1405911d0
    unsigned char m_pad00[0x08];
    unsigned char m_gift08[0x140];  // source for PresentGiftInfo (sub_14071e740)
};

// GUESS: the pair copied into Present::m_selected_key by vf17 id 7.
struct PresentItemKey {
    int count;
    int unk04;
};

struct PresentItemE8 {
    ~PresentItemE8();  // sub_1405911b0
    unsigned char m_pad00[0xa8];
    PresentItemKey m_key;           // +0xa8
    unsigned char m_padb0[0x18];
    std::wstring m_name;            // +0xc8
};

// GUESS: the selected-present view at +0x338.
struct PresentDetail {
    void Set(const PresentItemE8* item);  // sub_140721b60
    const void* GetText(int index);       // sub_140726a10
    unsigned char m_data[0xc8];
};

struct PresentSub238 {
    PresentStr m_arr000[69];   // +0x000
    PresentStr m_arr8a0[6];    // +0x8a0
    PresentStr m_arr960[8];    // +0x960
    PresentStr m_arra60[3];    // +0xa60
    PresentStr m_arrac0[12];   // +0xac0
    PresentSub20 m_subc40;     // +0xc40
    PresentSub20 m_subc60;     // +0xc60
    PresentSub20 m_subc80;     // +0xc80
    PresentSub20 m_subca0;     // +0xca0
    PresentSub20 m_subcc0;     // +0xcc0
    PresentSub20 m_subce0;     // +0xce0
};

struct PresentList72F0 {
    void Remove(PresentListener2* listener);  // sub_1406ae4c0
    unsigned char m_data[0x330];
};

struct PresentList7620 {
    void Remove(PresentListener1* listener);  // sub_1406b0080
    unsigned char m_data[0x10];
};

struct PresentMgrD110 {
    unsigned char m_pad00[0x72f0];
    PresentList72F0 m_list72f0;  // +0x72f0
    PresentList7620 m_list7620;  // +0x7620
};

extern PresentMgrD110* g_present_mgr_d110;  // dat_14158d110
void PresentLock();                         // sub_1406a3b90
void PresentUnlock();                       // sub_1406a3f20

// Scoped lock around g_present_mgr_d110 list edits.
struct PresentLockGuard {
    PresentLockGuard() { PresentLock(); }
    ~PresentLockGuard() { PresentUnlock(); }
};

class Present
    : public OggyBaseSe,
      public PresentListener1,
      public PresentListener2 {
public:
    ~Present() override;
    void vf03() override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;
    void OnCount(unsigned short received, unsigned short total) override;
    void OnReceive(int result) override;
    void OnList(int result, const PresentList* list) override;
    void OnCancel() override;

private:
    void Func66DBD0();  // sub_14066dbd0
    void Func2C7810();  // sub_1402c7810
    void ShowMessage(int id, int flag, const wchar_t* text);  // sub_140593580
    void UnregisterListener() {
        PresentLockGuard lock;
        g_present_mgr_d110->m_list7620.Remove(this);
    }
    void Func66D830(int first, int second);   // sub_14066d830
    void Func593790(int mode, int sel);       // sub_140593790
    void Func5936F0(int mode, int sel);       // sub_1405936f0
    void Func593810(int mode, int sel);       // sub_140593810
    void Func593A50(int page);                // sub_140593a50
    void Func593FD0(int mode);                // sub_140593fd0

    int m_mode;                     // +0x200
    int m_sub_state;                // +0x204
    int m_sel;                      // +0x208
    int m_page;                     // +0x20c
    int m_first;                    // +0x210
    int m_unk214;                   // +0x214
    PresentPoly* m_obj218;          // +0x218
    PresentPoly* m_obj220;          // +0x220
    PresentPoly* m_obj228;          // +0x228
    PresentPoly* m_obj230;          // +0x230
    PresentSub238* m_sub238;        // +0x238
    unsigned int m_received;        // +0x240
    unsigned int m_total;           // +0x244
    int m_unk248;                   // +0x248
    int m_unk24c;                   // +0x24c
    unsigned short m_log250;        // +0x250
    unsigned short m_log252;        // +0x252
    unsigned short m_unk254;        // +0x254
    unsigned short m_log256;        // +0x256
    unsigned char m_pad258[0xe0];   // +0x258
    PresentDetail m_detail;         // +0x338
    PresentSub20 m_sub400;          // +0x400
    PresentSub20 m_sub420;          // +0x420
    PresentSub20 m_sub440;          // +0x440
    PresentSub20 m_sub460;          // +0x460
    PresentItem148 m_arr480[20];    // +0x480
    PresentItem148 m_arr1e20[100];  // +0x1e20
    PresentItemE8 m_arr9e40[50];    // +0x9e40
    int m_state;                    // +0xcb90
    int m_unkcb94;                  // +0xcb94
    int m_busy;                     // +0xcb98
    int m_unkcb9c;                  // +0xcb9c
    int m_received_ok;              // +0xcba0
    int m_result;                   // +0xcba4
    PresentItemKey m_selected_key;  // +0xcba8
    PresentSub20 m_subcbb0;         // +0xcbb0
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
