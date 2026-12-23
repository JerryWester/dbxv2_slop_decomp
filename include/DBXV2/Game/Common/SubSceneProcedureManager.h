#pragma once
#include <cstddef>
#include "XG/Singleton.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Common {

// The functions that draw the parts of a scene, by the number of the part
// (vtable 0x140fa3690). A scene sets its own ones, CmnDemoRender exchanges some
// of them for a while. Class name from RTTI; GUESS: all other names.
class SubSceneProcedureManager : public Singleton<SubSceneProcedureManager> {
public:
    typedef void (*Procedure)(Eva::EmDrawContext* context);
    enum { PROCEDURE_NUM = 20 };

    SubSceneProcedureManager();
    virtual ~SubSceneProcedureManager() {}

    Procedure Get(int index) const;
    void Clear();
    void Set(int index, Procedure procedure);

private:
    struct Entry {
        Procedure procedure;
        int index;  // written by Set, never read here
    };

    Entry m_entries[PROCEDURE_NUM];  // +0x08
};
static_assert(sizeof(SubSceneProcedureManager) == 0x148, "last entry written at +0x138");

}  // namespace Common
}  // namespace Game
}  // namespace XG
