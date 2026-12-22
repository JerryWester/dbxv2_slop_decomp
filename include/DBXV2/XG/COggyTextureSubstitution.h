#pragma once
#include <list>

namespace XG {

// GUESS: method names and signatures; RTTI gives the class names. Textures that
// a movie can use under a name, grouped by movie file id.
class OggyTextureSubstitution {
public:
    virtual void SetCount(unsigned int count) = 0;
    virtual void AddCount(unsigned int count) = 0;
    virtual int GetCount() const = 0;
    virtual void SetTexture(unsigned int index, const wchar_t* name, void* texture, unsigned int width,
                            unsigned int height) = 0;  // +0x18
    virtual const wchar_t* GetName(unsigned int index) const = 0;
    virtual const void* GetConstTexture(unsigned int index) const = 0;
    virtual void* GetTexture(unsigned int index) = 0;
    virtual unsigned int GetWidth(unsigned int index) const = 0;
    virtual unsigned int GetHeight(unsigned int index) const = 0;
    virtual ~OggyTextureSubstitution() {}
};

class COggyTextureSubstitution : public OggyTextureSubstitution {
public:
    COggyTextureSubstitution();  // 0x140796ad0
    void SetCount(unsigned int count) override;
    void AddCount(unsigned int count) override;
    int GetCount() const override;
    void SetTexture(unsigned int index, const wchar_t* name, void* texture, unsigned int width,
                    unsigned int height) override;
    const wchar_t* GetName(unsigned int index) const override;       // 0x140797000
    const void* GetConstTexture(unsigned int index) const override;  // 0x140797010
    void* GetTexture(unsigned int index) override;                   // 0x140797010
    unsigned int GetWidth(unsigned int index) const override;        // 0x140797050
    unsigned int GetHeight(unsigned int index) const override;       // 0x140797030
    virtual ~COggyTextureSubstitution();  // 0x140796b40

    void Update();  // 0x140797300, GUESS: name; once per drawn frame

    // Callbacks for the movie library.
    static void* __cdecl CreateTexture(void* context, const wchar_t* name, int* width, int* height,
                                       void** destroy);                                      // 0x140796d90
    static void __cdecl DestroyTexture(void* context, void* destroy, void* texture);  // 0x140796ff0

private:
    struct Entry {
        wchar_t* name;  // +0x00, owned copy
        void* texture;  // +0x08
        unsigned int width;
        unsigned int height;
        void* wrapped;  // +0x18, the same texture as the movie renderer sees it
    };
    struct Flush {
        void* wrapped;
        int countdown;  // frames until the movie library lets go of it
    };

    void QueueFlush(void* wrapped);  // 0x140797070
    void FlushTextures();
    void ClearEntry(unsigned int index);
    void Clear();
    void* Open(unsigned int index, int* width, int* height, void** destroy);

    unsigned int m_count;        // +0x08
    Entry* m_entries;            // +0x10
    std::list<Flush> m_flushes;  // +0x18
};
static_assert(sizeof(COggyTextureSubstitution) == 0x28, "COggyTextureSubstitution size");

}  // namespace XG
