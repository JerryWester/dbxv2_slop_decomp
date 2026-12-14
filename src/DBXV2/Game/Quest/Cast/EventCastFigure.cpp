#include "Game/Quest/Cast/EventCastFigure.h"

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

// GUESS: a figure target slot of the quest statistics: written with the
// reporting cast's player index.
struct CastFigureTarget {
    unsigned char m_unknown0000[0x2300];
    int m_player2300;
};

EventCastFigure::EventCastFigure() : m_value470(-1) {
    m_state358 = 3;
}

// Defined inline next to the vtable: the deleting destructor expands it, the
// figure master's calls it out of line.
inline EventCastFigure::~EventCastFigure() {}

void EventCastFigure::vf53(int which) {
    CastDamage* stats = g_14157f958;
    if (stats != nullptr && which >= 0 && which <= 2) {
        stats->Record53(GetPlayerIndex(), which);
    }
    EventCast::vf53(which);
}

void EventCastFigure::vf44(int value, float time, int extra) {
    CastDamage* stats = g_14157f958;
    if (stats != nullptr) {
        stats->Record44(GetPlayerIndex(), value);
    }
    EventCast::vf44(value, time, extra);
}

void EventCastFigure::vf46(int which) {
    CastDamage* stats = g_14157f958;
    if (stats != nullptr && which >= 0 && which <= 2) {
        stats->Record46(GetPlayerIndex(), which);
    }
    EventCast::vf46(which);
}

void EventCastFigure::vf06(void* target, void* source) {
    if (target != nullptr && source != nullptr) {
        static_cast<CastFigureTarget*>(target)->m_player2300 = GetPlayerIndex();
        m_flags2f8.b0 = 1;
    }
}

void EventCastFigure::vf54(int which, int extra) {
    CastDamage* stats = g_14157f958;
    if (stats != nullptr && which >= 0 && which <= 1) {
        switch (which) {
        case 0:
            stats->Record54Start(GetPlayerIndex());
            break;
        case 1:
            stats->Record54Done(GetPlayerIndex());
            break;
        }
    }
    EventCast::vf54(which, extra);
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
