#pragma once

namespace XG {

// GUESS: method names and signatures; RTTI gives the class names. Replacement
// texts that a movie looks up by name. Names and texts keep the opaque pointer
// contract of MsgData.
class OggyTextTranslate {
public:
    virtual void vf00(int count) = 0;
    virtual int vf01() = 0;
    virtual void vf02(int index, const void* name, const void* text) = 0;
    virtual const void* vf03(unsigned int index) = 0;  // GUESS: signature
    virtual const void* vf04(unsigned int index) = 0;  // GUESS: signature
    virtual ~OggyTextTranslate() {}
};

class COggyTextTranslate : public OggyTextTranslate {
public:
    COggyTextTranslate();  // 0x140795b90
    void vf00(int count) override;
    int vf01() override;
    void vf02(int index, const void* name, const void* text) override;
    const void* vf03(unsigned int index) override;
    const void* vf04(unsigned int index) override;
    virtual ~COggyTextTranslate();  // 0x140795bb0

    // Callbacks for the movie library.
    static void* __cdecl Translate(void* context, void* text, void* length);  // 0x140795e20
    static void __cdecl FreeText(void* context, void* text);                  // 0x1402df300

private:
    int m_count;      // +0x08
    void* m_entries;  // +0x10
};
static_assert(sizeof(COggyTextTranslate) == 0x18, "COggyTextTranslate size");

}  // namespace XG
