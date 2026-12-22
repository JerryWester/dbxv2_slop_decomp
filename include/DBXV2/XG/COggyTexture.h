#pragma once

namespace XG {

// Textures shipped next to a movie. GUESS: method names; the storage after the
// vtable is not recovered here.
class COggyTexture {
public:
    COggyTexture();           // 0x1407964d0
    virtual ~COggyTexture();  // 0x140796500

    void Load(const void* textures, unsigned int size, const void* names, unsigned int names_size,
              void* movie);                                                // 0x140796580
    void Load(const void* textures, unsigned int size, void* movie);  // 0x1407967e0
    void Release();                                                        // 0x1407969a0
    int IsLoaded() const;                                                  // 0x140796a70

private:
    void* m_unknown08[5];
};
static_assert(sizeof(COggyTexture) == 0x30, "COggyTexture size");

}  // namespace XG
