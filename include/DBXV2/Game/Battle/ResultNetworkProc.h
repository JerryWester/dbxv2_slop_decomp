#pragma once
#include <string>
#include <vector>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// Element of ResultNetworkPayload::m_vec30 (0x28 bytes; std::string + 8B).
// GUESS: names.
struct ResultNetworkItem28 {
    std::string m_str00;  // +0x00
    int m_value20;        // +0x20
    int m_value24;        // +0x24
};
static_assert(sizeof(ResultNetworkItem28) == 0x28, "ResultNetworkItem28 size");

// Request payload built by sub_140235140 and submitted via slot 52 (+0x1a0).
// GUESS: names.
struct ResultNetworkPayload {
    unsigned char m_data00[0x18];              // +0x00
    std::vector<int> m_vec18;                  // +0x18
    std::vector<ResultNetworkItem28> m_vec30;  // +0x30
};
static_assert(sizeof(ResultNetworkPayload) == 0x48, "ResultNetworkPayload size");

// RTTI ResultNetworkProc (vtable 0x140f95cc0, 1 slot, 0x10 bytes):
// drives the 3-state battle result network submission flow (1: build & send
// payload, 2: wait for completion, 3: fetch response and trigger post-result
// callbacks). GUESS: method and field names.
class ResultNetworkProc {
public:
    ResultNetworkProc();             // 0x1402319c0
    virtual ~ResultNetworkProc() {}  // deleting 0x140231ac0

    void Update();                   // 0x140231b10

    unsigned int m_flags08;  // +0x08 (bit 0/1/2 set as states 1/2/3 complete)
    int m_state0c;           // +0x0c (0 idle, 1 send, 2 wait, 3 recv)
};
static_assert(sizeof(ResultNetworkProc) == 0x10, "ResultNetworkProc size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
