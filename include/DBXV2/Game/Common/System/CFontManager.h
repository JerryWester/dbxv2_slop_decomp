#pragma once

namespace XG {
namespace Game {
namespace Common {
namespace System {

class FontManager {
public:
    virtual ~FontManager() {}
};

class CFontManager : public FontManager {
public:
    virtual ~CFontManager();
    virtual void vf01() {}
    virtual void vf02() {}
    virtual int vf03(unsigned int index);

private:
    void ReleaseFont(unsigned int index);
    void ReleaseCommonFont();

    struct FontFiles {
        void* p0;
        void* p1;
        void* p2;
    };

    unsigned int m_ref_count[2];   // +0x08..+0x0f
    FontFiles m_files[2];          // +0x10..+0x3f
    void* m_fonts[2];              // +0x40..+0x4f
    void* m_common_file;           // +0x50
    void* m_common_font;           // +0x58
    unsigned __int64 m_unk60;      // +0x60
    bool m_common_loaded;          // +0x68
};

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
