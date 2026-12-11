#pragma once
#include <string>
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

struct LobbyScriptSub3BC580 {
    LobbyScriptSub3BC580() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~LobbyScriptSub3BC580();  // sub_1403bc580
    void* m_begin;
    void* m_end;
    void* m_cap;
};

struct LobbyScriptSub3E8B0 {
    LobbyScriptSub3E8B0() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~LobbyScriptSub3E8B0();  // sub_14003e8b0
    void* m_begin;
    void* m_end;
    void* m_cap;
};

struct LobbyScriptSlot30 {
    LobbyScriptSlot30();   // loc_1403bb750
    ~LobbyScriptSlot30();  // sub_1403bb9f0 (0x30B)
    unsigned __int64 m_data[6];
};

// GUESS: grouping. The constructor keeps this sub-object's address live while
// it builds the members, so +0x08..+0x87 is one embedded object.
struct LobbyScriptData08 {
    std::string m_name;                           // +0x00
    void* m_unk20;                                // +0x20
    LobbyScriptSub3BC580 m_values;                // +0x28
    std::unordered_map<std::string, int> m_map;   // +0x40..+0x7f
};

class CLobbyScript {
public:
    CLobbyScript();
    virtual ~CLobbyScript();
    virtual void vf01(Eva::EmDrawContext* ctx);  // slot 1: draws m_ui_d8 and m_drawable_d0

private:
    void Finalize();  // sub_140419da0

    LobbyScriptData08 m_data08;                    // +0x08..+0x87
    unsigned char m_pad88[0x18];                   // +0x88..+0x9f
    LobbyScriptSub3E8B0 m_suba0;                   // +0xa0..+0xb7
    LobbyScriptSub3E8B0 m_subb8;                   // +0xb8..+0xcf
    LobbyScriptDrawableD0* m_drawable_d0;          // +0xd0
    LobbyScriptUiD8* m_ui_d8;                      // +0xd8
    unsigned char m_pade0[0x08];                   // +0xe0..+0xe7
    LobbyScriptSub3E8B0 m_sube8;                   // +0xe8..+0xff
    LobbyScriptSub3E8B0 m_sub100;                  // +0x100..+0x117
    LobbyScriptSub3E8B0 m_sub118;                  // +0x118..+0x12f
    void* m_unk130;                                // +0x130
    unsigned char m_pad138[0x08];                  // +0x138..+0x13f
    std::string m_str140;                          // +0x140..+0x15f
    std::wstring m_wstrs160[3];                    // +0x160..+0x1bf
    void* m_unk1c0;                                // +0x1c0
    LobbyScriptSlot30 m_slots1c8[30];              // +0x1c8..+0x767
    LobbyScriptDataMgrRef* m_data_mgr;             // +0x768
    void* m_unk770[6];                             // +0x770..+0x79f
    std::unordered_map<int, int> m_map7a0;         // +0x7a0..+0x7df
    void* m_unk7e0;                                // +0x7e0
    int m_script_id;                               // +0x7e8
    int m_pad7ec;                                  // +0x7ec
    std::string m_str7f0;                          // +0x7f0..+0x80f
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
