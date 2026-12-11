#pragma once
#include <list>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "Eva/EmMath.h"

// Listener lists free their nodes through the shared out-of-line
// std::list<void*> destructor (sub_140046b10).
namespace std {
extern template list<void*>::~list();
}

namespace XG {
namespace Job {
struct QueuePrefix;
struct HandlePrefix;
}
namespace Game {

namespace Common {

struct SceneResourceManager {
    SceneResourceManager();   // 0x1402a9bd0
    ~SceneResourceManager();  // 0x1402a9c10
    unsigned char m_data[0x408];
};

}  // namespace Common

namespace Menu {

class MenuListenerList {
public:
    MenuListenerList() : m_flag(1) {}
    void Remove(void* listener);  // sub_140153c00
    void Clear();                 // sub_140153b80
    ~MenuListenerList() { Clear(); }

    // Allocates a Functor<T> for owner/callback, submits it to the queue and
    // tracks the returned job. It is out of line per receiver type
    // (RoomControl: 0x1405cf770) and defined next to its users.
    template <class T>
    Job::HandlePrefix* AddJob(Job::QueuePrefix* queue, T* owner,
                              void (T::*callback)(Job::HandlePrefix*), void* arg);
    template <class T>
    inline Job::HandlePrefix* AddJobImpl(Job::QueuePrefix* queue, T* owner,
                                         void (T::*callback)(Job::HandlePrefix*), void* arg);

protected:
    // +0x00 (0x10B; _Buynode0 sub_140047200, ~list sub_140046b10). Job handles:
    // AddJob<T> passes the job by address straight to push_back (no void*
    // conversion temp), and Clear sub_140153b80 is also Job::Helper::Clear.
    std::list<Job::HandlePrefix*> m_list;
    int m_flag;              // +0x10
    int m_pad14;             // +0x14
};

struct MenuSub5E0 {
    MenuSub5E0();   // sub_140677ca0 (0x670 bytes)
    ~MenuSub5E0();  // sub_140677d20
    unsigned char m_data[0x670];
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

// GUESS: names. Twenty words at Main+0xe0, cleared by a loop in their
// constructor (retail: an 8x-unrolled loop of two iterations plus four).
struct MenuSlotTable {
    MenuSlotTable() {
        for (int i = 0; i < 20; ++i) m_ptrs[i] = nullptr;
    }
    void* m_ptrs[20];
};

class Main : public MenuListenerList, public XG::Singleton<Main> {
public:
    Main();
    virtual ~Main();

private:
    void CleanupBootAndCamera();  // 0x140668790

    void* m_unk20;                               // +0x020
    int m_unk28;                                 // +0x028
    int m_unk2c;                                 // +0x02c
    int m_unk30;                                 // +0x030
    int m_unk34;                                 // +0x034
    int m_unk38;                                 // +0x038
    int m_unk3c;                                 // +0x03c
    int m_unk40;                                 // +0x040
    int m_pad44;                                 // +0x044
    void* m_unk48;                               // +0x048
    void* m_unk50;                               // +0x050
    void* m_unk58;                               // +0x058
    int m_unk60;                                 // +0x060
    int m_pad64;                                 // +0x064
    void* m_unk68;                               // +0x068
    void* m_unk70;
    void* m_unk78;
    void* m_unk80;
    void* m_unk88;
    void* m_unk90;
    void* m_unk98;
    void* m_unka0;
    void* m_unka8;
    void* m_unkb0;
    float m_unkb8;                               // +0x0b8
    int m_unkbc;                                 // +0x0bc
    void* m_unkc0;                               // +0x0c0
    int m_unkc8;                                 // +0x0c8
    unsigned char m_padcc[0x14];                 // +0x0cc
    MenuSlotTable m_slotse0;                     // +0x0e0
    void* m_unk180;                              // +0x180
    Battle::CharacterFileTable m_chara_files188; // +0x188 (0x20B)
    Common::SceneResourceManager m_scene_res;    // +0x1a8 (0x408B)
    std::vector<MenuSub5B0*> m_vec5b0;           // +0x5b0 (0x18B)
    int m_unk5c8;                                // +0x5c8
    int m_pad5cc;                                // +0x5cc
    void* m_unk5d0;                              // +0x5d0
    void* m_unk5d8;                              // +0x5d8
    MenuSub5E0* m_sub5e0;                        // +0x5e0
    MenuObj5E8* m_obj5e8;                        // +0x5e8
    void* m_listener5f0;                         // +0x5f0
    void* m_listener5f8;                         // +0x5f8
    Eva::EmVector m_vec600;                      // +0x600
    Eva::EmVector m_vec610;                      // +0x610
    void* m_unk620;                              // +0x620
    void* m_unk628;                              // +0x628
    MenuSub630* m_sub630;                        // +0x630
    Battle::CharacterFileTable m_chara_files638; // +0x638 (0x20B)
    MenuRefObj* m_ref658;                        // +0x658
    MenuRefObj* m_ref660;                        // +0x660
    void* m_unk668;                              // +0x668
    XG::Monitor m_monitor;                       // +0x670
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
