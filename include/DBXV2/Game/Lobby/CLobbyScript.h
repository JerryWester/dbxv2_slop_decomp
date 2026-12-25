#pragma once
#include <stddef.h>
#include <string>
#include <unordered_map>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Lobby/CUniValue.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Menu {
class OggyBase;
class TalkWin;
}
namespace Lobby {

// GUESS: names. How many scripts use the data with this id.
struct LobbyScriptRefEntry {
    int ref_count;
    int is_loaded;  // the data cannot be given back before this is set
    void* data;
};

struct LobbyScriptDataMgrRef {
    std::unordered_map<int, LobbyScriptRefEntry>& GetRefMap();  // sub_14042dcd0
    unsigned char m_pad00[0x200];
    XG::Monitor m_monitor;  // +0x200
};

// 0x20 bytes, not reviewed: one line of a script.
struct LobbyScriptLine {
    long long m_unk00[4];
};

// What a command does, as far as 0x14041c790 knows it. The commands in a row do the same.
// GUESS: names.
enum LobbyScriptCommandKind {
    kLobbyCommandWalkB9 = 0xb9,
    kLobbyCommandWalkBa = 0xba,
    kLobbyCommandWalkBb = 0xbb,
    kLobbyCommandWalkCurveBc = 0xbc,
    kLobbyCommandWalkCurveBd = 0xbd,
    kLobbyCommandWalkCircle = 0xbe,
    kLobbyCommandWalkArc = 0xbf,
    kLobbyCommandWalkC0 = 0xc0,
    kLobbyCommandRunC1 = 0xc1,
    kLobbyCommandRunC2 = 0xc2,
    kLobbyCommandRunCurve = 0xc3,
    kLobbyCommandRunCircle = 0xc4,
    kLobbyCommandRunArc = 0xc5,
    kLobbyCommandMoveVertically = 0xc6,
    kLobbyCommandPlayAction = 0xc7,
    kLobbyCommandUnkC8 = 0xc8,
    kLobbyCommandFaceTask = 0xc9,
    kLobbyCommandTurnCa = 0xca,
    kLobbyCommandTurnCb = 0xcb,
    kLobbyCommandTurnCc = 0xcc,
    kLobbyCommandTurnCd = 0xcd,
    kLobbyCommandUnkCe = 0xce,
    kLobbyCommandUnkCf = 0xcf,
    kLobbyCommandUnkD0 = 0xd0
};

// GUESS: names. What a command works with; the kind tells which part is used.
struct LobbyScriptCommandData {
    struct Move {
        float m_max_distance;  // +0x10, 0: no limit
    };
    struct Curve {
        Eva::EmVector m_control;  // +0x10
        float m_ratio20;          // +0x20, the part of the curve before the joint
        float m_ratio24;          // +0x24
        float m_distance28;       // +0x28, the way that is done
    };
    struct Action {
        int m_id10;
        int m_is_once14;     // +0x14, ends with the animation and has no end part
        int m_is_started18;
        int m_is_ending1c;
        int m_is_ended20;
    };

    int m_kind;  // +0x00, LobbyScriptCommandKind
    union {
        Move m_move;
        Curve m_curve;
        Action m_action;
        float m_angle10;               // radians
        unsigned char m_task_index10;  // the task whose character is looked at
    };
};

// GUESS: names. A command that runs.
struct LobbyScriptCommand {
    long long m_unk00;
    int m_unk08;
    int m_is_started0c;  // 0 in the first frame
    LobbyScriptCommandData m_data10;
};

// GUESS: names. A place on the way of a character and the command that leads there.
struct LobbyScriptPlace {
    Eva::EmVector m_position00;
    LobbyScriptCommand* m_command10;
};

// GUESS: names. A place on a curve and how long the curve is up to there.
struct LobbyScriptCurvePoint {
    float m_x;
    float m_z;
    float m_length;
};

// GUESS: names. Commands that run one after the other for one character.
struct LobbyScriptTask {
    enum { kCurvePointCount = 65 };

    int m_id00;  // of the character
    int m_unk04;
    void* m_unk08;
    std::vector<LobbyScriptCommand*> m_commands10;
    void* m_unk28;
    Eva::EmVector m_start30;
    Eva::EmVector m_position40;
    Eva::EmVector m_last_position50;
    std::vector<LobbyScriptPlace*> m_places60;
    int m_is_joining78;  // +0x78, on the way to the start of a circle, or a curve that goes on in the next one
    int m_unk7c;
    Eva::EmVector m_joint80;    // +0x80, the joint of two curves
    Eva::EmVector m_unk90;
    Eva::EmVector m_controla0;  // +0xa0, of the next curve
    float m_ratiob0;            // +0xb0, of the next curve
    LobbyScriptCurvePoint m_pointsb4[kCurvePointCount];
};
static_assert(offsetof(LobbyScriptTask, m_pointsb4) == 0xb4, "LobbyScriptTask::m_pointsb4");

struct LobbyScriptSub3BC580 {
    LobbyScriptSub3BC580() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~LobbyScriptSub3BC580();  // sub_1403bc580
    // GUESS: name
    unsigned __int64 GetSize() const { return m_end - m_begin; }
    LobbyScriptLine* m_begin;
    LobbyScriptLine* m_end;
    void* m_cap;
};

struct LobbyScriptSub3E8B0 {
    LobbyScriptSub3E8B0() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~LobbyScriptSub3E8B0();  // sub_14003e8b0
    void* m_begin;
    void* m_end;
    void* m_cap;
};

// GUESS: grouping. The constructor keeps this sub-object's address live while
// it builds the members, so +0x08..+0x87 is one embedded object.
struct LobbyScriptData08 {
    std::string m_name;                           // +0x00
    int m_unk20;                                  // +0x20
    int m_unk24;                                  // +0x24
    LobbyScriptSub3BC580 m_values;                // +0x28
    std::unordered_map<std::string, int> m_map;   // +0x40..+0x7f
};

class CLobbyScript {
public:
    CLobbyScript();
    virtual ~CLobbyScript();
    virtual void vf01(Eva::EmDrawContext* ctx);  // slot 1: draws m_talk_window_d8 and m_menu_d0
    int ReleaseData();  // 0x14041fdf0, GUESS: name

    // GUESS: all names from here on. The script has 30 variables of its own.
    enum { kVariableCount = 30 };
    int GetVariableKind(unsigned char index) const;            // 0x14041a4c0, -1: no such variable
    const std::string& GetUnk7f0() const;                      // 0x14041a4e0
    const std::string& GetUnk140() const;                      // 0x14041a4f0
    float GetFloatVariable(unsigned char index) const;         // 0x14041a500
    int GetIntVariable(unsigned char index) const;             // 0x14041a530
    const char* GetStringVariable(unsigned char index) const;  // 0x14041a550
    void SetUnk790(void* owner, void* unk790, void* unk798);   // 0x14041a7a0
    void SetUnk780(void* owner, void* unk780, void* unk788);   // 0x14041a7c0
    void SetUnk9c(const int& value);                           // 0x14041a7e0
    void SetDataManager(LobbyScriptDataMgrRef* manager);       // 0x14041a7f0
    void SetFloatVariable(unsigned char index, float value);   // 0x14041a800
    void SetIntVariable(unsigned char index, int value);       // 0x14041a830
    void SetStringVariable(unsigned char index, const char* value);  // 0x14041a860
    void SetVariables(const CUniValue* values);                // 0x14041a8b0, all 30
    void SetVariables(const std::unordered_map<unsigned char, CUniValue>& values);  // 0x14041a950
    void StartFadeIn(int unused, float seconds);               // 0x14041cb50
    void StartFadeOut(int is_white, float seconds);            // 0x14041cb90
    void CloseFrame();                                         // 0x14041cc10
    void OpenFrame();                                          // 0x14041cc70
    int GetTaskId(unsigned char index) const;                  // 0x14041ccd0, -1: no task
    unsigned char GetTaskCount() const;                        // 0x14041ccf0
    int IsAtLastLine() const;                                  // 0x14041d030
    int IsIdle() const;                                        // 0x14041d050
    int IsUnk88() const;                                       // 0x14041d0f0
    void SetUnk1c0(void* value);                               // 0x14041d100
    void Rewind();                                             // 0x14041d400

private:
    void Finalize();  // sub_140419da0

    // GUESS: all names. Run one command of a task for one frame; 0 when it is done. Nothing uses unk.
    int RunMoveCommand(int unk1, const int& task_index, LobbyScriptCommand* command, void* unk);  // 0x14041c790
    int MoveVertically(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk);  // 0x14041d5d0
    int PlayAction(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk);  // 0x14041d830
    int Run(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk);  // 0x14041d980
    int Walk(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk);  // 0x14041db40
    int MoveOnArc(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk);  // 0x14041ddc0
    int MoveOnCircle(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk);  // 0x14041e700
    int MoveOnCurve(const int& task_index, LobbyScriptCommandData* data, const int& is_started, void* unk);  // 0x14041ee40

    // Expanded in RunMoveCommand.
    int FaceTask(const int& task_index, LobbyScriptCommandData* data);
    int TurnTo(const int& task_index, LobbyScriptCommandData* data);

    LobbyScriptData08 m_data08;                    // +0x08..+0x87
    int m_unk88;                                   // +0x88
    unsigned char m_pad8c[0x0c];                   // +0x8c..+0x97
    unsigned int m_line98;                         // +0x98, the next line. GUESS: name
    int m_unk9c;                                   // +0x9c
    std::vector<LobbyScriptTask*> m_tasksa0;       // +0xa0..+0xb7
    std::vector<void*> m_unkb8;                    // +0xb8..+0xcf
    Menu::OggyBase* m_menu_d0;                     // +0xd0
    Menu::TalkWin* m_talk_window_d8;               // +0xd8
    unsigned char m_pade0[0x08];                   // +0xe0..+0xe7
    LobbyScriptSub3E8B0 m_sube8;                   // +0xe8..+0xff
    LobbyScriptSub3E8B0 m_sub100;                  // +0x100..+0x117
    LobbyScriptSub3E8B0 m_sub118;                  // +0x118..+0x12f
    void* m_unk130;                                // +0x130
    unsigned char m_pad138[0x08];                  // +0x138..+0x13f
    std::string m_str140;                          // +0x140..+0x15f
    std::wstring m_wstrs160[3];                    // +0x160..+0x1bf
    void* m_unk1c0;                                // +0x1c0
    CUniValue m_variables1c8[kVariableCount];      // +0x1c8..+0x767
    LobbyScriptDataMgrRef* m_data_mgr;             // +0x768
    void* m_unk770[6];                             // +0x770..+0x79f
    std::unordered_map<int, int> m_map7a0;         // +0x7a0..+0x7df
    void* m_unk7e0;                                // +0x7e0
    int m_script_id;                               // +0x7e8, -1: none
    int m_unk7ec;                                  // +0x7ec, -1: none
    std::string m_str7f0;                          // +0x7f0..+0x80f
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
