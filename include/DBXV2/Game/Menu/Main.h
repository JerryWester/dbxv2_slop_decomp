#pragma once
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {

namespace Common {

struct SceneResourceManager {
    ~SceneResourceManager();  // 0x1402a9c10
    unsigned char m_data[0x408];
};

}  // namespace Common

namespace Menu {

struct MenuListStorage {
    // std::list head construction: the head-node allocation (sub_140047200)
    // is out of line, as in StaffRoll's constructor (0x1406866e0).
    MenuListStorage() : m_head(nullptr), m_size(0) { m_head = BuyHeadNode(nullptr, nullptr); }
    ~MenuListStorage();  // sub_140046b10
    void* BuyHeadNode(void* next, void* prev);  // sub_140047200
    void* m_head;
    unsigned __int64 m_size;
};

class MenuListenerList {
public:
    void Remove(void* listener);  // sub_140153c00
    void Clear();                 // sub_140153b80
    MenuListenerList() : m_flag(1) {}
    ~MenuListenerList() { Clear(); }

protected:
    MenuListStorage m_list;  // +0x00 (0x10B)
    int m_flag;              // +0x10
    int m_pad14;             // +0x14
};

struct MenuSub5E0 {
    ~MenuSub5E0();  // sub_140677d20
};

class MenuObj5E8 {
public:
    virtual ~MenuObj5E8() {}
    void Finalize();  // sub_140660fb0
};

struct MenuSub5B0 {
    ~MenuSub5B0();  // sub_14065b120
};

class MenuRefObj {
public:
    virtual void Release() = 0;  // [0] +0x00 (no edx=1)
};

struct MenuSub630 {
    ~MenuSub630();  // sub_1408d44b0
};

class Main : public MenuListenerList, public XG::Singleton<Main> {
public:
    virtual ~Main();

private:
    void CleanupBootAndCamera();  // 0x140668790

    unsigned char m_pad020[0x0c];                // +0x020
    int m_unk2c;                                 // +0x02c
    unsigned char m_pad030[0x158];               // +0x030
    Battle::CharacterFileTable m_chara_files188; // +0x188 (0x20B)
    Common::SceneResourceManager m_scene_res;    // +0x1a8 (0x408B)
    std::vector<MenuSub5B0*> m_vec5b0;           // +0x5b0 (0x18B)
    unsigned char m_pad5c8[0x18];                // +0x5c8
    MenuSub5E0* m_sub5e0;                        // +0x5e0
    MenuObj5E8* m_obj5e8;                        // +0x5e8
    void* m_listener5f0;                         // +0x5f0
    void* m_listener5f8;                         // +0x5f8
    unsigned char m_pad600[0x30];                // +0x600
    MenuSub630* m_sub630;                        // +0x630
    Battle::CharacterFileTable m_chara_files638; // +0x638 (0x20B)
    MenuRefObj* m_ref658;                        // +0x658
    MenuRefObj* m_ref660;                        // +0x660
    unsigned char m_pad668[0x08];                // +0x668
    XG::Monitor m_monitor;                       // +0x670
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
