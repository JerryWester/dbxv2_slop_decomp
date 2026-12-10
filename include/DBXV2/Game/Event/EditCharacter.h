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

class EventEditBase08 {
public:
    virtual ~EventEditBase08();  // 0x1407750d0
    unsigned char m_pad08[0x28];  // total 0x30
};

class EditCharaOwnedObj {
public:
    virtual ~EditCharaOwnedObj() {}
};

class EditCharacter : public EventBase, public EventEditBase08 {
public:
    virtual ~EditCharacter();

private:
    EditCharaOwnedObj* m_unk38;            // +0x38
    EditCharaOwnedObj* m_unk40;            // +0x40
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
    unsigned char m_padac[0x2c];           // +0xac..+0xd7
    Common::Message::File m_msg_d8;        // +0xd8..+0xe7
    Common::Message::File m_msg_e8;        // +0xe8..+0xf7
    Battle::CharacterFileTable m_files;    // +0xf8..+0x117
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
