#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {

namespace Common {

struct GrassActionResourceLoader {
    int IsLoaded();   // sub_1402c6a00
    void Load();      // sub_1402c6a50
    void Finalize();  // sub_1402c6b00
    ~GrassActionResourceLoader();  // 0x1402c6910
    unsigned char m_data[0x18];
};

}  // namespace Common

namespace MatchingLobby {

class CMainBase0 {
public:
    virtual ~CMainBase0();  // sub_1404115c0
};

class CMainBase1 : public CMainBase0 {
public:
    virtual ~CMainBase1() {}

private:
    unsigned char m_pad08[0x38];  // total 0x40
};

class CMainBase2 {
public:
    virtual ~CMainBase2();  // sub_140447f90
};

class CMainPoly {
public:
    virtual ~CMainPoly() {}
};

class CMain : public CMainBase1, public CMainBase2 {
public:
    virtual ~CMain();

private:
    int m_initialized;                             // +0x48
    int m_pad4c;                                   // +0x4c
    CMainPoly* m_obj50;                            // +0x50
    Common::GrassActionResourceLoader m_grass;     // +0x58
};

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
