#pragma once
#include <list>

#include "Eva/EmMath.h"

namespace XG {
struct MapBodyId;
struct MapPhysicsWorld;
struct MapVector4;

namespace Game {
namespace Battle {

class Mob;
struct PhysCharProxy;
struct PhysCharContext;
struct PhysCharFilter;

// GUESS: name. The ground below a body in the physics world.
struct PhysCharGround {
    PhysCharGround() : m_unk00(0), m_unk01(2), m_unk04(0.0f), m_normal10(0.0f, 0.0f, 1.0f, 0.0f), m_unk20(0.0f, 0.0f, 0.0f, 0.0f) {}
    void Set(unsigned char unk00, unsigned char unk01, float unk04, __m128 normal, __m128 unk20) {
        m_unk00 = unk00;
        m_unk01 = unk01;
        m_unk04 = unk04;
        m_normal10.v = normal;
        m_unk20.v = unk20;
    }

    unsigned char m_unk00;
    unsigned char m_unk01;     // 0: none, 2: it stands on it
    float m_unk04;             // +0x04
    Eva::EmVector m_normal10;  // +0x10
    Eva::EmVector m_unk20;     // +0x20 GUESS: the velocity
};

// What the physics world passes when two bodies start or stop to touch.
struct PhysCharInputEvent {
    unsigned char m_pad00[0x20];
    unsigned int m_index20;  // which of the two bodies is the own one
};
struct PhysCharContactEvent;

// One body of a PhysVarChar, tied to a node of the skeleton.
struct PhysVarCharBody {
    int m_node00;
    unsigned int m_body04;     // handle in the physics world
    Eva::EmMatrix m_local10;   // place relative to the node
};

// RTTI: XG::Game::Battle::PhysCharLayoutFixer, vtable 0x140f73320.
class PhysCharLayoutFixer {
public:
    virtual ~PhysCharLayoutFixer() {}  // deleting 0x14013ede0
};

// RTTI: XG::Game::Battle::PhysChar, vtable 0x140f73330. The body of a character in
// the physics world of the map and the base of PhysVarChar (vtable 0x140f735e8),
// which takes over slots 8, 9 and 11 and expands or calls slot 3 in its destructor.
// Game/Lobby/PhysChar is the sister class of the lobby.
//
// The methods that are not virtual lie between the virtual ones of this class
// (0x14013efe0 to 0x140140340); SnapToGround is also called by its slot 6.
class PhysChar : public PhysCharLayoutFixer {
public:
    PhysChar(void* world, Mob* owner);  // 0x14013e9a0
    virtual ~PhysChar();         // 0x14013eab0
    virtual int vf01();          // 0x14001f590 (folded, 0); PhysVarChar: 1 keeps a list of bodies, 2 is asked for them
    virtual void Activate();     // slot 2, 0x14013f000 (GUESS: name)
    virtual void vf03();         // 0x14013ef30 releases what slot 2 makes
    virtual void vf04();         // 0x140140200
    virtual void vf05();         // 0x1401401b0, called by Mob::vf21
    virtual void vf06(int* frames);  // slot 6, 0x14013fa50; vf39 passes the frame count
    virtual void vf07();         // 0x14013f480
    virtual void Deactivate();   // slot 8, 0x14013eef0 (GUESS: name)
    virtual void vf09();         // slot 9, 0x140140160; vf19 calls it after setting Mob +0x78 bit 0
    virtual void* vf10();        // 0x14001f590 (folded, null)
    virtual void* vf11();        // 0x1401407a0
    Eva::EmVector GetPos();             // 0x14013efe0
    void* GetBody();                    // 0x14013eff0
    void SnapToGround();                // 0x140140130 (GUESS: name)
    void SetPos(const Eva::EmVector& pos);  // 0x140140340
    void SetRadius(float value);        // 0x1401402f0 (GUESS: name)

    // GUESS: names. Turn the first or the second part of the filter on or off.
    void SetFirstPart(int on);          // 0x140140210
    void SetSecondPart(int on);         // 0x140140280
    // GUESS: whether something the character can climb blocks the move.
    int IsBlocked(const Eva::EmVector& move);  // 0x140140360
    void OnSnapToGround(MapPhysicsWorld* world, int arg, void* user);  // 0x140140f00

    // PhysBoneChar calls these too.
    int GetLayers(int layers);          // 0x140140ad0
    int IsPartOn(int index);            // 0x140140ae0 (GUESS: name)
    void OnContact(const PhysCharInputEvent& input, const PhysCharContactEvent& event);  // 0x140140b10
    void StartContact(const MapBodyId& own, const MapBodyId& other);  // 0x140140b70
    void EndContact(const MapBodyId& own, const MapBodyId& other);    // 0x140140d40
    void* MakeCylinder(float height, float radius, float base, float value4, float value5);  // 0x140140890 (GUESS)

    void SetPart(int index, int on);
    int UpdateStanding();
    void GetGravity(MapVector4& gravity);

    MapPhysicsWorld* m_world08;         // +0x08
    Mob* m_owner10;                     // +0x10
    unsigned char m_pad18[0x08];
    Eva::EmVector m_step20;             // +0x20 z: seconds of the step, w: its inverse
    PhysCharGround m_ground30;          // +0x30
    // Counted Havok objects.
    void* m_states60;                   // +0x60
    PhysCharFilter* m_filter68;         // +0x68, from slot 10
    void* m_shape70;                    // +0x70, from slot 11
    PhysCharProxy* m_proxy78;           // +0x78
    PhysCharContext* m_context80;       // +0x80
    float m_value88;  // +0x88
    Eva::EmVector m_pos90;  // +0x90
    Eva::EmVector m_newPosa0;  // +0xa0, from SetPos; it counts while +0xf0 is set
    float m_groundHeightb0;  // +0xb0
    float m_ceilingHeightb4;  // +0xb4
    unsigned __int64 m_groundFlagsb8;  // +0xb8
    Eva::EmVector m_upc0;  // +0xc0
    int m_standsd0;  // +0xd0 (GUESS: name)
    int m_hasFloord4;  // +0xd4
    float m_floorHeightd8;  // +0xd8
    int m_onGrounddc;  // +0xdc, set while the body is in the world (GUESS)
    int m_unke0;  // +0xe0, asks for +0xe4
    float m_stepe4;  // +0xe4
    int m_slidinge8;  // +0xe8 (GUESS: name)
    int m_wallec;  // +0xec (GUESS: name)
    int m_valueF0;  // +0xf0; vf39 toggles body slot 53 by it
    int m_stoppedf4;  // +0xf4, a wall stopped the move (GUESS: name)
    unsigned char m_padF8[0x08];
};
static_assert(sizeof(PhysChar) == 0x100, "PhysChar size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
