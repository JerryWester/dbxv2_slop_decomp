#pragma once
#include <cstring>
#include <vector>
#include "Job/Helper.h"

namespace XG {
namespace Game {
namespace Common {
struct CharaDataFile;
class ModelPartResource;
}  // namespace Common
namespace Menu {

// The parts of the body that a menu tries on a figure. Each of the ten keeps
// the part that is shown and loads another one beside it.
// Name from the RTTI of its job functor. GUESS: all other names.
class CharacterPart : public Job::Helper {
public:
    CharacterPart();  // 0x14065eba0
    ~CharacterPart();  // 0x14065ec10, not read

    // The part of a costume if it is loaded and was not taken yet.
    Common::ModelPartResource* Take(int part, int costume);  // 0x14065ec40
    void ResetTaken(int part);                               // 0x14065ecf0
    void Release();                                          // 0x14065ed10
    void Create(int is_updated);                             // 0x14065ee60
    int IsReady(int part);                                   // 0x14065ef50
    int Load(int part, int costume, int quality);            // 0x14065efd0, 1 if it is requested
    void SetData(const Common::CharaDataFile* data);         // 0x14065f170

private:
    enum { PART_NUM = 10, SLOT_NUM = 2 };
    enum { QUALITY_NO_ARMS = 1 << 3 };  // GUESS: parts 1 to 4 are not loaded

    struct Entry {
        Entry() : m_taken18(-1) {
            std::memset(m_resources00, 0, sizeof(m_resources00));
            std::memset(m_costumes10, -1, sizeof(m_costumes10));
        }
        void Release();

        Common::ModelPartResource* m_resources00[SLOT_NUM];  // +0x00 owned
        int m_costumes10[SLOT_NUM];                          // +0x10, -1 for none
        int m_taken18;                                       // +0x18 slot of the part that is shown, -1 for none
    };
    static_assert(sizeof(Entry) == 0x20, "element of the vector");

    void Update(Job::HandlePrefix* job);  // 0x14065f260, section 2

    const Common::CharaDataFile* m_data18;  // +0x18 the costume file
    std::vector<Entry> m_entries20;         // +0x20
    Job::HandlePrefix* m_job38;             // +0x38
};
static_assert(sizeof(CharacterPart) == 0x40, "allocated by Character");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
