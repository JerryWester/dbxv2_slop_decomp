#pragma once
#include <string>
#include "XG/Heap.h"
#include "Eva/EmMath.h"

namespace XG {
struct MapPhysicsWorld;

namespace Game {
namespace Common { namespace Message { class TextDraw; } }
namespace Lobby {

// RTTI: XG::Game::Lobby::ILobbyObjectLayoutFixer, vtable 0x1410a17b0.
class ILobbyObjectLayoutFixer {
public:
    virtual ~ILobbyObjectLayoutFixer() {}  // deleting 0x1404aa510
};

struct LobbyPhysProxy;

// GUESS: name. A Havok object that the body of a lobby object owns; only its destructor is used.
class LobbyPhysUnk28 {
public:
    virtual void vf00() = 0;
    virtual ~LobbyPhysUnk28();
};

// RTTI XG::Game::Lobby::CPhysics, vtable 0x1410a1fc8. The body of an object in the physics of the map.
class CPhysics {
public:
    CPhysics();           // 0x1404af890
    virtual ~CPhysics();  // 0x1404af8d0

    void sub_1404af950();                         // 0x1404af950 GUESS: releases the body
    Eva::EmVector sub_1404afa00();                // 0x1404afa00 where the body is
    int sub_1404afa50();                          // 0x1404afa50 GUESS: whether there is a body
    void sub_1404afa80(float dt, const Eva::EmVector* velocity);  // 0x1404afa80
    void sub_14001f580();                         // 0x14001f580 (folded, empty)

private:
    void* m_unk08;              // +0x08
    MapPhysicsWorld* m_world10; // +0x10
    LobbyPhysProxy* m_proxy18;  // +0x18
    void* m_unk20;              // +0x20 a counted Havok object
    LobbyPhysUnk28* m_unk28;    // +0x28
    int m_unk30;                // +0x30
    int m_unk34;                // +0x34
    void* m_unk38;              // +0x38
};
static_assert(sizeof(CPhysics) == 0x40, "CPhysics size");

// RTTI XG::Game::Lobby::ILobbyObject, vtable 0x1410a17c0 (18 slots). An object of the lobby map; the base of
// ILobbyChara (and with it of the statues and holograms) and of CLobbyBGObject.
// Method and member names are GUESSES.
class ILobbyObject : public ILobbyObjectLayoutFixer {
public:
    ILobbyObject();                          // 0x1404aa380
    virtual ~ILobbyObject();                 // 0x1404aa440, deleting 0x1404aa4a0
    virtual int vf01();                      // 0x1404aabe0
    virtual void Release();                  // 0x1404aa5d0
    virtual void vf03();                     // 0x14001f580 (folded, empty)
    virtual void Update();                   // 0x1404ab6b0
    virtual void vf05();                     // 0x1404aad60
    virtual void* vf06();                    // 0x14007d760 (folded)
    virtual int vf07();                      // 0x140043140 (folded)
    virtual int vf08();                      // 0x14001fa10 (folded, 1)
    virtual void SetMuted(int muted);        // 0x14001f580 (folded, empty)
    virtual void vf10();                     // 0x14001f580 (folded, empty); shows the text
    virtual std::wstring GetNameText();      // 0x1404aab10
    virtual int IsLoaded();                  // 0x14001fa10 (folded, 1)
    virtual void UpdateAngle(float dt);      // 0x1404abd70
    virtual void vf14();                     // 0x14001f580 (folded, empty)
    virtual void vf15();                     // 0x14001f580 (folded, empty)
    virtual void vf16();                     // 0x14001f580 (folded, empty)
    virtual int IsOnCurrentMap();            // 0x1404abce0

    void sub_14001f580();                    // 0x14001f580 (folded, empty)
    void SetState(int state);                // 0x140043410 (folded)
    int sub_1400431a0();                     // 0x1400431a0 (folded)
    int sub_1400433d0() const;               // 0x1400433d0 (folded) GUESS: the kind of object, 0 for characters
    int sub_1400431e0() const;               // 0x1400431e0 (folded) the state
    void sub_14004b940();                    // 0x14004b940 (folded)
    void sub_14017ab80(int value);           // 0x14017ab80 (folded)
    void sub_140385160(int id);              // 0x140385160 (folded)

    void ShowNameText();                     // 0x1404aa550
    void ReleasePhysics();                   // 0x1404aa7d0
    void CreateNameText(const wchar_t* text, unsigned int kind, int arg);  // 0x1404aa860
    int* GetMapId();                         // 0x1404aaa60
    float* GetUnk25c();                      // 0x1404aaa70
    void* GetUnk310();                       // 0x1404aaa80
    int* GetUnk2fc();                        // 0x1404aaa90
    int GetNotifyId();                       // 0x1404aaaa0
    int* GetUnk34c();                        // 0x1404aaab0
    int* GetUnk2f8();                        // 0x1404aaac0
    Eva::EmVector* GetVelocity();            // 0x1404aaad0
    Common::Message::TextDraw* GetModel();   // 0x1404aaae0, the text; the first user took it for a model
    Eva::EmVector* GetPosition();            // 0x1404aaaf0
    wchar_t* GetText(int second);            // 0x1404aab00
    float GetAngle();                        // 0x1404aab40
    int Create(const void* param);           // 0x1404aab50
    int TestFlags(const unsigned int& flags);  // 0x1404aabc0
    int* GetUnk300();                        // 0x1404aabf0
    // Whether the object is near, or in reach and in front.
    int IsInView(const Eva::EmVector& position, const Eva::EmVector& direction);  // 0x1404aac00
    int* GetUnk304();                        // 0x1404aad30
    void ClearFlags(const unsigned int& flags);  // 0x1404aad40
    void SetFlags(const unsigned int& flags);    // 0x1404aad50
    void ReleaseNotify();                    // 0x1404aad80
    void ReleaseModel();                     // 0x1404aae00, releases the text
    void ResetVelocity();                    // 0x1404aae80
    void UpdateNameText();                   // 0x1404aae90
    void SetUnk2f0(const int& value);        // 0x1404aafb0
    void SetUnk2ec(const int& value);        // 0x1404aafc0
    void SetUnk25c(float value);             // 0x1404aafd0
    void SetUnk258(float value);             // 0x1404aafe0
    void SetUnk2f4(const int& value);        // 0x1404aaff0
    void SetName(const std::string& name);   // 0x1404ab000
    void SetUnk2fc(const int& value);        // 0x1404ab030
    void SetUnk34c(int value);               // 0x1404ab050
    void SetUnk300(const int& value);        // 0x1404ab060
    void SetUnk2f8(const int& value);        // 0x1404ab070
    void SetUnk250(const float& value);      // 0x1404ab080
    void SetVelocity(const Eva::EmVector& velocity);  // 0x1404ab090
    void SetUnk304(const int& value);        // 0x1404ab0a0
    void SetPosition(const Eva::EmVector& position);  // 0x1404ab0b0
    void SetUnk260(int value);               // 0x1404ab0c0
    // One of twenty marks next to the name.
    void SetMark(unsigned char mark, int update);     // 0x1404ab0d0
    void SetText(const wchar_t* text, int second);    // 0x1404ab240
    void SetAngle(float angle, int now);              // 0x1404ab270
    // The text with the icons of the flags in front.
    std::wstring GetMarkedText(const wchar_t* text);  // 0x1404ab820

private:
    unsigned char GetMark() const {
        unsigned int bits = m_flags & 0xfffff000;
        if (bits > 0) {
            for (int i = 0; i < 32; ++i) {
                if (bits & 1) {
                    return static_cast<unsigned char>(i - 11);
                }
                bits >>= 1;
            }
        }
        return 0;
    }

    int m_unk008;                  // +0x008
    int m_id;                      // +0x00c, in CLobbyObjectManager
    int m_unk010;                  // +0x010
    int m_unk014;                  // +0x014
    int m_unk018;                  // +0x018, 1 looks for the ground
    int m_map_id;                  // +0x01c
    std::string m_name;            // +0x020
    unsigned char m_unk040;        // +0x040
    wchar_t m_text[0x80];          // +0x042
    wchar_t m_second_text[0x80];   // +0x142
    unsigned int m_flags;          // +0x244, eight icons, from bit 12 the mark
    int m_unk248;                  // +0x248
    int m_unk24c;                  // +0x24c
    float m_unk250;                // +0x250
    float m_unk254;                // +0x254
    float m_unk258;                // +0x258
    float m_unk25c;                // +0x25c
    int m_unk260;                  // +0x260
    CPhysics m_physics;            // +0x268
    int m_physics_id;              // +0x2a8, in CPhysicsManager
    int m_unk2ac;                  // +0x2ac
    Eva::EmVector m_old_position;  // +0x2b0
    Eva::EmVector m_velocity;      // +0x2c0
    Eva::EmVector m_position;      // +0x2d0
    float m_turn_time;             // +0x2e0
    float m_angle;                 // +0x2e4
    float m_target_angle;          // +0x2e8
    int m_unk2ec;                  // +0x2ec
    int m_unk2f0;                  // +0x2f0
    int m_unk2f4;                  // +0x2f4
    int m_unk2f8;                  // +0x2f8
    int m_unk2fc;                  // +0x2fc
    int m_unk300;                  // +0x300
    int m_unk304;                  // +0x304
    unsigned char m_pad308[0x8];
    unsigned char m_unk310[0x30];  // +0x310, bounds
    Common::Message::TextDraw* m_name_text;  // +0x340, belongs to CLobbyObjNameView
    int m_unk348;                  // +0x348
    int m_unk34c;                  // +0x34c
    int m_notify_id;               // +0x350, in CIconNotifyEvent
};

static_assert(sizeof(ILobbyObject) == 0x360, "ILobbyObject size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
