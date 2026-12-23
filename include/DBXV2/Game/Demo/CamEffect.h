#pragma once
#include "Eva/EmMath.h"

// Movements of the camera of a cutscene over a number of frames. RTTI names of
// the classes; the names of the members are guesses.
namespace XG {
namespace Game {
namespace Demo {

// vtable 0x140fd7460
class ICamEffect {
public:
    virtual ~ICamEffect() {}  // 0x140377980 (deleting)
    // Returns 0 once the movement is over.
    virtual int Update(Eva::EmCamera* camera, float seconds) = 0;
};

// Moves the camera while it looks at a node of an actor. vtable 0x140fd7478
class CamEffectActLookP2P : public ICamEffect {
public:
    CamEffectActLookP2P();                                     // 0x140377910
    virtual int Update(Eva::EmCamera* camera, float seconds);  // 0x1403779c0

    int m_actor;                     // +0x08
    int m_node;                      // +0x0c
    Eva::EmVector m_from;            // +0x10
    Eva::EmVector m_to;              // +0x20
    float m_frames;                  // +0x30
    float m_elapsed;                 // +0x34
    int m_isFromStart;               // +0x38 starts at the two values below
    Eva::EmVector m_startPosition;   // +0x40
    Eva::EmVector m_startInterest;   // +0x50
};
static_assert(sizeof(CamEffectActLookP2P) == 0x60, "observed field extent");

// Turns the camera around a node of an actor. vtable 0x140fd7490
class CamEffectActLookRotXY : public ICamEffect {
public:
    CamEffectActLookRotXY();                                   // 0x140377930
    virtual int Update(Eva::EmCamera* camera, float seconds);  // 0x140377b00

    int m_actor;                     // +0x08
    int m_node;                      // +0x0c
    float m_fromX;                   // +0x10 degrees
    float m_toX;                     // +0x14
    float m_fromY;                   // +0x18 degrees
    float m_toY;                     // +0x1c
    float m_fromDistance;            // +0x20
    float m_toDistance;              // +0x24
    float m_frames;                  // +0x28
    float m_elapsed;                 // +0x2c
    int m_isFromStart;               // +0x30
    Eva::EmVector m_startPosition;   // +0x40
    Eva::EmVector m_startInterest;   // +0x50
};
static_assert(sizeof(CamEffectActLookRotXY) == 0x60, "observed field extent");

// Moves the camera and the point it looks at. vtable 0x140fd74a8
class CamEffectMoveP2P : public ICamEffect {
public:
    CamEffectMoveP2P();                                        // 0x140377960
    virtual int Update(Eva::EmCamera* camera, float seconds);  // 0x140377e10

    Eva::EmVector m_from;            // +0x10
    Eva::EmVector m_to;              // +0x20
    Eva::EmVector m_fromInterest;    // +0x30
    Eva::EmVector m_toInterest;      // +0x40
    float m_frames;                  // +0x50
    float m_elapsed;                 // +0x54
    int m_isFromStart;               // +0x58
    Eva::EmVector m_startPosition;   // +0x60
    Eva::EmVector m_startInterest;   // +0x70
};
static_assert(sizeof(CamEffectMoveP2P) == 0x80, "observed field extent");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
