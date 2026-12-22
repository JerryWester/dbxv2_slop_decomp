#pragma once

namespace XG {

// The part of the movie renderer that COggyManager uses, from its calls.
// GUESS: method names. The renderer itself is not recovered here.
class OggyGDraw {
public:
    virtual void Create() = 0;
    virtual void Destroy() = 0;
    virtual void* GetFunctions() = 0;
    virtual void vf03() = 0;
    virtual void SetTarget(void* region_a, void* region_b, int x, int y) = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual int IsTargetChanged(void* region_a, void* region_b, int x, int y) = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void SetTileOrigin(int x, int y) = 0;
    virtual void ResetTileOrigin() = 0;
};

void sub_140791f90();        // creates the renderer
void sub_140792020();        // deletes it
OggyGDraw* sub_1407921b0();  // the renderer

}  // namespace XG
