#include "Game/Common/TtlFigureAction.h"
#include "XG/Heap.h"

// The target keeps the allocation helper as a separate function (0x14003de60).
extern template void* std::_Allocate<std::_New_alignof<XG::Game::Common::TtlFigureAction::SingleProc>,
                                     std::_Default_allocate_traits, 0>(size_t);

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(TtlFigureAction::SingleProc) == 0x90, "vector element size");
static_assert(sizeof(TtlFigureAction) == 0x20, "allocation size");
static_assert(sizeof(TtlFigureAction::Table) == 0x330, "guard variable follows the table");

TtlFigureAction* TtlFigureAction::s_instance;

TtlFigureAction::Table::Table() {}

void TtlFigureAction::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = new (nullptr, -1, nullptr) TtlFigureAction();
}

void TtlFigureAction::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

float TtlFigureAction::SingleProc::EaseOutBounce(float t) {
    if (t < 1.0f / 2.75f) {
        return 7.5625f * t * t;
    } else if (t < 2.0f / 2.75f) {
        t -= 1.5f / 2.75f;
        return 7.5625f * t * t + 0.75f;
    } else if (t < 2.5f / 2.75f) {
        t -= 2.25f / 2.75f;
        return 7.5625f * t * t + 0.9375f;
    }
    t -= 2.625f / 2.75f;
    return 7.5625f * t * t + 0.984375f;
}

const TtlFigureAction::Table& TtlFigureAction::SingleProc::GetTable() {
    static const Table s_table;
    return s_table;
}

TtlFigureAction* TtlFigureAction::GetInstance() {
    if (s_instance == nullptr) s_instance = new (nullptr, -1, nullptr) TtlFigureAction();
    return s_instance;
}

// Makes one procedure for each character that can be a figure.
void TtlFigureAction::Setup() {
    m_procs.clear();
    const int figures[] = {1, 2, 3, 4, 5, 7, 8, 9, 10, 11};
    for (const int& figure : figures) {
        m_procs.emplace_back();
        m_procs.back().m_figure = figure;
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
