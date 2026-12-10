#include "Game/Common/System/CFontManager.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace System {

class FontSystemService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf0a() = 0;
    virtual void vf0b() = 0;
    virtual void vf0c() = 0;
    virtual void vf0d() = 0;
    virtual void vf0e() = 0;
    virtual void vf0f() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf1a() = 0;
    virtual void vf1b() = 0;
    virtual void vf1c() = 0;
    virtual void vf1d() = 0;
    virtual void vf1e() = 0;
    virtual void vf1f() = 0;
    virtual void UnregisterFont(void* font) = 0;  // +0x100
};

extern FontSystemService* sub_140790710();
extern void sub_1402dca50(void* file);

inline void CFontManager::ReleaseCommonFont() {
    m_common_loaded = false;
    if (m_common_font != nullptr) {
        sub_140790710()->UnregisterFont(m_common_font);
        m_common_font = nullptr;
    }
    if (m_common_file != nullptr) {
        sub_1402dca50(m_common_file);
        m_common_file = nullptr;
    }
}

inline void CFontManager::ReleaseFont(unsigned int index) {
    if (m_ref_count[index] != 0) {
        if (--m_ref_count[index] == 0) {
            if (m_fonts[index] != nullptr) {
                sub_140790710()->UnregisterFont(m_fonts[index]);
                m_fonts[index] = nullptr;
            }
            if (m_files[index].p0 != nullptr) {
                sub_1402dca50(m_files[index].p0);
                m_files[index].p0 = nullptr;
            }
            if (m_files[index].p1 != nullptr) {
                sub_1402dca50(m_files[index].p1);
                m_files[index].p1 = nullptr;
            }
            if (m_files[index].p2 != nullptr) {
                sub_1402dca50(m_files[index].p2);
                m_files[index].p2 = nullptr;
            }
        }
    }
    bool any_loaded = false;
    for (unsigned int i = 0; i < 2; ++i) {
        if (m_fonts[i] != nullptr) {
            any_loaded = true;
            break;
        }
    }
    if (!any_loaded) {
        ReleaseCommonFont();
    }
}

CFontManager::~CFontManager() {
    for (unsigned int i = 0; i < 2; ++i) {
        while (vf03(i) != 0) {
            ReleaseFont(i);
        }
    }
    ReleaseCommonFont();
}

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
