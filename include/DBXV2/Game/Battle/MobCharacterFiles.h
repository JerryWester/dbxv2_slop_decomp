#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva {
struct EAN_HEADER;
}
namespace Game {
namespace Common {
struct CharaResourceParam;
struct CharaResourceBase;
}
namespace Battle {

struct MobBcsFile;
struct MobCommandTable;

// The files of a fighter, and in g_mob_files the ones all of them share (GUESS: names).
class MobCharacterFiles {
public:
    // Where a kind of file starts in the table.
    enum FileSlot {
        SLOT_CAMERA = 0,         // CMN, one for menus, the fighter's own
        SLOT_CAMERA_MOTION = 1,
        SLOT_CAMERA_TITLE = 2,
        SLOT_CAMERA_OWN = 3,
        SLOT_BAC = 0x23,         // actions
        SLOT_BCM = 0x31,         // commands
        SLOT_BDM = 0x3b,         // hits
        SLOT_FILE_46 = 0x46,
        SLOT_FILE_48 = 0x48,
        SLOT_FPF = 0x52,
        SLOT_AIC = 0x53,
        SLOT_BODY_BAC = 0x54,    // of the body a created character has
        SLOT_COUNT = 0x55,
    };
    enum {
        kMotions = 0x63,
        kCameras = SLOT_BAC,
        kActionFiles = 14,
        kCommandFiles = 10,
        kHitFiles = 11,
        kFiles48 = 10,
    };

    explicit MobCharacterFiles(int kind);  // 0x140113ba0
    ~MobCharacterFiles();                  // 0x140113c50

    void Update();                               // 0x140113cc0
    void* GetFile46();                           // 0x140113d20
    void* GetAic();                              // 0x140113d30
    void* GetActions(int index);                 // 0x140113d40
    const Eva::EAN_HEADER* GetFile(int slot);    // 0x140113d60
    void* GetShape();                            // 0x140113d70
    const MobCommandTable* GetCommands(int index);  // 0x140113d80
    void* GetHits(int index);                    // 0x140113d90
    void* GetBodyActions();                      // 0x140113db0
    void* GetFile48(int index);                  // 0x140113df0
    void Load(const Common::CharaResourceParam* setup, int noTitle);  // 0x140113e00
    void LoadActions(int index, const char* path);   // 0x140114a90
    void LoadMotion(int index, const char* path);    // 0x140114ae0
    void LoadCamera(int slot, const char* path);     // 0x140114b20
    void LoadCommands(int index, const char* path);  // 0x140114b70
    void LoadHits(int index, const char* path);      // 0x140114bc0
    void LoadFile48(int index, const char* path);    // 0x140114c10
    void Release();                              // 0x140114c60
    void ResetActions(int index);                // 0x140114c90
    void ResetMotion(int index);                 // 0x140114ca0
    void ResetFile(int slot);                    // 0x140114cb0
    void ResetCommands(int index);               // 0x140114cc0
    void ResetFile48(int index);                 // 0x140114cd0
    void ReleaseModel();                         // 0x140114ce0
    void Prepare();                              // 0x140114cf0

    MobBcsFile* GetBcs() const { return reinterpret_cast<MobBcsFile*>(m_resource00); }
    static void operator delete(void* p) { XG::HeapFree(p); }

private:
    const void* GetInline(int slot) const;        // inlined
    void ResetInline(int slot);                   // inlined
    void ReleaseInline();                         // inlined
    void SetMotion(int index, const char* path);  // inlined
    void SetFile(int slot, const char* path);     // inlined
    void SetAic(const char* path);                // inlined

    Common::CharaResourceBase* m_resource00;  // model and motions
    CharacterFileTable m_table08;
    int m_state28;  // 1 loading, 2 ready
    int m_owns2c;   // deletes the resource
    XG::Monitor m_monitor30;
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG

extern XG::Game::Battle::MobCharacterFiles* g_mob_files;  // dat_141568238
