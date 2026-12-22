#pragma once

namespace XG {

// A text of the movie library, UTF-16. GUESS: name.
struct OggyText {
    wchar_t* text;
    int length;
};

// GUESS: names. Only the part the translation reads.
struct OggyTextFormat {
    int unknown00[5];
    int is_html;  // +0x14
};

// GUESS: method names and signatures; RTTI gives the class names. Replacement
// texts that a movie looks up by name. Names and texts keep the opaque pointer
// contract of MsgData.
class OggyTextTranslate {
public:
    virtual void vf00(int count) = 0;
    virtual int vf01() = 0;
    virtual void vf02(int index, const void* name, const void* text) = 0;
    virtual const void* GetName(unsigned int index) = 0;
    virtual const void* GetText(unsigned int index) = 0;
    virtual ~OggyTextTranslate() {}
};

class COggyTextTranslate : public OggyTextTranslate {
public:
    COggyTextTranslate();  // 0x140795b90
    void vf00(int count) override;
    int vf01() override;
    void vf02(int index, const void* name, const void* text) override;
    const void* GetName(unsigned int index) override;  // 0x140795d20
    const void* GetText(unsigned int index) override;  // 0x140795d10
    virtual ~COggyTextTranslate();  // 0x140795bb0

    // Callbacks for the movie library.
    static int __cdecl Translate(void* context, const OggyText* text, OggyText* result,
                                 const OggyTextFormat* format);  // 0x140795e20
    static void __cdecl FreeText(void* context, void* text);     // 0x1402df300

private:
    void Clear();

    unsigned int m_count;    // +0x08
    const void** m_entries;  // +0x10, m_count names, then as many texts
};
static_assert(sizeof(COggyTextTranslate) == 0x18, "COggyTextTranslate size");

}  // namespace XG
