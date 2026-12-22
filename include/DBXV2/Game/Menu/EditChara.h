#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

// GUESS: owned menu parts; only the slots EditChara calls are named.
class EditCharaPoly {
public:
    virtual ~EditCharaPoly() {}
    virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10();
    virtual void Draw(Eva::EmDrawContext* ctx);  // [11]
    void Func56490(int a, int b, int c);        // sub_140656490
};

struct EditCharaStr {
    ~EditCharaStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct EditCharaSub20B {
    ~EditCharaSub20B();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct EditCharaSub20 {
    ~EditCharaSub20();  // sub_140041a50
    unsigned char m_data[0x20];
};

struct EditCharaSub18 {
    ~EditCharaSub18();  // sub_14004cc40
    unsigned char m_data[0x18];
};

struct EditCharaSub718 {
    EditCharaStr m_arr000[69];   // +0x000
    EditCharaStr m_arr8a0[6];    // +0x8a0
    EditCharaStr m_arr960[8];    // +0x960
    EditCharaStr m_arra60[3];    // +0xa60
    EditCharaStr m_arrac0[12];   // +0xac0
    EditCharaSub20B m_subc40;    // +0xc40
    EditCharaSub20B m_subc60;    // +0xc60
    EditCharaSub20B m_subc80;    // +0xc80
    EditCharaSub20B m_subca0;    // +0xca0
    EditCharaSub20B m_subcc0;    // +0xcc0
    EditCharaSub20B m_subce0;    // +0xce0
};

void sub_140363bf0(void* handle);
struct EditMenuAvatar;

class EditChara : public OggyBaseSe {
public:
    // 0x1404f7280. GUESS: `avatar` is the data to edit for kind 8, else null.
    EditChara(int kind, int figure, int unknown, EditMenuAvatar* avatar);
    ~EditChara() override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf13(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

private:
    void OnEvent(int id, int value);  // sub_1404fb170
    void Func66DBD0();  // sub_14066dbd0
    void Func4FDED0();  // sub_1404fded0

    unsigned char m_pad1f0[0x18];                   // +0x1f0
    EditCharaSub20 m_sub208;                        // +0x208
    unsigned char m_pad228[0xe0];                   // +0x228
    EditCharaSub20 m_sub308;                        // +0x308
    EditCharaStr m_arr328[9];                       // +0x328
    unsigned char m_pad448[0x10];                   // +0x448
    EditCharaSub18 m_arr458[10];                    // +0x458
    EditCharaSub18 m_arr548[7];                     // +0x548
    EditCharaSub18 m_arr5f0[8];                     // +0x5f0
    unsigned char m_pad6b0[0x08];                   // +0x6b0
    EditCharaPoly* m_obj6b8;                        // +0x6b8
    EditCharaPoly* m_obj6c0;                        // +0x6c0
    EditCharaPoly* m_obj6c8;                        // +0x6c8
    EditCharaPoly* m_obj6d0;                        // +0x6d0
    EditCharaPoly* m_obj6d8;                        // +0x6d8
    EditCharaPoly* m_obj6e0;                        // +0x6e0
    EditCharaPoly* m_obj6e8;                        // +0x6e8
    EditCharaPoly* m_obj6f0;                        // +0x6f0
    unsigned char m_pad6f8[0x10];                   // +0x6f8
    void* m_snd708;                                 // +0x708
    unsigned char m_pad710[0x08];                   // +0x710
    EditCharaSub718* m_sub718;                      // +0x718
    unsigned char m_pad720[0x450];                  // +0x720
    EditCharaPoly* m_objb70;                        // +0xb70
    Battle::CharacterFileTable* m_char_files_ptr;   // +0xb78
    unsigned char m_padb80[0x20];                   // +0xb80
};
static_assert(sizeof(EditChara) == 0xba0, "allocation in EditMenu::vf17");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
