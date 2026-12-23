#pragma once
#include "Game/Common/IFileHandle.h"
#include "XG/Singleton.h"
#include <vector>

namespace XG { namespace Game {

// Holds the files that stay loaded for the whole run and hands out their
// contents (RTTI, vtable 0x1411196b0). Every getter returns null until its file
// is there. GUESS: method and member names; tables are named after their users.
class SystemResourceManager : public Singleton<SystemResourceManager> {
public:
    SystemResourceManager();                  // 0x14086a3d0
    virtual ~SystemResourceManager();         // ??_G 0x14086a490

    void Release();                           // 0x14086a500

    const void* GetFile1() const;             // 0x14086a780
    const void* GetSkillCameraTable() const;  // 0x14086a920
    const void* GetFile3() const;             // 0x14086a6f0
    const void* GetCostumeTable() const;      // 0x14086a7d0, also body sizes
    const void* GetFile5() const;             // 0x14086a870
    const void* GetBodyActionTable() const;   // 0x14086ad20
    const void* GetFile7() const;             // 0x14086a820
    const void* GetFile8(int kind) const;     // 0x14086a8c0, the next file for kind 12
    const void* GetLargeCharaTable() const;   // 0x14086acd0
    const void* GetCharaFile(int kind) const;  // 0x14086aa60, 14 kinds
    const void* GetFile25() const;            // 0x14086ac30
    const void* GetFile26() const;            // 0x14086ac80
    const void* GetFile27(int kind) const;    // 0x14086ad70, 6 kinds
    const void* GetFile33() const;            // 0x14086a9c0
    const void* GetFile34() const;            // 0x14086aa10

private:
    enum { FILE_COUNT = 36 };

    int GetFileCount() const { return static_cast<int>(m_files.size()); }
    const void* GetData(int index) const {    // 0x14086a970
        if (static_cast<unsigned int>(index) < static_cast<unsigned int>(GetFileCount()) &&
            m_files.at(index) != nullptr) {
            return m_files.at(index)->GetData();
        }
        return nullptr;
    }

    std::vector<Common::IFileHandle*> m_files;  // +0x08
};
static_assert(sizeof(SystemResourceManager) == 0x20, "allocation size");

}}  // namespace XG::Game
