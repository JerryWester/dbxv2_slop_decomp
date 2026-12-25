#pragma once
#include <stddef.h>
#include <string>
#include <unordered_map>
#include <vector>
#include "Eva/EmCamera.h"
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
    int kind;
    int ref_count;
    int is_loaded;  // the data cannot be given back before this is set
};

struct LobbyScriptDataMgrRef {
    std::unordered_map<int, LobbyScriptRefEntry>& GetRefMap();  // sub_14042dcd0
    unsigned char m_pad00[0x200];
    XG::Monitor m_monitor;  // +0x200
};

// 0x20 bytes, not reviewed: one line of a script.
struct LobbyScriptLine {
    LobbyScriptLine(const LobbyScriptLine& other);
    ~LobbyScriptLine();
    long long m_unk00[4];
};

// GUESS: names. The nodes give the sizes; the data manager has the same type.
struct LobbyScriptNameLists {
    std::vector<std::string> m_names00;
    std::vector<std::string> m_names18;
    std::vector<int> m_numbers30;
    std::vector<void*> m_unk48;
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
    int m_unk00;
    int m_is_waited04;  // the script can wait for the end of this command
    int m_unk08;
    int m_is_started0c;  // 0 in the first frame
    LobbyScriptCommandData m_data10;
    unsigned char m_pad40[0x28];
    std::string m_str68;
    unsigned char m_pad88[0xc4];
    char m_sound_name14c[0x20];  // GUESS: length
};
static_assert(offsetof(LobbyScriptCommand, m_str68) == 0x68, "LobbyScriptCommand::m_str68");
static_assert(offsetof(LobbyScriptCommand, m_sound_name14c) == 0x14c, "LobbyScriptCommand::m_sound_name14c");

// GUESS: name. A command that runs and the number under which the script waits for it.
struct LobbyScriptWait {
    unsigned short m_id00;
    LobbyScriptCommand* m_command08;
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

// GUESS: grouping. The constructor keeps this sub-object's address live while
// it builds the members, so +0x08..+0x87 is one embedded object.
struct LobbyScriptData08 {
    std::string m_name;                           // +0x00
    int m_unk20;                                  // +0x20
    std::vector<LobbyScriptLine> m_lines;         // +0x28
    std::unordered_map<std::string, unsigned short> m_labels;  // +0x40..+0x7f, the line of each label
};

// Not reviewed. 0x1403b5db0 asks a virtual function of it.
struct LobbyScriptCamera {
    int sub_1403b5db0();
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
    typedef int (*Callback)(void* owner);
    void SetUnk780(void* owner, void* unk780, Callback unk788);  // 0x14041a7c0
    void CreateTask(unsigned char index, int id);              // 0x140419ca0
    void SetData(const LobbyScriptData08& data, unsigned char task_count);  // 0x14041a580
    void DeleteTask(unsigned char index);                      // 0x14041a710
    void CreateLists();                                        // 0x14041a9e0
    void UpdateSounds();                                       // 0x14041c180
    void AddDataRef(int id, int kind);                         // 0x14041c590
    void AddWait(LobbyScriptCommand* command, unsigned short id);  // 0x14041c710
    int GetQuestKind(std::string name);                        // 0x14041cd10, 0: not known
    void ClearCommands();                                      // 0x14041d190
    void GoToLabel(const std::string& label);                  // 0x14041d430
    int IsWaitOver();                                          // 0x14041f660
    int IsUnk14041f6a0(LobbyScriptCamera* camera);             // 0x14041f6a0
    int CallUnk788();                                          // 0x14041f6d0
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
    void Finalize();                              // 0x140419da0
    void ClearTask(unsigned char index);          // 0x14041a210
    void RemoveWait(LobbyScriptCommand* command);  // 0x14041d110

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
    int m_unk8c;                                   // +0x8c
    unsigned short m_wait_id90;                    // +0x90. GUESS: name
    int m_unk94;                                   // +0x94
    unsigned int m_line98;                         // +0x98, the next line. GUESS: name
    int m_unk9c;                                   // +0x9c
    std::vector<LobbyScriptTask*> m_tasksa0;       // +0xa0..+0xb7
    std::vector<LobbyScriptCommand*> m_unkb8;      // +0xb8..+0xcf
    Menu::OggyBase* m_menu_d0;                     // +0xd0
    Menu::TalkWin* m_talk_window_d8;               // +0xd8
    int m_unke0;                                   // +0xe0
    std::vector<LobbyScriptCommand*> m_unke8;      // +0xe8..+0xff
    std::vector<LobbyScriptCommand*> m_sounds100;  // +0x100..+0x117, commands with a sound that plays
    std::vector<LobbyScriptWait*> m_waits118;      // +0x118..+0x12f
    Eva::EmCamera* m_camera130;                    // +0x130
    int m_unk138;                                  // +0x138
    std::string m_str140;                          // +0x140..+0x15f
    std::wstring m_wstrs160[3];                    // +0x160..+0x1bf
    void* m_unk1c0;                                // +0x1c0
    CUniValue m_variables1c8[kVariableCount];      // +0x1c8..+0x767
    LobbyScriptDataMgrRef* m_data_mgr;             // +0x768
    void* m_unk770;                                // +0x770
    std::unordered_map<std::string, LobbyScriptNameLists>* m_lists778;  // +0x778
    void* m_unk780;                                // +0x780
    Callback m_unk788;                             // +0x788
    void* m_unk790;                                // +0x790
    void* m_unk798;                                // +0x798
    std::unordered_map<int, int> m_map7a0;         // +0x7a0..+0x7df
    void* m_unk7e0;                                // +0x7e0
    int m_script_id;                               // +0x7e8, -1: none
    int m_unk7ec;                                  // +0x7ec, -1: none
    std::string m_str7f0;                          // +0x7f0..+0x80f
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
