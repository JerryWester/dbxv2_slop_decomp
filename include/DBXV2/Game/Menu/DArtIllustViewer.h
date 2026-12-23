#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/DArtIllustSearch.h"
#include "Game/Menu/DArtIllustSlideshow.h"
#include "Game/Menu/DArtImageList.h"
#include "Game/Menu/DArtOptionUI.h"
#include "Game/Menu/ImageFull.h"
#include "Game/Menu/OggyBaseSe.h"
#include <bitset>
#include <vector>

namespace XG {
namespace Eva {
class EmTextureContainer;
}
namespace Game { namespace Menu {
class ButtonGuide;
class CmnDialog;
class DArtSoundMenu;

// Viewer for the pictures of the digital art book: a grid of small pictures
// with filters, the search, the options, one picture in full size and the
// slide show. RTTI names Single<DArtIllustViewer> and OggyBaseSe (+0x50) as the
// parents. GUESS: method and member names.
class DArtIllustViewer : public Common::Procedure::Single<DArtIllustViewer>, public OggyBaseSe {
public:
    // Everything is borrowed from the menu of the book.
    DArtIllustViewer(DArtSearchData* search, DArtImageList::State* list,
                     DArtIllustPlaySetting* setting);  // 0x1404cc710
    ~DArtIllustViewer() override;                      // 0x1404cc950, ??_G 0x1404ccbe0
    int vf07() override;                               // 0x1404cce00
    void vf09(float elapsed) override;                 // 0x1404cceb0
    void vf11(Eva::EmDrawContext* context) override;   // 0x1404ccc20
    void vf12() override;                              // 0x1404ccd80

    void Start();  // 0x1404cce70, the first state waits for it

private:
    // GUESS: the meaning of the last one, from the check after the slide show.
    enum Filter : unsigned int { kFilterAll, kFilterFavorite = 5, kFilterCount };
    enum { kStarted = 1, kGuideHidden = 2, kSlideshowShown = 0x20 };  // for SetStateMask
    enum Next {
        kNextNone,
        kNextPicture,
        kNextOption,
        kNextSound,
        kNextSlideshow,
        kNextSelectAll,
        kNextCancelAll,
    };

    // Not written and not read: they use the save system or decide which
    // pictures are favorites, locked or new. GUESS: arguments from the calls.
    void sub_1404cd2f0();                        // opens the option menu
    void sub_1404cd570(int picture, int value);  // -1: the picture under the cursor
    void sub_1404cd670(int filter);              // fills the lists
    void sub_1404cfab0();                        // probably stores the changes
    void sub_1404cff80(int picture, int enable);
    void sub_1404d0050(int picture);
    void sub_1404d01c0(ImageFull* image, int first, int second, int picture);
    void sub_1404d0620(int first, int second);

    // -1 behind the end of the list.
    int GetPicture(int index) const {
        if (index > -1 && static_cast<std::size_t>(index) < m_pictures588.size()) {
            return m_pictures588[index];
        }
        return -1;
    }
    // picture is only used for the large one; -1: the one under the cursor.
    void SetTextures(int set, const std::vector<const void*>& files, int picture);  // 0x1404ccf70
    void RequestTextures(int picture);            // 0x1404cfd70
    int MoveCursor(int command, int with_sound);  // 0x1404d00c0, 1 if new pictures are needed

    void StateStart();           // 0x1404ce270
    void StateFilter();          // 0x1404cfb40
    void StateWaitTextures();    // 0x1404cdb40
    void StateOpen();            // 0x1404cf510
    void StateLoad();            // 0x1404ce7c0
    void StateSelect();          // 0x1404cf800
    void StateSearch();          // 0x1404cebb0
    void StateOption();          // 0x1404ce3d0
    void StateSound();           // 0x1404cd980
    void StateChangeAll();       // 0x1404ce670
    void StateClose();           // 0x1404cf460
    void StateOpenPicture();     // 0x1404cdda0
    void StatePicture();         // 0x1404cdfd0
    void StatePushOut();         // 0x1404cdcf0
    void StatePushIn();          // 0x1404cdc70
    void StateClosePicture();    // 0x1404cdbc0
    void StateSettingStart();    // 0x1404ced80
    void StateSetting();         // 0x1404cee20
    void StateSlideshowStart();  // 0x1404cf3a0
    void StateSlideshowLoad();   // 0x1404cf210
    void StateSlideshow();       // 0x1404cef90
    void StateSlideshowEnd();    // 0x1404cf2a0

    int m_next240;
    DArtImageList m_list250;
    Battle::CharacterFileTable m_files540;
    Eva::EmTextureContainer* m_textures560;
    int m_filter568;
    std::vector<Filter> m_filters570;
    std::vector<int> m_pictures588;  // in the list
    std::vector<int> m_changed5a0;   // GUESS
    int m_is_changed5b8;             // GUESS
    ImageFull m_image5c0;
    Battle::CharacterFileTable m_picture_files8a0;
    Eva::EmTextureContainer* m_picture_textures8c0;
    ImageFull m_slideshow_image8d0;
    std::bitset<0x800> m_toggles_bb0;          // which name the texture of a picture has
    std::bitset<0x800> m_picture_toggles_cb0;  // the same for the large one
    ButtonGuide* m_guidedb0;
    OggyBaseSe* m_menudb8;  // the options or the search
    DArtSoundMenu* m_sounddc0;
    DArtOptionUI m_optiondd0;
    CmnDialog* m_dialog1410;
    DArtIllustSearch m_search1418;
    DArtIllustSlideshow m_slideshow1430;
};
static_assert(sizeof(DArtIllustViewer) == 0x16f0, "end of the slide show");
} } }
