#pragma once
#include <vector>
#include "Eva/EmRandom.h"
#include "Game/Battle/CharacterFileTable.h"

namespace XG { namespace Game { namespace Battle {

class AllstarBuff;

// Loader for data/system/allstar_buff_setting.abf; original class name assumed.
// The owned buff classes' complete layouts and this constructor remain external.
class AllstarBuffSetting {
public:
    AllstarBuffSetting();   // 0x1400913b0
    ~AllstarBuffSetting();  // 0x140091520
    int IsLoaded();         // 0x1400919f0
    void Load();            // 0x140091a00
    void Func091580(int id);
    void Func091600();
    float Func091950(int index);
    float Func0919C0(int index);
    int Func091A40(int id, std::vector<unsigned short>* values);
private:
    AllstarBuff* m_add00;
    AllstarBuff* m_mul08;
    CharacterFileTable m_files10;
    Eva::EmRandom m_random30;
};

}}}
