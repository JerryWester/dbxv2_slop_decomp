#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Message/File.h"

namespace XG {
namespace Game {
namespace Event {

class EventBase {
public:
    virtual ~EventBase() {}
};

// Secondary base at +0x08 (vtable shared with Network::AgentServiceInComponent's slots).
class EventEditBase08 {
public:
    EventEditBase08();            // 0x1407750a0
    virtual ~EventEditBase08();  // 0x1407750d0
    // GUESS: slot 16 of the +0x08 vtable; selection callback overridden by EditCharacter.
    virtual void OnSelect(int index) {}
    void Update();  // 0x1407754e0
    unsigned char m_pad08[0x28];  // total 0x30
};

class EditCharaOwnedObj {
public:
    virtual ~EditCharaOwnedObj() {}
    virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08();
    virtual void Update(float delta);  // [9]
};

// Owned object at +0x40; its per-frame update is non-virtual (sub_1405e97d0).
class EditCharaOwnedObj40 {
public:
    virtual ~EditCharaOwnedObj40() {}
    void Update(float delta);
};

class EditCharacter : public EventBase, public EventEditBase08 {
public:
    typedef void (EditCharacter::*StateFunc)();

    virtual ~EditCharacter();
    virtual void Start();       // [1]
    virtual void Update();      // [2]
    virtual int IsFinished();   // [3]
    virtual void Finish();      // [4]
    virtual int vf05();         // [5]
    virtual void OnSelect(int index);

private:
    void StateIdle() {}                  // folds into the shared empty stub 0x14001f580
    void StateStart();                   // sub_14039a450
    void StateNetwork();                 // sub_14039aa20
    void StateMenu();      // GUESS name; PMF target0x140398cf0, body unrecovered
    void StateMenuNext();  // GUESS name; PMF target0x1403995f0, body unrecovered
    void SetMenu(int menu, int arg);     // sub_140398330

    EditCharaOwnedObj* m_unk38;            // +0x38
    EditCharaOwnedObj40* m_unk40;          // +0x40
    EditCharaOwnedObj* m_unk48;            // +0x48
    EditCharaOwnedObj* m_unk50;            // +0x50
    EditCharaOwnedObj* m_unk58;            // +0x58
    unsigned __int64 m_unk60;              // +0x60
    EditCharaOwnedObj* m_unk68;            // +0x68
    unsigned __int64 m_unk70;              // +0x70
    EditCharaOwnedObj* m_unk78;            // +0x78
    EditCharaOwnedObj* m_unk80;            // +0x80
    unsigned __int64 m_unk88;              // +0x88
    void* m_unk90;                         // +0x90
    void* m_unk98;                         // +0x98
    unsigned __int64 m_unka0;              // +0xa0
    int m_unka8;                           // +0xa8
    int m_unkac;                           // +0xac
    StateFunc m_state;                     // +0xb0
    StateFunc m_next_state;                // +0xc0
    int m_unkd0;                           // +0xd0
    int m_unkd4;                           // +0xd4
    Common::Message::File m_msg_d8;        // +0xd8..+0xe7
    Common::Message::File m_msg_e8;        // +0xe8..+0xf7
    Battle::CharacterFileTable m_files;    // +0xf8..+0x117
    int m_menu;                            // +0x118
    int m_menu_arg;                        // +0x11c
    int m_unk120;                          // +0x120
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
