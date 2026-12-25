#pragma once
#include "Eva/EmMoviePlayer.h"
#include "GE/Resource.h"
#include <windows.h>
#include <strmif.h>
#include <amvideo.h>

// Video renderer base class of the DirectShow base classes (statically linked,
// CBaseVideoRenderer at 0x180006260 and before). Only what the movie renderer
// needs: the order of the bases, the slots and the size. The slots are the ones
// of CBaseRenderer; those in between have no name here.
struct CUnknownSlots {
    virtual HRESULT __stdcall NonDelegatingQueryInterface(REFIID iid, void** object) = 0;  // [0]
    virtual ULONG __stdcall NonDelegatingAddRef() = 0;                                     // [1]
    virtual ULONG __stdcall NonDelegatingRelease() = 0;                                    // [2]
    virtual ~CUnknownSlots();                                                              // [3]

    void* m_unknown[2];  // 0x08  owner, reference count
};

class CBaseRenderer : public CUnknownSlots, public IBaseFilter, public IAMovieSetup {
public:
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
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
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual HRESULT StartStreaming() = 0;  // [31] 0x1800043c0
    virtual HRESULT StopStreaming() = 0;   // [32] 0x180004470
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual HRESULT SetMediaType(const AM_MEDIA_TYPE* type) = 0;  // [36]
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void vf39() = 0;
    virtual void vf40() = 0;
    virtual void vf41() = 0;
    virtual void vf42() = 0;
    virtual HRESULT DoRenderSample(IMediaSample* sample) = 0;        // [43]
    virtual HRESULT CheckMediaType(const AM_MEDIA_TYPE* type) = 0;  // [44]

    unsigned char m_base28[0x130];  // 0x028
};

class CBaseVideoRenderer : public CBaseRenderer, public IQualProp, public IQualityControl {
public:
    CBaseVideoRenderer(REFCLSID clsid, const char* name, IUnknown* owner, HRESULT* result);
    virtual ~CBaseVideoRenderer();

    unsigned char m_base168[0x78];  // 0x168
};

namespace XG {
namespace Eva {

// The textures of one picture of a movie.
struct EmMovieTexture {
    GE::Texture2D* rgb;  // 0x00  format 0
    GE::Texture2D* y;    // 0x08  format 1
    GE::Texture2D* v;    // 0x10  half the size
    GE::Texture2D* u;    // 0x18  half the size
};

// Copies the pictures of the DirectShow graph into textures, three in turn.
// The class name is a guess (vtable 0x180352db8, no RTTI).
class EmMovieRenderer : public CBaseVideoRenderer {
public:
    EmMovieRenderer(IUnknown* owner, HRESULT* result);
    virtual ~EmMovieRenderer();
    virtual HRESULT SetMediaType(const AM_MEDIA_TYPE* type) override;
    virtual HRESULT DoRenderSample(IMediaSample* sample) override;
    virtual HRESULT CheckMediaType(const AM_MEDIA_TYPE* type) override;
    void ReleaseTextures();

    EmMoviePicture m_picture;      // 0x1e0
    int m_read;                    // 0x208  newest complete picture, -1: none
    int m_write;                   // 0x20c  next picture to fill
    EmMovieTexture m_textures[3];  // 0x210
};
static_assert(sizeof(EmMovieRenderer) == 0x270, "EmMovieRenderer size");

}  // namespace Eva
}  // namespace XG
