#pragma once
#include "Job/Helper.h"
#include "Game/Battle/CharacterFileTable.h"
#include "XG/Monitor.h"
#include "XG/Timer.h"
#include "render_pass_x64/XG/SingletonObj.h"
#include <vector>

namespace XG {
namespace Game {
// The photo-data singleton the event registers (ctor sub_1407b1e60, 0xb8 bytes).
class PhotoData {
public:
    PhotoData();
    ~PhotoData();
private:
    unsigned char m_opaque[0xb8];
};

namespace Battle {
// The owned entries are SingletonObj holders (RTTI of the constructor's
// SingletonObj<PhotoData> at vtable 0x140f83140); deletion is virtual.
using PhotoArtOwned = SingletonObjBase;

// GUESS: collection name. A 24-byte SDK vector that reserves on construction
// (sub_1400419c0) and is torn down by an out-of-line cleanup, like the
// render-pass SingletonObjList.
class PhotoArtCollection {
public:
    explicit PhotoArtCollection(std::size_t capacity) { items.reserve(capacity); }
    ~PhotoArtCollection();
    std::vector<PhotoArtOwned*> items;
};

// Only the accessed lifetime prefix is represented; complete allocation size,
// callback records and the constructor's remaining dependencies are unrecovered.
class PhotoArtEvent : public Job::Helper {
public:
    PhotoArtEvent();
    virtual ~PhotoArtEvent();
private:
    void sub_14018ca70();  // GUESS: member cleanup name; implementation external.

    void* m_ptr20;
    void* m_ptr28;
    void* m_ptr30;
    void* m_ptr38;
    void* m_ptr40;
    int m_value48;
    int m_value4c;
    int m_value50;
    int m_value54;
    int m_value58;
    int m_value5c;
    int m_value60;
    int m_value64;
    int m_value68;
    int m_value6c;
    int m_value70;
    int m_value74;
    int m_value78;
    int m_value7c;
    void* m_ptr80;
    Job::HandlePrefix* m_jobs88[2];
    void* m_ptr98;
    void* m_ptra0;
    void* m_ptra8;
    int m_valueb0;
    int m_valueb4;
    int m_valueb8;
    int m_valuebc;
    int m_valuec0;
    int m_valuec4;
    int m_valuec8;
    CharacterFileTable* m_files0d0;  // owned; cleared then deleted by sub_14018ca70
    void* m_ptr0d8;
    void* m_ptr0e0;
    void* m_ptr0e8;
    void* m_ptr0f0;
    int m_value0f8;
    int m_value0fc;
    int m_value100;
    PhotoArtOwned* m_owned108;
    std::vector<int> m_indices110;
    int m_value128;
    void* m_sound130;
    void* m_ptr138;
    int m_value140;
    Monitor m_monitor148;
    void* m_ptr170;
    void* m_ptr178;
    int m_value180;
    int m_value184;
    int m_value188;
    int m_value18c;
    PhotoArtCollection* m_owned190;
    PhotoArtOwned* m_owned198;
    PhotoArtOwned* m_owned1a0;
    PhotoArtOwned* m_owned1a8;
    PhotoArtOwned* m_owned1b0;
    Timer m_timer1b8;
    void* m_sound1e0;
};
}  // namespace Battle
}  // namespace Game
}  // namespace XG
