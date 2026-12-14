#pragma once
#include <vector>

namespace XG { namespace Game { namespace Battle {

// Loader for data/system/allstar_buff_setting.abf; original class name assumed.
// Methods below retain observed caller ABIs; provider implementation is external.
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
    void Func091A40(int id, std::vector<unsigned short>* values);
private:
    unsigned char m_data00[0x40];
};

}}}
