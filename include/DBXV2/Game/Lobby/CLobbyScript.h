#pragma once
#include <unordered_map>
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Lobby {

// GUESS: ABI views of the two drawn members; only the observed calls exist.
struct LobbyScriptDrawableD0 {
    struct Interface {
        void* unknown_slots00[11];
        void (*draw)(LobbyScriptDrawableD0* self, Eva::EmDrawContext* ctx);  // slot 11
    };
    const Interface* table;
};
struct LobbyScriptUiD8;  // drawn through sub_1405f7010 / sub_1405f6ff0

struct LobbyScriptRefEntry {
    int ref_count;
    void* data;
};

struct LobbyScriptDataMgrRef {
    std::unordered_map<int, LobbyScriptRefEntry>* GetRefMap();  // sub_14042dcd0
    unsigned char m_pad00[0x200];
    XG::Monitor m_monitor;  // +0x200
};

struct LobbyScriptSub41A50 {
    ~LobbyScriptSub41A50();  // sub_140041a50
    unsigned char m_data[0x20];
};

struct LobbyScriptSub3BC580 {
    ~LobbyScriptSub3BC580();  // sub_1403bc580
    unsigned char m_data[0x20];
};

struct LobbyScriptList50 {
    ~LobbyScriptList50() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_1402472c0
    void* m_head;
    unsigned __int64 m_size;
};

struct LobbyScriptSub70770 {
    ~LobbyScriptSub70770();  // sub_140070770
    unsigned char m_data[0x18];
};

struct LobbyScriptSub3E8B0 {
    ~LobbyScriptSub3E8B0();  // sub_14003e8b0
    unsigned char m_data[0x18];
};

struct LobbyScriptSlot20 {
    ~LobbyScriptSlot20();  // sub_140049330 (0x20B)
    unsigned __int64 m_data[4];
};

struct LobbyScriptSlot30 {
    ~LobbyScriptSlot30();  // sub_1403bb9f0 (0x30B)
    unsigned __int64 m_data[6];
};

struct LobbyScriptSub46B10 {
    ~LobbyScriptSub46B10();  // sub_140046b10
    unsigned char m_data[0x10];
};

class CLobbyScript {
public:
    virtual ~CLobbyScript();
    virtual void vf01(Eva::EmDrawContext* ctx);  // slot 1: draws m_ui_d8 and m_drawable_d0

private:
    void Finalize();  // sub_140419da0

    LobbyScriptSub41A50 m_sub08;           // +0x08..+0x27
    unsigned char m_pad28[0x08];           // +0x28..+0x2f
    LobbyScriptSub3BC580 m_sub30;          // +0x30..+0x4f
    LobbyScriptList50 m_list50;            // +0x50..+0x5f
    LobbyScriptSub70770 m_sub60;           // +0x60..+0x77
    unsigned char m_pad78[0x28];           // +0x78..+0x9f
    LobbyScriptSub3E8B0 m_suba0;           // +0xa0..+0xb7
    LobbyScriptSub3E8B0 m_subb8;           // +0xb8..+0xcf
    LobbyScriptDrawableD0* m_drawable_d0;  // +0xd0
    LobbyScriptUiD8* m_ui_d8;              // +0xd8
    unsigned char m_pade0[0x08];           // +0xe0..+0xe7
    LobbyScriptSub3E8B0 m_sube8;           // +0xe8..+0xff
    LobbyScriptSub3E8B0 m_sub100;          // +0x100..+0x117
    LobbyScriptSub3E8B0 m_sub118;          // +0x118..+0x12f
    unsigned char m_pad130[0x10];          // +0x130..+0x13f
    LobbyScriptSub41A50 m_sub140;          // +0x140..+0x15f
    LobbyScriptSlot20 m_slots160[3];       // +0x160..+0x1bf
    unsigned char m_pad1c0[0x08];          // +0x1c0..+0x1c7
    LobbyScriptSlot30 m_slots1c8[30];      // +0x1c8..+0x767
    LobbyScriptDataMgrRef* m_data_mgr;     // +0x768
    unsigned char m_pad770[0x38];          // +0x770..+0x7a7
    LobbyScriptSub46B10 m_sub7a8;          // +0x7a8..+0x7b7
    LobbyScriptSub3E8B0 m_sub7b8;          // +0x7b8..+0x7cf
    unsigned char m_pad7d0[0x18];          // +0x7d0..+0x7e7
    int m_script_id;                       // +0x7e8
    int m_pad7ec;                          // +0x7ec
    LobbyScriptSub41A50 m_sub7f0;          // +0x7f0..+0x80f
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
