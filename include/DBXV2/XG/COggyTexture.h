#pragma once

namespace XG {
namespace Eva { class EmTexture; }

// The buffer a resource file of the movie library is copied to. GUESS: method
// names.
class OggyTextureHeap {
public:
    OggyTextureHeap();           // 0x140791900
    virtual ~OggyTextureHeap();  // 0x140791920

    void Allocate(unsigned int size);  // 0x140791a00
    void Free();                       // 0x140791a80
    void* GetData() const;             // 0x140098f00
    unsigned int GetSize() const;      // folded into 0x1400433d0

private:
    void Clear();

    char* m_data;         // +0x08
    unsigned int m_size;  // +0x10
};
static_assert(sizeof(OggyTextureHeap) == 0x18, "OggyTextureHeap size");

// Textures shipped next to a movie. GUESS: method and member names.
class COggyTexture {
public:
    COggyTexture();           // 0x1407964d0
    virtual ~COggyTexture();  // 0x140796500

    // Takes the textures listed in a name file; an entry without its own
    // image refers to one of the shared texture file.
    void Load(const void* textures, unsigned int size, const void* names, unsigned int names_size,
              void* movie);                                           // 0x140796580
    void Load(const void* textures, unsigned int size, void* movie);  // 0x1407967e0
    void Release();                                                   // 0x1407969a0
    int IsLoaded() const;                                             // 0x140796a70

    static void* WrapTexture(void* texture);    // 0x140796990
    static void UnwrapTexture(void* wrapped);  // 0x140796a60

private:
    struct Entry {
        Eva::EmTexture* texture;
        void* wrapped;  // the same texture as the movie renderer sees it
    };

    unsigned int m_count;    // +0x08
    Entry* m_entries;        // +0x10
    OggyTextureHeap m_heap;  // +0x18, holds a file that is not a texture list
};
static_assert(sizeof(COggyTexture) == 0x30, "COggyTexture size");

}  // namespace XG
