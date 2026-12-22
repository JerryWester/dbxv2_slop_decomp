#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

// One bind of a CPK archive or a directory to a CRI file system binder
// (vtable 0x140fa8ed0). GUESS: method and member names.
class FileBind {
public:
    FileBind();
    virtual ~FileBind();

    void Start();                // binds and sets the priority
    const char* GetPath() const;
    int IsCompleted() const;
    int IsBinding() const;       // started, neither completed nor failed
    int IsFailed() const;
    int IsIdle() const;          // neither binding nor completed
    void Setup(void* binder, const char* path, int type, int priority);
    void Clear();
    void Update();               // polls the status of the bind

private:
    void* m_binder;       // +0x08, CriFsBinderHn
    unsigned int m_id;    // +0x10, CriFsBindId
    char m_path[0x100];   // +0x14
    int m_type;           // +0x114, 0: CPK, others: directory, 3 when cleared
    int m_priority;       // +0x118
    int m_completed;      // +0x11c
    int m_failed;         // +0x120
};
static_assert(sizeof(FileBind) == 0x128, "last member at +0x120");

}  // namespace Common
}  // namespace Game
}  // namespace XG
