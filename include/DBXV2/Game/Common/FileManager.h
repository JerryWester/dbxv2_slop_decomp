#pragma once
#include "Game/Common/BindPathInfoList.h"
#include "Game/Common/Binder.h"
#include "ao/CProcBase.h"

namespace XG { namespace Game { namespace Common {

// Binds the game's data archives at start, one step per frame (RTTI, vtable
// 0x140fa8e68). GUESS: method and member names.
class FileManager : public ao::CProc<FileManager> {
public:
    static void CreateInstance();        // 0x1402dc500
    static void DestroyInstance();       // 0x1402dc620
    static FileManager* GetInstance();   // 0x1402dc650

    FileManager() { Clear(); }
    ~FileManager() override { Clear(); }  // ??_G 0x1402dc450

    void Start();                        // 0x1402dc6f0
    void Update();                       // 0x1402dc920
    // Two later steps of the start-up that have nothing left to do.
    void StartStep74();                  // 0x1402dc660
    void StartStep70();                  // 0x1402dc7b0

private:
    void StateBound(int);                // 0x1402dc840
    void StateBinding(int);              // 0x1402dc890

    void Clear() {
        m_binder.Finalize();
        m_started = 0;
        m_binding = 0;
        m_bound = 0;
        m_unknown6c = 0;
        m_unknown70 = 0;
        m_unknown74 = 0;
        m_paths.Clear();
    }

    static FileManager* s_instance;      // 0x141582ec0

    int m_started;                       // +0x60
    int m_binding;                       // +0x64
    int m_bound;                         // +0x68
    int m_unknown6c;
    int m_unknown70;
    int m_unknown74;
    BindPathInfoList m_paths;            // +0x78
    Binder m_binder;                     // +0x1fc8
};
static_assert(sizeof(FileManager) == 0x1fe8, "allocation size");

}}}  // namespace XG::Game::Common
