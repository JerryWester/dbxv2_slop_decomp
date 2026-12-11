#pragma once

namespace XG {
namespace Game {

namespace Battle {
class CharacterFileHandle;
}

namespace Common {
namespace System {

class IggyFontResource;

// Abstract interface (vtable 0x140fc6d68: deleting dtor plus six _purecall slots).
class FontManager {
public:
    virtual ~FontManager() {}
    virtual void LoadFont(unsigned int index) = 0;        // [1]
    virtual int IsLoading(unsigned int index) = 0;        // [2]
    virtual int IsLoaded(unsigned int index) = 0;         // [3]
    virtual void ReleaseFont(unsigned int index) = 0;     // [4]
    virtual unsigned int GetRefCount(unsigned int index) = 0;  // [5]
    virtual void Update() = 0;                            // [6]
};

// Loads the sysfont01/sysfont03 Iggy font libraries (vtable 0x140fc6dc0).
// The single instance lives in dat_141582ee0.
class CFontManager : public FontManager {
public:
    CFontManager()
        : m_common_file(nullptr),
          m_common_font(nullptr),
          m_fallback_name(nullptr),
          m_common_loaded(false),
          m_use_common(false) {
        for (unsigned int i = 0; i < 2; ++i) {
            m_ref_count[i] = 0;
            m_files[i].p0 = nullptr;
            m_files[i].p1 = nullptr;
            m_files[i].p2 = nullptr;
            m_fonts[i] = nullptr;
        }
    }
    virtual ~CFontManager();
    virtual void LoadFont(unsigned int index);
    virtual int IsLoading(unsigned int index);
    virtual int IsLoaded(unsigned int index);
    virtual void ReleaseFont(unsigned int index);
    virtual unsigned int GetRefCount(unsigned int index);
    virtual void Update();

    static void Create();                 // 0x1402e34a0
    static void Destroy();                // 0x1402e3520
    static CFontManager* GetInstance();   // 0x1402e3550

private:
    static CFontManager* s_instance;  // dat_141582ee0

    void ReleaseCommonFont();

    struct FontFiles {
        Battle::CharacterFileHandle* p0;  // .iggy
        Battle::CharacterFileHandle* p1;  // .iggytex
        Battle::CharacterFileHandle* p2;  // .iggyted
    };

    unsigned int m_ref_count[2];               // +0x08..+0x0f
    FontFiles m_files[2];                      // +0x10..+0x3f
    IggyFontResource* m_fonts[2];              // +0x40..+0x4f
    Battle::CharacterFileHandle* m_common_file;  // +0x50
    IggyFontResource* m_common_font;           // +0x58
    const char* m_fallback_name;               // +0x60
    bool m_common_loaded;                      // +0x68
    bool m_use_common;                         // +0x69
};

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
