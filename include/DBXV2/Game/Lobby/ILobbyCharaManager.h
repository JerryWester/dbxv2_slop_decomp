#pragma once
#include <list>
#include <unordered_map>
#include <vector>
#include "XG/Monitor.h"
#include "Game/Lobby/CDataManager.h"
#include "Game/Lobby/ILobbyNpc.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: name. What m_vec40 owns; not reviewed, freed without a destructor.
struct LobbyCharaOwned40 {
    int m_unk00;
};
// GUESS: name. The values of two of the maps, not reviewed.
struct LobbyCharaMapped;

// GUESS: 16-byte element of the +0x28 vector (sub_14006f480 is its
// out-of-line destructor, sub_14026c3c0 its _Reallocate_exactly).
struct LobbyEntry16 {
    int m_order;           // GUESS: what is drawn first
    ILobbyChara* m_chara;  // +0x08
};
// GUESS: name. A character of one detail level.
struct LobbyCharaRank {
    LobbyCharaRank() : m_rank(0.0f), m_chara(nullptr) {}

    float m_rank;          // the higher ones come first
    ILobbyChara* m_chara;  // +0x08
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

    void UpdateDetailLevels();              // 0x140497ee0 GUESS: name
    int sub_140497950(ILobbyChara* chara);  // 0x140497950 adds a character: its id, -1 without room
    // Folded with other classes, not reviewed. GUESS: ids of m_codes470.
    int sub_1401088d0();                    // 0x1401088d0
    int sub_1401088e0();                    // 0x1401088e0
    int sub_140498be0();                    // 0x140498be0
    int sub_140499410();                    // 0x140499410
    void sub_140498820();                   // 0x140498820
    ILobbyChara* sub_140498bd0();           // 0x140498bd0 number 33 of m_charas
    ILobbyChara* sub_140498c20(unsigned int index);   // 0x140498c20
    int sub_140498e30(const int& id, int kind);           // 0x140498e30 a number of m_charas
    LobbyCharaMapped* sub_140498f20(const int& id);                   // 0x140498f20, without one that of 0
    LobbyCharaMapped* sub_140498fc0(const int& id);                   // 0x140498fc0, without one that of 0
    void sub_140499070();                                 // 0x140499070 looks up the five codes
    // Whether a list has the id of the data.
    int sub_140499360(const ILobbyCharaData* data);       // 0x140499360
    int sub_1404993a0() const;                            // 0x1404993a0
    int sub_1404993b0(const int& id);                     // 0x1404993b0
    int sub_1404993e0(const ILobbyCharaData* data);       // 0x1404993e0
    int sub_140499420(const int& id);                     // 0x140499420
    int sub_140499490(const ILobbyCharaData* data);       // 0x140499490
    void sub_1404994e0(int value);                        // 0x1404994e0 for all characters
    void sub_140499560();                                 // 0x140499560 drops the resources
    void sub_1404997e0();                                 // 0x1404997e0
    void sub_1404998d0(int value);                        // 0x1404998d0
    void sub_1404998f0();                                 // 0x1404998f0

    Utility::CDataManager<ILobbyChara> m_data_mgr;  // +0x08..+0x27
    std::vector<LobbyEntry16> m_vec28;              // +0x28..+0x3f
    std::vector<LobbyCharaOwned40*> m_vec40;        // +0x40..+0x57
    std::unordered_map<int, LobbyCharaMapped*> m_map58;  // +0x58..+0x97, values not owned here
    std::unordered_map<int, LobbyCharaMapped*> m_map98;  // +0x98..+0xd7, values not owned here
    std::unordered_map<int, int> m_mapd8;           // +0xd8..+0x117
    std::unordered_map<int, unsigned int> m_map118;          // +0x118..+0x157, GUESS: the value
    ILobbyChara* m_charas[75];                      // +0x158..+0x3af
    std::vector<int> m_vec3b0;                      // +0x3b0..+0x3c7
    std::vector<int> m_vec3c8;                      // +0x3c8..+0x3df
    std::vector<int> m_vec3e0;                      // +0x3e0..+0x3f7
    std::vector<int> m_vec3f8;                      // +0x3f8..+0x40f
    std::vector<int> m_vec410;                      // +0x410..+0x427
    std::vector<int> m_vec428;                      // +0x428..+0x43f
    std::vector<int> m_vec440;                      // +0x440..+0x457
    std::vector<int> m_vec458;                      // +0x458..+0x46f
    int m_codes470[5];                              // +0x470..+0x483 ids of HST, GHM, BRL, SCR and BRL
    unsigned short m_rankCounts484[4];              // +0x484 the sizes of m_ranks4a0
    float m_unk48c;                                 // +0x48c
    float m_unk490;                                 // +0x490
    int m_unk494;                                   // +0x494
    bool m_unk498;                                  // +0x498
    std::vector<LobbyCharaRank> m_ranks4a0[4];      // +0x4a0..+0x4ff by detail level
    std::vector<ILobbyChara*> m_vec500;             // +0x500..+0x517 the characters without another one at the same place
    int m_unk518;                                   // +0x518 set when +0x51c changes
    int m_unk51c;                                   // +0x51c
    XG::Monitor m_monitor;                          // +0x520..+0x547
    int m_unk548;                                   // +0x548
    unsigned char m_pad54c[0x4];                    // +0x54c..+0x54f by RTTI: the next base starts at +0x550
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
