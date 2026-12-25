// The names of GE::CmdUnit as GE/EngineDX11.h needs them.
#define XG_GE_CMDUNIT_EXPORT_NAMES
#include "Eva/EmMoviePlayer.h"
#include "Eva/EmMovieRenderer.h"
#include "GE/Device.h"
#include "GE/EngineDX11.h"
#include <control.h>
#include <d3d11.h>
#include <math.h>
#include <string.h>

extern "C" {
extern const GUID MEDIATYPE_Video;
extern const GUID MEDIASUBTYPE_RGB24;
extern const GUID MEDIASUBTYPE_YV12;
extern const GUID FORMAT_VideoInfo;
}

namespace XG {
namespace Eva {

template <class T>
static inline void releaseInterface(T*& object) {
    if (object) {
        object->Release();
        object = nullptr;
    }
}

// NON_MATCHING: block order; the game returns the null pointer in the middle.
EmMovieTexture* EmMoviePlayer::GetTexture(int index) {
    if (!m_renderer || m_renderer->m_read == -1) return nullptr;
    if (index == -1) return &m_renderer->m_textures[m_renderer->m_read];
    return &m_renderer->m_textures[index];
}

int EmMoviePlayer::IsInitialized() {
    return m_initialized;
}

int EmMoviePlayer::Initialize() {
    m_initialized = 1;
    return 1;
}

void EmMoviePlayer::Finalize() {
    Destroy();
    m_initialized = 0;
}

void EmMoviePlayer::Destroy() {
    Stop();
    releaseInterface(m_source);
    releaseInterface(m_audio);
    releaseInterface(m_seeking);
    releaseInterface(m_control);
    releaseInterface(m_graph);
    m_renderer = nullptr;
}

void EmMoviePlayer::Play() {
    if (!m_control) return;
    if (m_renderer) m_renderer->StartStreaming();
    m_control->Run();
}

void EmMoviePlayer::Stop() {
    if (m_control) {
        if (m_renderer) m_renderer->StopStreaming();
        m_control->Stop();
    }
    vf78(0, 0);
}

void EmMoviePlayer::Pause(int pause) {
    if (!m_control) return;
    if (pause == 1)
        m_control->Pause();
    else
        m_control->Run();
}

int EmMoviePlayer::IsPaused() {
    OAFilterState state;
    if (m_control && m_control->GetState(1, &state) == S_OK && state == State_Paused) return 1;
    return 0;
}

void EmMoviePlayer::Update() {
    if (m_loop && IsEnd()) Seek(0.0);
}

// DirectShow counts time in units of 100 ns.
void EmMoviePlayer::Seek(double seconds) {
    if (!m_seeking) return;
    LONGLONG position = static_cast<LONGLONG>(seconds * 10000000.0);
    m_seeking->SetPositions(&position, AM_SEEKING_AbsolutePositioning, nullptr, AM_SEEKING_NoPositioning);
}

int EmMoviePlayer::IsEnd() {
    int end = 1;
    LONGLONG position;
    if (m_seeking && SUCCEEDED(m_seeking->GetCurrentPosition(&position))) {
        if (static_cast<double>(position + 1000000) < m_info.duration * 10000000.0) end = 0;
    }
    return end;
}

// NON_MATCHING: our build reads the vtable of m_audio before the log10f call.
void EmMoviePlayer::SetVolume(float volume) {
    float level = 0.0f;
    if (volume >= 0.0f) level = volume < 1.0f ? volume : 1.0f;
    if (!m_audio) return;
    if (level > 0.00001f)
        m_audio->put_Volume(static_cast<long>(log10f(level) * 2000.0f));  // in 1/100 dB
    else
        m_audio->put_Volume(-10000);
}

const EmMovieInfo* EmMoviePlayer::GetInfo() {
    LONGLONG position = 0;
    if (m_seeking) m_seeking->GetCurrentPosition(&position);
    m_info.time = position * 0.0000001f;
    return &m_info;
}

// NON_MATCHING: link-time code generation put the constant 1 (output) of the
// only caller, Create, into the compare.
IPin* EmMoviePlayer::FindPin(IBaseFilter* filter, int direction) {
    if (!filter) return nullptr;
    BOOL found = FALSE;
    IEnumPins* pins;
    IPin* pin;
    filter->EnumPins(&pins);
    if (!pins) return nullptr;
    while (pins->Next(1, &pin, nullptr) == S_OK) {
        PIN_DIRECTION pin_direction;
        pin->QueryDirection(&pin_direction);
        found = pin_direction == direction;
        if (found) break;
        pin->Release();
    }
    pins->Release();
    return found ? pin : nullptr;
}

static const GUID kRendererId = {0x529ba372, 0xb451, 0x4dca, {0xbd, 0x97, 0x02, 0x23, 0x02, 0x17, 0xfb, 0x89}};

// NON_MATCHING: the game uses one zero register, our build two.
EmMovieRenderer::EmMovieRenderer(IUnknown* owner, HRESULT* result)
    : CBaseVideoRenderer(kRendererId, nullptr, nullptr, result) {
    (void)owner;
    memset(&m_picture, 0, sizeof(m_picture));
    m_read = -1;
    m_write = 0;
    if (result) *result = S_OK;
    for (int i = 0; i < 3; ++i) {
        m_textures[i].rgb = nullptr;
        m_textures[i].y = nullptr;
        m_textures[i].v = nullptr;
        m_textures[i].u = nullptr;
    }
}

static inline void releaseTexture(GE::Texture2D*& member) {
    if (member) {
        GE::releaseResource(member);
        member = nullptr;
    }
}

// NON_MATCHING: the saved registers lie one home slot higher in the game.
void EmMovieRenderer::ReleaseTextures() {
    for (int i = 0; i < 3; ++i) {
        releaseTexture(m_textures[i].rgb);
        releaseTexture(m_textures[i].y);
        releaseTexture(m_textures[i].v);
        releaseTexture(m_textures[i].u);
    }
    m_read = -1;
    m_write = 0;
}

HRESULT EmMovieRenderer::CheckMediaType(const AM_MEDIA_TYPE* type) {
    if (!IsEqualGUID(type->formattype, FORMAT_VideoInfo)) return S_FALSE;
    if (!IsEqualGUID(type->majortype, MEDIATYPE_Video)) return S_FALSE;
    const VIDEOINFOHEADER* header = reinterpret_cast<const VIDEOINFOHEADER*>(type->pbFormat);
    if (IsEqualGUID(type->subtype, MEDIASUBTYPE_YV12)) {
        if (header->bmiHeader.biBitCount == 12 && header->bmiHeader.biCompression == MAKEFOURCC('Y', 'V', '1', '2'))
            return S_OK;
    } else if (IsEqualGUID(type->subtype, MEDIASUBTYPE_RGB24)) {
        if (header->bmiHeader.biBitCount == 24 && header->bmiHeader.biCompression == BI_RGB) return S_OK;
    }
    return S_FALSE;
}

// Does the same as Texture2D::Unmap. The game has this code in place in
// DoRenderSample; our build calls it.
static inline void unmapTexture(GE::Texture2D* texture) {
    GE::PlatformResource* platform = texture->m_desc->platform;
    if (!platform || !platform->resource) return;
    if ((texture->m_desc->flags & 0x10001) != 0x10000) return;
    ID3D11DeviceContext* context = GE::Engine::GetInstance()->GetContext()->context;
    if (!context) return;
    context->Unmap(static_cast<ID3D11Resource*>(texture->m_desc->platform->texture), 0);
}

// NON_MATCHING: registers (this, the zero), and the game does not store
// the zero pitch of the three TextureMap objects.
HRESULT EmMovieRenderer::DoRenderSample(IMediaSample* sample) {
    struct {
        long size;
        BYTE* data;
        void* unk10[2];  // never used
    } picture;
    picture.size = sample->GetSize();
    sample->GetPointer(&picture.data);
    if (m_picture.format == 1) {
        EmMovieInfo info = *IEmMovie::GetInstance()->GetInfo();
        const BYTE* source = picture.data;
        GE::TextureMap y;
        GE::TextureMap v;
        GE::TextureMap u;
        if (m_textures[m_write].y->Map(GE::TextureMapIndex(), y) != kErrorCode_Success) return E_FAIL;
        if (m_textures[m_write].v->Map(GE::TextureMapIndex(), v) != kErrorCode_Success) return E_FAIL;
        if (m_textures[m_write].u->Map(GE::TextureMapIndex(), u) != kErrorCode_Success) return E_FAIL;
        size_t width = info.picture.width;
        size_t height = info.picture.height;
        size_t luma = width * height;
        memcpy_s(y.data, luma, source, luma);
        size_t chroma = width / 2 * height / 2;
        const BYTE* plane = source + info.picture.height * info.picture.width;
        memcpy_s(u.data, chroma, plane, chroma);
        memcpy_s(v.data, chroma, plane + static_cast<size_t>(info.picture.width / 2 * info.picture.height) / 2,
                 chroma);
        unmapTexture(m_textures[m_write].y);
        unmapTexture(m_textures[m_write].v);
        unmapTexture(m_textures[m_write].u);
    } else if (m_picture.format == 0) {
        EmMovieInfo info = *IEmMovie::GetInstance()->GetInfo();
        GE::TextureMap map;
        if (m_textures[m_write].rgb->Map(GE::TextureMapIndex(), map) != kErrorCode_Success) return E_FAIL;
        BYTE* target = static_cast<BYTE*>(map.data);
        const BYTE* pixel = picture.data;
        for (unsigned int i = 0; i < info.picture.height; ++i) {
            for (unsigned int j = 0; j < info.picture.width; ++j) {
                target[0] = pixel[0];
                target[1] = pixel[1];
                target[2] = pixel[2];
                target[3] = 0xff;
                target += 4;
                pixel += 3;
            }
        }
        unmapTexture(m_textures[m_write].rgb);
    }
    m_read = m_write;
    ++m_write;
    if (m_write >= 3) m_write = 0;
    return S_OK;
}

}  // namespace Eva
}  // namespace XG
