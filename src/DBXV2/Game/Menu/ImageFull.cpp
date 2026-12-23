#include "XG/Heap.h"
#include "Game/Menu/ImageFull.h"
#include "XG/OggyManager.h"
#include <string>

// Some SDK header defines this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
extern const char* g_image_full_files_1414bba08[2];  // movie and textures

ImageFull::ImageFull()
    : OggyBaseSe(2, 0), m_start240(0), m_is_wait248(0), m_end250(0), m_is_end_comp258(0), m_start_push_out260(0),
      m_is_push_out_wait268(0), m_start_push_in270(0), m_is_push_in_wait278(0), m_set_mode280(0),
      m_set_load_illust288(0), m_set_number290(0), m_set_number_text298(0), m_set_number_visible2a0(0),
      m_set_price2a8(0), m_set_price_visible2b0(0), m_set_check_visible2b8(0), m_set_color_filter2c0(0),
      m_set_favorite2c8(0), m_set_image_visible2d0(0), m_mode2d8(0) {
    for (int i = 0; i < 2; ++i) {
        const std::string file = g_image_full_files_1414bba08[i];
        SetSourceCharacterFile(i, file.c_str(), 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    SetState(&ImageFull::StateLoad);
    sub_140790710()->GetTextureSet(20)->SetCount(0);
}

inline ImageFull::~ImageFull() {}

inline void ImageFull::CallMovie(std::uintptr_t member) {
    if (m_ui40) m_ui40->interface->set_member(m_ui40, member, nullptr, 0, nullptr);
}

inline int ImageFull::AskMovie(std::uintptr_t member) {
    if (!m_ui40) return 0;
    Common::OggyUiNumberPrefix result;
    m_ui40->interface->set_member(m_ui40, member, &result, 0, nullptr);
    return result.word;
}

inline void ImageFull::SetMovieFlag(std::uintptr_t member, int value) {
    if (!m_ui40) return;
    Common::OggyUiNumberPrefix argument;
    argument.type = 3;
    argument.word = value;
    m_ui40->interface->set_member(m_ui40, member, nullptr, 1, &argument);
}

void ImageFull::End() {
    CallMovie(m_end250);
    SetState(nullptr);
}

int ImageFull::IsEndComp() { return AskMovie(m_is_end_comp258); }
int ImageFull::IsPushInWait() { return AskMovie(m_is_push_in_wait278); }
int ImageFull::IsPushOutWait() { return AskMovie(m_is_push_out_wait268); }
int ImageFull::IsWait() { return AskMovie(m_is_wait248); }
void ImageFull::SetCheckVisible(int visible) { SetMovieFlag(m_set_check_visible2b8, visible); }
void ImageFull::SetColorFilter(int enable) { SetMovieFlag(m_set_color_filter2c0, enable); }
void ImageFull::SetFavorite(int favorite) { SetMovieFlag(m_set_favorite2c8, favorite); }
void ImageFull::SetImageVisible(int visible) { SetMovieFlag(m_set_image_visible2d0, visible); }

void ImageFull::SetMode(int mode) {
    m_mode2d8 = mode;
    SetStateMask(kMaskMode, 1);
    if (m_ui40) SendMode(mode);
}

void ImageFull::SetNumberVisible(int visible) { SetMovieFlag(m_set_number_visible2a0, visible); }

void ImageFull::Open(int start) {
    SetMenuFlagMask(1, 0);
    SetStateMask(kMaskStart, start);
    SetState(&ImageFull::StateLoad);
}

void ImageFull::StartPushIn() { CallMovie(m_start_push_in270); }
void ImageFull::StartPushOut() { CallMovie(m_start_push_out260); }

void ImageFull::vf09(float elapsed) {
    if (IsSuspended()) return;
    Update();
    OggyBase::vf09(elapsed);
}

void ImageFull::vf11(Eva::EmDrawContext* context) {
    if (IsSuspended() || !HasStateMask(kMaskStart)) return;
    OggyBase::vf11(context);
}

void ImageFull::SendMode(int mode) {
    if (!HasStateMask(kMaskMode)) return;
    Common::OggyUiNumberPrefix argument;
    argument.type = 4;
    argument.number = mode;
    if (m_ui40->interface->set_member(m_ui40, m_set_mode280, nullptr, 1, &argument)) SetStateMask(kMaskMode, 0);
}

void ImageFull::StateLoad() {
    if (!OggyBase::vf07()) return;
    if (!m_ui40) {
        OggyBase::vf08(1, -1, 20);
        sub_14066d890(this, 4, 0, 0);
        m_start240 = m_ui40->interface->lookup(m_ui40, "Start");
        m_is_wait248 = m_ui40->interface->lookup(m_ui40, "IsWait");
        m_end250 = m_ui40->interface->lookup(m_ui40, "End");
        m_is_end_comp258 = m_ui40->interface->lookup(m_ui40, "IsEndComp");
        m_start_push_out260 = m_ui40->interface->lookup(m_ui40, "StartPushOut");
        m_is_push_out_wait268 = m_ui40->interface->lookup(m_ui40, "IsPushOutWait");
        m_start_push_in270 = m_ui40->interface->lookup(m_ui40, "StartPushIn");
        m_is_push_in_wait278 = m_ui40->interface->lookup(m_ui40, "IsPushInWait");
        m_set_mode280 = m_ui40->interface->lookup(m_ui40, "SetMode");
        m_set_load_illust288 = m_ui40->interface->lookup(m_ui40, "SetLoadIllust");
        m_set_number290 = m_ui40->interface->lookup(m_ui40, "SetNumber");
        m_set_number_text298 = m_ui40->interface->lookup(m_ui40, "SetNumberText");
        m_set_number_visible2a0 = m_ui40->interface->lookup(m_ui40, "SetNumberVisible");
        m_set_price2a8 = m_ui40->interface->lookup(m_ui40, "SetPrice");
        m_set_price_visible2b0 = m_ui40->interface->lookup(m_ui40, "SetPriceVisible");
        m_set_check_visible2b8 = m_ui40->interface->lookup(m_ui40, "SetCheckVisible");
        m_set_color_filter2c0 = m_ui40->interface->lookup(m_ui40, "SetColorFilter");
        m_set_favorite2c8 = m_ui40->interface->lookup(m_ui40, "SetFavorite");
        m_set_image_visible2d0 = m_ui40->interface->lookup(m_ui40, "SetImageVisible");
    }
    SetState(&ImageFull::StateStart);
}

void ImageFull::StateStart() {
    if (!m_ui40) return;
    if (!HasStateMask(kMaskStart)) {
        Finish();
        return;
    }
    if (HasStateMask(kMaskMode)) SendMode(m_mode2d8);
    if (GetPrevCount() == 0) m_ui40->interface->set_member(m_ui40, m_start240, nullptr, 0, nullptr);
}
}}}  // namespace XG::Game::Menu
