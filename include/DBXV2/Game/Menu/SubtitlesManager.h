#pragma once
#include "Game/Menu/Subtitles.h"

namespace XG {
namespace Game {
namespace Menu {

// The owner: it starts the subtitles and passes the texts on. Name from RTTI
// (Job::Functor). Only its instance is here.
class SubtitlesManager : public Job::Helper {
public:
    static SubtitlesManager* GetInstance();  // 0x140690f10

private:
    SubtitlesManager() : m_unkA0(0) { m_subtitles18.SetActive(0); }

    Subtitles m_subtitles18;  // +0x18
    int m_unkA0;              // +0xa0
};
static_assert(sizeof(SubtitlesManager) == 0xa8, "bounded by the guard of the instance");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
