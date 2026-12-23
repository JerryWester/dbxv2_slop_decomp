#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/DArtImageList.h"
#include "Game/Menu/DArtMovieContinuousPlayBack.h"
#include "Game/Menu/DArtMoviePlayer.h"
#include "Game/Menu/DArtMovieSearch.h"
#include "Game/Menu/DArtOptionUI.h"
#include "Game/Menu/ImageFull.h"
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG {
namespace Eva {
class EmTextureContainer;
}
namespace Game { namespace Menu {
class ButtonGuide;
class CmnDialog;
class DArtBookMenu;
class DArtSoundMenu;

// Viewer for the movies of the digital art book: a grid of pictures with two
// filters, the search, the options and the playback of one or of all movies.
// RTTI names Single<DArtMovieViewer> and OggyBaseSe (+0x50) as the parents.
// GUESS: method and member names.
class DArtMovieViewer : public Common::Procedure::Single<DArtMovieViewer>, public OggyBaseSe {
public:
    // Everything is borrowed from the menu of the book.
    DArtMovieViewer(DArtBookMenu* owner, DArtMovieSearchData* search, DArtImageList::State* list,
                    DArtMoviePlaySetting* setting);  // 0x1404d4ad0
    ~DArtMovieViewer() override;                     // 0x1404d4d10, ??_G 0x1404d4f70
    int vf07() override;                             // 0x1404d51e0
    void vf09(float elapsed) override;               // 0x1404d5230
    void vf11(Eva::EmDrawContext* context) override;  // 0x1404d4fb0
    void vf12() override;                            // 0x1404d5180

private:
    enum Filter : unsigned int { kFilterAll, kFilterFavorite, kFilterCount };  // GUESS: the meaning
    enum {  // for SetStateMask
        kStarted = 1,
        kGuideHidden = 2,
        kUnknown04 = 4,
        kGuideRestart = 0x10,
        kFirstMovie = 0x20,
        kMovieEnded = 0x40,
        kGuideKept = 0x80,
        kImageChanged = 0x100,
    };
    enum Next {
        kNextNone,
        kNextMovie,
        kNextOption,
        kNextSound,
        kNextContinuous,
        kNextSelectAll,
        kNextCancelAll,
    };

    // Not written and not read: they use the save system or decide which movies
    // are favorites, locked or new. GUESS: arguments from the calls.
    void sub_1404d5340();                      // opens the option menu
    void sub_1404d57f0(int movie, int value);  // -1: the movie under the cursor
    const wchar_t* sub_1404d5930(int movie, int value);  // name for the texture
    void sub_1404d5a10(int filter);            // fills the lists
    void sub_1404d84c0(int id, int enable);
    void sub_1404d8590(int index);
    void sub_1404d8730(int movie);
    void sub_1404d8980(int first, int second);

    void SetTextures(const std::vector<const void*>& files);  // 0x1404d55d0
    void RequestTextures();                     // 0x1404d8360
    int MoveCursor(int command, int with_sound);  // 0x1404d8660, 1 if the page changes

    void StateStart();           // 0x1404d6720
    void StateFilter();          // 0x1404d8120
    void StateWaitTextures();    // 0x1404d66b0
    void StateOpen();            // 0x1404d7a40
    void StateLoadPage();        // 0x1404d7640
    void StateSelect();          // 0x1404d7cf0
    void StateSearch();          // 0x1404d77c0
    void StateUnavailable();     // 0x1404d70d0
    void StateOption();          // 0x1404d7230
    void StateSound();           // 0x1404d5c00
    void StateChangeAll();       // 0x1404d74d0
    void StateClose();           // 0x1404d7990
    void StateFadeOut();         // 0x1404d69b0
    void StateLoadMovie();       // 0x1404d6f60
    void StatePlayMovie();       // 0x1404d6af0
    void StateFadeIn();          // 0x1404d6830
    void StateSetting();         // 0x1404d64d0
    void StateContinuousFade();  // 0x1404d6620
    void StateContinuousLoad();  // 0x1404d61b0
    void StateContinuousPlay();  // 0x1404d5d60
    void StateContinuousEnd();   // 0x1404d6380
    void sub_1404d8090();        // not written: probably stores the changes

    DArtBookMenu* m_owner240;
    int m_next248;
    DArtImageList m_list250;
    Battle::CharacterFileTable m_files540;
    Eva::EmTextureContainer* m_textures560;
    int m_filter568;
    std::vector<Filter> m_filters570;
    std::vector<int> m_playable588;  // GUESS: from the check before the playback
    std::vector<int> m_movies5a0;    // in the list
    std::vector<int> m_changed5b8;   // GUESS
    int m_is_changed5d0;             // GUESS
    DArtMoviePlayer m_player5d8;
    ImageFull m_image680;
    int m_unknown960[4];
    ButtonGuide* m_guide970;
    OggyBaseSe* m_menu978;  // the options or the search
    DArtOptionUI m_option980;
    DArtSoundMenu* m_soundfc0;
    CmnDialog* m_dialogfc8;
    DArtMovieSearch m_searchfd0;
    DArtMovieContinuousPlayBack m_playbackfe0;
    float m_guide_elapsed1260;
    int m_favorite1264;  // for the picture, when kImageChanged is set
    int m_number_visible1268;
    int m_color_filter126c;
};
static_assert(sizeof(DArtMovieViewer) == 0x1270, "end of the members");
} } }
