#pragma once

namespace XG {

// GUESS: method names and signatures; RTTI gives the class names. Textures that
// a movie can use under a name, grouped by movie file id.
class OggyTextureSubstitution {
public:
    virtual void SetCount(unsigned int count) = 0;
    virtual void vf01() = 0;
    virtual int vf02() = 0;
    virtual void SetTexture(unsigned int index, const wchar_t* name, void* texture, unsigned int width,
                            unsigned int height) = 0;  // +0x18
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual ~OggyTextureSubstitution() {}
};

class COggyTextureSubstitution : public OggyTextureSubstitution {
public:
    COggyTextureSubstitution();  // 0x140796ad0
    void SetCount(unsigned int count) override;
    void vf01() override;
    int vf02() override;
    void SetTexture(unsigned int index, const wchar_t* name, void* texture, unsigned int width,
                    unsigned int height) override;
    void vf04() override;
    void vf05() override;
    void vf06() override;
    void vf07() override;
    void vf08() override;
    virtual ~COggyTextureSubstitution();  // 0x140796b40

    void Update();  // 0x140797300, GUESS: name; once per drawn frame

    // Callbacks for the movie library.
    static void* __cdecl CreateTexture(void* context, void* name, int* width, int* height, void** destroy);  // 0x140796d90
    static void __cdecl DestroyTexture(void* context, void* texture);  // 0x140796ff0

private:
    void* m_unknown08[4];
};
static_assert(sizeof(COggyTextureSubstitution) == 0x28, "COggyTextureSubstitution size");

}  // namespace XG
