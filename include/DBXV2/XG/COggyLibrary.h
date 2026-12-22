#pragma once

namespace XG {

class COggyManager;

// GUESS: method names. A movie that other movies import from.
class OggyLibrary {
public:
    virtual void Release() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual ~OggyLibrary() {}
};

class COggyLibrary : public OggyLibrary {
public:
    COggyLibrary(COggyManager* manager, const void* name, const void* movie, unsigned int movie_size,
                 const void* textures, unsigned int textures_size, const void* names,
                 unsigned int names_size);  // 0x1407926b0
    COggyLibrary(COggyManager* manager, const void* name, const void* movie, unsigned int movie_size);  // 0x1407927b0
    void Release() override;
    void vf01() override;
    void vf02() override;
    virtual ~COggyLibrary();

    int IsReleasable() const;  // 0x140792900
    void RequestRelease();     // 0x140792920
    void CountDown();          // 0x140792950

private:
    void* m_unknown08[9];
};
static_assert(sizeof(COggyLibrary) == 0x50, "COggyLibrary size");

}  // namespace XG
