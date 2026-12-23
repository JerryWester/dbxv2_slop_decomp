#pragma once
#include <list>
#include <vector>
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "Game/Lobby/ILobbyNpc.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace Utility {

// Slot table: m_items[id] holds the object for an id, m_ids[0..m_count) lists the
// live ids in insertion order. Every accessor is inlined into the owner's virtuals.
template <class T>
class CDataManager {
public:
    virtual ~CDataManager() { Release(); }

    void Release() {
        if (m_items) {
            delete[] m_items;
            m_items = nullptr;
        }
        if (m_ids) {
            delete[] m_ids;
            m_ids = nullptr;
        }
        m_capacity = 0;
        m_count = 0;
    }

    void Initialize(unsigned int capacity) {
        if (m_items) {
            delete[] m_items;
            m_items = nullptr;
        }
        if (m_ids) {
            delete[] m_ids;
            m_ids = nullptr;
        }
        m_count = 0;
        m_capacity = capacity;
        m_ids = XG_NEW unsigned int[m_capacity];
        m_items = XG_NEW T*[m_capacity];
        Clear();
    }

    void Clear() {
        for (unsigned int i = 0; i < m_capacity; ++i) {
            m_ids[i] = -1;
            m_items[i] = nullptr;
        }
        m_count = 0;
    }

    int IsValid() const { return m_capacity > 0; }
    unsigned int GetCapacity() const { return m_capacity; }
    unsigned int GetCount() const { return m_count; }

    int GetId(unsigned int index) const {
        if (index < m_count) {
            return m_ids[index];
        }
        return -1;
    }

    int IsExist(unsigned int id) const {
        if (m_items != nullptr && id < m_capacity && m_items[id] != nullptr) {
            return 1;
        }
        return 0;
    }

    T* Get(unsigned int id) const {
        if (id != -1 && m_items != nullptr && id < m_capacity && m_items[id] != nullptr) {
            return m_items[id];
        }
        return nullptr;
    }

    void Remove(unsigned int id) {
        if (m_items != nullptr && id < m_capacity && m_items[id] != nullptr) {
            m_items[id] = nullptr;
            for (unsigned int i = 0; i < m_count; ++i) {
                if (m_ids[i] == id) {
                    for (unsigned int j = i + 1; j < m_count; ++j) {
                        m_ids[j - 1] = m_ids[j];
                    }
                    break;
                }
            }
            --m_count;
        }
    }

    unsigned int m_capacity;  // +0x08 (parent +0x10)
    unsigned int m_count;     // +0x0c (parent +0x14)
    unsigned int* m_ids;             // +0x10 (parent +0x18)
    T** m_items;              // +0x18 (parent +0x20)
};

}  // namespace Utility

// Opaque STL container destructors (out-of-line in retail DBXV2):
//   sub_14003e8b0 (vector<T*> body, also the _Vec of each hash map),
//   sub_140046b10 (hash-map _List).
struct LobbyContainer20 {
    ~LobbyContainer20();
    unsigned char m_data[0x20];
};

struct LobbyContainer10 {
    ~LobbyContainer10();
    unsigned char m_data[0x10];
};

// GUESS: 16-byte element of the +0x28 and +0x4a0 vectors (sub_14006f480 is
// their out-of-line destructor, sub_14026c3c0 their _Reallocate_exactly).
struct LobbyEntry16 {
    unsigned __int64 m_unk00;
    unsigned __int64 m_unk08;
};

class ILobbyCharaManager {
public:
    ILobbyCharaManager();  // 0x140497220
    virtual ~ILobbyCharaManager();
    virtual void Initialize(unsigned int capacity);               // slot 1
    virtual int IsValid() const;                                  // slot 2
    virtual void vf03();                                          // slot 3
    virtual unsigned int GetCapacity() const;                     // slot 4 (ICF)
    virtual unsigned int GetCount() const;                        // slot 5 (ICF)
    virtual int FindIdByUnk18(int value);                         // slot 6
    virtual int GetId(unsigned int index) const;                  // slot 7 (ICF)
    virtual int FindIdByName(const char* name);                   // slot 8
    virtual int IsExist(unsigned int id) const;                   // slot 9
    virtual ILobbyChara* Get(unsigned int id) const;              // slot 10
    virtual ILobbyChara* GetChara(unsigned int id) const;         // slot 11
    virtual void CollectIdsByKey(int key, std::list<int>* out);   // slot 12
    virtual void Remove(unsigned int id);                         // slot 13
    virtual void Clear();                                         // slot 14
    virtual void RemoveFinished();                                // slot 15
    virtual void vf16(float dt);                                  // slot 16 (ICF)
    virtual void vf17(float dt);                                  // slot 17

    Utility::CDataManager<ILobbyChara> m_data_mgr;  // +0x08..+0x27
    std::vector<LobbyEntry16> m_vec28;              // +0x28..+0x3f
    std::vector<ILobbyChara*> m_vec40;              // +0x40..+0x57
    unsigned char m_pad58[0x8];                     // +0x58..+0x5f
    LobbyContainer10 m_list60;                      // +0x60..+0x6f
    LobbyContainer20 m_str70;                       // +0x70..+0x8f
    unsigned char m_pad90[0x10];                    // +0x90..+0x9f
    LobbyContainer10 m_listA0;                      // +0xa0..+0xaf
    LobbyContainer20 m_strB0;                       // +0xb0..+0xcf
    unsigned char m_padD0[0x10];                    // +0xd0..+0xdf
    LobbyContainer10 m_listE0;                      // +0xe0..+0xef
    LobbyContainer20 m_strF0;                       // +0xf0..+0x10f
    unsigned char m_pad110[0x10];                   // +0x110..+0x11f
    LobbyContainer10 m_list120;                     // +0x120..+0x12f
    LobbyContainer20 m_str130;                      // +0x130..+0x14f
    unsigned char m_pad150[0x8];                    // +0x150..+0x157
    ILobbyChara* m_charas[75];                      // +0x158..+0x3af
    std::vector<int> m_vec3b0;                      // +0x3b0..+0x3c7
    std::vector<int> m_vec3c8;                      // +0x3c8..+0x3df
    std::vector<int> m_vec3e0;                      // +0x3e0..+0x3f7
    std::vector<int> m_vec3f8;                      // +0x3f8..+0x40f
    std::vector<int> m_vec410;                      // +0x410..+0x427
    std::vector<int> m_vec428;                      // +0x428..+0x43f
    std::vector<int> m_vec440;                      // +0x440..+0x457
    std::vector<int> m_vec458;                      // +0x458..+0x46f
    unsigned __int64 m_unk470;                      // +0x470
    unsigned __int64 m_unk478;                      // +0x478
    unsigned int m_unk480;                          // +0x480
    unsigned int m_unk484;                          // +0x484
    unsigned int m_unk488;                          // +0x488
    float m_unk48c;                                 // +0x48c
    float m_unk490;                                 // +0x490
    int m_unk494;                                   // +0x494
    bool m_unk498;                                  // +0x498
    std::vector<LobbyEntry16> m_vec4a0[4];          // +0x4a0..+0x4ff
    std::vector<ILobbyChara*> m_vec500;             // +0x500..+0x517
    unsigned __int64 m_unk518;                      // +0x518
    XG::Monitor m_monitor;                          // +0x520..+0x547
    unsigned char m_pad548[0x8];                    // +0x548..+0x54f by RTTI: the next base starts at +0x550
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
