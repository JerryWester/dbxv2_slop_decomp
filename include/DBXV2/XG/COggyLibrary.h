#pragma once
#include "XG/COggyTexture.h"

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
    void Release() override;  // 0x140792930
    void vf01() override;
    void vf02() override;
    virtual ~COggyLibrary();  // 0x140792830

    int IsReleasable() const;  // 0x140792900
    void RequestRelease();     // 0x140792920
    void CountDown();          // 0x140792950

private:
    COggyManager* m_manager;  // +0x08
    int m_library;            // +0x10, the movie library's handle, -1 when unused
    COggyTexture m_texture;   // +0x18
    int m_release_requested;  // +0x48
    int m_draw_countdown;     // +0x4c, frames until the renderer is done with it
};
static_assert(sizeof(COggyLibrary) == 0x50, "COggyLibrary size");

}  // namespace XG
