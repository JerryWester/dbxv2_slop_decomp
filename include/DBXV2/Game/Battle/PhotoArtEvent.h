#pragma once
#include "Job/Helper.h"
#include "XG/Monitor.h"
#include "XG/Timer.h"
#include <vector>

namespace XG {
namespace Game {
namespace Battle {
class PhotoArtOwned {
public:
    virtual ~PhotoArtOwned();
};

// GUESS: collection name. The caller observes three SDK-vector pointers and
// an out-of-line cleanup before freeing the24-byte allocation. This access
// view does not establish the original nominal wrapper/template identity.
class PhotoArtCollection {
public:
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

    unsigned char m_unknown20[0x68];
    Job::HandlePrefix* m_jobs88[2];
    unsigned char m_unknown98[0x78];
    std::vector<int> m_indices110;
    unsigned char m_unknown128[8];
    void* m_sound130;
    unsigned char m_unknown138[0x10];
    Monitor m_monitor148;
    unsigned char m_unknown170[0x20];
    PhotoArtCollection* m_owned190;
    unsigned char m_unknown198[0x20];
    Timer m_timer1b8;
    void* m_sound1e0;
};
}  // namespace Battle
}  // namespace Game
}  // namespace XG
