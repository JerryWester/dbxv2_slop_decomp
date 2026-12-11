#include "Game/Common/System/CFontManager.h"
#include "Game/Common/FileSystemAccess.h"
#include "XG/Heap.h"

#include <cstring>

__declspec(dllimport) void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);

extern "C" __declspec(dllimport) void IggyLibraryMakeFontsGlobal(int library, int make_global);
extern "C" __declspec(dllimport) void IggyFontSetFallbackFontUTF8(const char* name, int name_len, int flags);

namespace XG {
namespace Game {

namespace Battle {

// Asynchronous file request handle returned by IFileSystem::Request.
class CharacterFileHandle {
public:
    virtual void vf00() = 0;
    virtual int IsReady() = 0;          // +0x08
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual const void* GetData() = 0;  // +0x20
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual unsigned int GetSize() = 0;  // +0x38
};

}  // namespace Battle

namespace Common {

typedef void (*FileRequestCallback)();

class IFileSystem {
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
    virtual Battle::CharacterFileHandle* Request(const char* path, unsigned int load_flags,
                                                 unsigned int request_flags, FileRequestCallback callback,
                                                 void* context) = 0;  // +0x88
};

void sub_1402afbb0();

namespace System {

using Battle::CharacterFileHandle;

class IggyFontResource {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual int* GetLibrary() = 0;  // +0x10
};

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
    virtual IggyFontResource* RegisterFont(const char* name, const void* data, unsigned int size,
                                           const void* tex_data, unsigned int tex_size) = 0;  // +0xf0
    virtual IggyFontResource* RegisterFontSet(const char* name, const void* data, unsigned int size,
                                              const void* tex_data, unsigned int tex_size,
                                              const void* ted_data, unsigned int ted_size) = 0;  // +0xf8
    virtual void UnregisterFont(IggyFontResource* font) = 0;  // +0x100
};

extern FontSystemService* sub_140790710();
int sub_1402b9920();  // current text language
int sub_1402b9ad0();

namespace {

struct FontFilePaths {
    const char* iggy;
    const char* tex;
    const char* ted;
};

}  // namespace

static FontFilePaths s_font_files[2] = {
    {"data/system/iggy/sysfont01_ab.iggy", "data/system/iggy/sysfont01_ab.iggytex",
     "data/system/iggy/sysfont01_ab.iggyted"},
    {"data/system/iggy/sysfont03.iggy", nullptr, nullptr},
};
static FontFilePaths s_font_files_kr[2] = {
    {"data/system/iggy/sysfont01_ab_kr.iggy", "data/system/iggy/sysfont01_ab_kr.iggytex",
     "data/system/iggy/sysfont01_ab_kr.iggyted"},
    {"data/system/iggy/sysfont03_kr.iggy", nullptr, nullptr},
};
static FontFilePaths s_font_files_tw[2] = {
    {"data/system/iggy/sysfont01_ab_tw.iggy", "data/system/iggy/sysfont01_ab_tw.iggytex",
     "data/system/iggy/sysfont01_ab_tw.iggyted"},
    {"data/system/iggy/sysfont03_tw.iggy", nullptr, nullptr},
};
static FontFilePaths s_font_files_zh[2] = {
    {"data/system/iggy/sysfont01_ab_zh.iggy", "data/system/iggy/sysfont01_ab_zh.iggytex", nullptr},
    {"data/system/iggy/sysfont03_zh.iggy", nullptr, nullptr},
};
static FontFilePaths s_font_files_cyex[2] = {
    {"data/system/iggy/sysfont01_ab_cyex.iggy", "data/system/iggy/sysfont01_ab_cyex.iggytex", nullptr},
    {"data/system/iggy/sysfont03_cyex.iggy", nullptr, nullptr},
};
static const char* s_font_names[2] = {
    "../../../msg/sysfont01.swf",
    "../../../msg/sysfont03.swf",
};

CFontManager* CFontManager::s_instance;  // dat_141582ee0

inline void CFontManager::ReleaseCommonFont() {
    m_common_loaded = false;
    if (m_common_font != nullptr) {
        sub_140790710()->UnregisterFont(m_common_font);
        m_common_font = nullptr;
    }
    if (m_common_file != nullptr) {
        ReleaseFile(m_common_file);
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
                ReleaseFile(m_files[index].p0);
                m_files[index].p0 = nullptr;
            }
            if (m_files[index].p1 != nullptr) {
                ReleaseFile(m_files[index].p1);
                m_files[index].p1 = nullptr;
            }
            if (m_files[index].p2 != nullptr) {
                ReleaseFile(m_files[index].p2);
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
        while (IsLoaded(i) != 0) {
            ReleaseFont(i);
        }
    }
    ReleaseCommonFont();
}

void CFontManager::Create() {
    s_instance = new (nullptr, -1, nullptr) CFontManager();
}

void CFontManager::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

CFontManager* CFontManager::GetInstance() {
    return s_instance;
}

unsigned int CFontManager::GetRefCount(unsigned int index) {
    return m_ref_count[index];
}

int CFontManager::IsLoaded(unsigned int index) {
    if (m_use_common && m_common_font == nullptr) {
        return 0;
    }
    if (m_fonts[index] != nullptr) {
        return 1;
    }
    return 0;
}

int CFontManager::IsLoading(unsigned int index) {
    if (m_use_common && m_common_file != nullptr && m_common_font == nullptr) {
        return 1;
    }
    if (m_files[index].p0 != nullptr && m_fonts[index] == nullptr) {
        return 1;
    }
    return 0;
}

void CFontManager::LoadFont(unsigned int index) {
    const char* iggy = nullptr;
    if (++m_ref_count[index] == 1) {
        const char* tex;
        const char* ted;
        if (sub_1402b9920() == 8) {
            iggy = s_font_files_kr[index].iggy;
            tex = s_font_files_kr[index].tex;
            ted = s_font_files_kr[index].ted;
        } else if (sub_1402b9920() == 9) {
            iggy = s_font_files_tw[index].iggy;
            tex = s_font_files_tw[index].tex;
            ted = s_font_files_tw[index].ted;
        } else if (sub_1402b9920() == 10) {
            iggy = s_font_files_zh[index].iggy;
            tex = s_font_files_zh[index].tex;
            ted = s_font_files_zh[index].ted;
        } else if (sub_1402b9920() == 11 || sub_1402b9920() == 12) {
            iggy = s_font_files_cyex[index].iggy;
            tex = s_font_files_cyex[index].tex;
            ted = s_font_files_cyex[index].ted;
        } else {
            iggy = s_font_files[index].iggy;
            tex = s_font_files[index].tex;
            ted = s_font_files[index].ted;
        }
        m_files[index].p0 = GetFileSystem()->Request(iggy, 0, 0x80, sub_1402afbb0, nullptr);
        if (tex != nullptr) {
            m_files[index].p1 = GetFileSystem()->Request(tex, 0, 0x80, nullptr, nullptr);
        }
        if (ted != nullptr) {
            m_files[index].p2 = GetFileSystem()->Request(ted, 0, 0x80, nullptr, nullptr);
        }
    }
    if (index == 0 && iggy != nullptr && !m_common_loaded) {
        m_common_loaded = true;
        int language = sub_1402b9920();
        const char* path;
        const char* name;
        if (sub_1402b9ad0() != 0 && !(language == 11 || language == 12)) {
            path = s_font_files_cyex[0].iggy;
            name = "BNG Rodin Latin B";
        } else {
            path = s_font_files[0].iggy;
            name = "FOT-\xe3\x83\xad\xe3\x83\x80\xe3\x83\xb3NTLG Pro B";
        }
        if (std::strcmp(iggy, path) == 0) {
            name = nullptr;
            path = nullptr;
        }
        m_use_common = path != nullptr && name != nullptr;
        CharacterFileHandle* file = nullptr;
        if (m_use_common) {
            file = GetFileSystem()->Request(path, 0, 0x80, sub_1402afbb0, nullptr);
        }
        m_common_file = file;
        m_fallback_name = name;
    }
}

void CFontManager::Update() {
    if (m_use_common && m_common_file != nullptr && m_common_font == nullptr && m_common_file->IsReady()) {
        const void* data = m_common_file->GetData();
        unsigned int size = m_common_file->GetSize();
        m_common_font = sub_140790710()->RegisterFont("fallback", data, size, nullptr, 0);
        IggyLibraryMakeFontsGlobal(*m_common_font->GetLibrary(), 1);
        IggyFontSetFallbackFontUTF8(m_fallback_name, -1, 0);
        if (m_common_file != nullptr) {
            ReleaseFile(m_common_file);
            m_common_file = nullptr;
        }
    }
    for (unsigned int i = 0; i < 2; ++i) {
        if (IsLoading(i) && m_files[i].p0->IsReady() &&
            (m_files[i].p1 == nullptr || m_files[i].p1->IsReady()) &&
            (m_files[i].p2 == nullptr || m_files[i].p2->IsReady())) {
            const void* data = m_files[i].p0->GetData();
            unsigned int size = m_files[i].p0->GetSize();
            const void* tex_data = nullptr;
            unsigned int tex_size = 0;
            if (m_files[i].p1 != nullptr) {
                tex_data = m_files[i].p1->GetData();
                tex_size = m_files[i].p1->GetSize();
            }
            const void* ted_data = nullptr;
            unsigned int ted_size = 0;
            if (m_files[i].p2 != nullptr) {
                ted_data = m_files[i].p2->GetData();
                ted_size = m_files[i].p2->GetSize();
            }
            m_fonts[i] = sub_140790710()->RegisterFontSet(s_font_names[i], data, size, tex_data, tex_size,
                                                          ted_data, ted_size);
            if (m_files[i].p0 != nullptr) {
                ReleaseFile(m_files[i].p0);
                m_files[i].p0 = nullptr;
            }
            if (m_files[i].p1 != nullptr) {
                ReleaseFile(m_files[i].p1);
                m_files[i].p1 = nullptr;
            }
            if (m_files[i].p2 != nullptr) {
                ReleaseFile(m_files[i].p2);
                m_files[i].p2 = nullptr;
            }
        }
    }
}

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
