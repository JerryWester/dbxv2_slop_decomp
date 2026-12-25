#pragma once
#include <list>
#include <vector>
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/SceneResourceManager.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "Eva/EmMath.h"

// Listener lists free their nodes through the shared out-of-line
// std::list<void*> destructor (sub_140046b10).
namespace std {
extern template list<void*>::~list();
}

namespace XG {
class SingletonObjList;
namespace Eva {
class EmCamera;
class EmTextureContainer;
class IEmSpriteContainer;
}
namespace Job {
struct QueuePrefix;
struct HandlePrefix;
}
namespace Game {
namespace Common {
class IJobSectionCallback;
}

namespace Menu {
class Character;
class CmnBg;
class TitleCmn;
class TtlMenuCommonTitle;

class MenuListenerList {
public:
    MenuListenerList() : m_flag(1) {}
    void Remove(void* listener);  // sub_140153c00
    void Clear();                 // sub_140153b80
    ~MenuListenerList() { Clear(); }

    // Allocates a Functor<T> for owner/callback, submits it to the queue and
    // tracks the returned job. It is out of line per receiver type
    // (RoomControl: 0x1405cf770) and defined next to its users.
    template <class T>
    Job::HandlePrefix* AddJob(Job::QueuePrefix* queue, T* owner,
                              void (T::*callback)(Job::HandlePrefix*), void* arg);
    template <class T>
    inline Job::HandlePrefix* AddJobImpl(Job::QueuePrefix* queue, T* owner,
                                         void (T::*callback)(Job::HandlePrefix*), void* arg);

protected:
    // +0x00 (0x10B; _Buynode0 sub_140047200, ~list sub_140046b10). Job handles:
    // AddJob<T> passes the job by address straight to push_back (no void*
    // conversion temp), and Clear sub_140153b80 is also Job::Helper::Clear.
    std::list<Job::HandlePrefix*> m_list;
    int m_flag;              // +0x10
    int m_pad14;             // +0x14
};

struct MenuSub5E0 {
    MenuSub5E0();   // sub_140677ca0 (0x670 bytes)
    ~MenuSub5E0();  // sub_140677d20
    unsigned char m_data[0x670];
};

// The title bar of the title screen's menus with its texts. Only declared. GUESS: all names.
struct MenuSub630 {
    MenuSub630();                                      // 0x1408d4290
    ~MenuSub630();                                     // 0x1408d44b0
    TtlMenuCommonTitle* GetTitle();                    // 0x1408d4540
    void* sub_1408d4570();
    const wchar_t* GetText(const wchar_t* key, int flags);  // 0x1408d45a0
    void Update(float delta);                          // 0x1408d4830

    unsigned char m_data[0x58];
};

// An object that Main deletes. Its class is not known.
class MenuSceneObj {
public:
    virtual ~MenuSceneObj() {}
};

// GUESS: names. Twenty words at Main+0xe0, cleared by a loop in their
// constructor (retail: an 8x-unrolled loop of two iterations plus four).
struct MenuSlotTable {
    MenuSlotTable() {
        for (int i = 0; i < 20; ++i) m_ptrs[i] = nullptr;
    }
    void* m_ptrs[20];
};

// What the parts of the scene's drawing (g_14158ced8) use. GUESS: all names.
struct MenuDrawParam {
    MenuDrawParam()
        : m_unk00(0), m_unk04(0), m_unk08(0), m_unk0c(0), m_unk10(0), m_unk14(0), m_unk18(0), m_unk1c(0),
          m_unk20(0), m_unk24(0), m_unk28(0), m_unk2c(0), m_unk30(0), m_unk34(0), m_unk38(0), m_unk3c(0),
          m_unk40(60.0f), m_unk44(0), m_unk48(0), m_unk4c(0), m_unk50(0) {}

    int m_unk00, m_unk04, m_unk08, m_unk0c;
    int m_unk10, m_unk14, m_unk18, m_unk1c;
    int m_unk20, m_unk24, m_unk28, m_unk2c;
    int m_unk30, m_unk34, m_unk38, m_unk3c;
    float m_unk40;
    int m_unk44, m_unk48, m_unk4c, m_unk50;
    int m_unk54, m_unk58, m_unk5c, m_unk60;  // not set by the constructor; the size is a guess
};

class Main : public MenuListenerList, public XG::Singleton<Main> {
public:
    Main();
    virtual ~Main();

    // GUESS: all names.
    void DeleteCharacter(int entry);                       // 0x140668580
    void DeleteCharacters();                               // 0x140668640
    void DeleteBackground();                               // 0x140668700
    void DeleteTitle();                                    // 0x140668b90
    void DeleteTtlTitle();                                 // 0x140668bc0
    Character* GetCharacter(int index);                    // 0x140668c10
    int GetCharacterNum();                                 // 0x140668c40
    CmnBg* GetBackground();                                // 0x140668c60
    void GetOffset(float* x, float* y, float* duration);   // 0x140668c70, the values it moves to
    Eva::IEmSpriteContainer* GetIcons();                   // 0x140668c90
    Eva::EmTextureContainer* GetIconTextures();            // 0x140668ca0
    MenuSub5E0* GetTexts();                                // 0x140668cb0
    TitleCmn* GetTitle();                                  // 0x140668cc0
    TtlMenuCommonTitle* GetTtlTitle();                     // 0x140668cd0
    void* sub_140668cf0();
    const wchar_t* GetTtlText(const wchar_t* key, int flags);  // 0x140668d10
    void RequestIcons();                                   // 0x140668d80
    void CreateBackground();                               // 0x140668d30
    void CreateTitle();                                    // 0x1406692a0
    void CreateTtlTitle();                                 // 0x140669300
    int IsBackgroundPlaying();                             // 0x140669350
    int IsOffsetReached();                                 // 0x140669370
    int CreateIcons();                                     // 0x140669390, 0 while the files load
    int GetUnk28();                                        // 0x1406694b0
    void FinalizeScene();                                  // 0x140669500
    void FinalizeBackground();                             // 0x140669570
    void LoadBackground(int kind, int unk2c);              // 0x1406695e0
    int FindCharacter(int entry);                          // 0x140669670, -1: none
    // Moves the picture of the scene sideways within a number of frames.
    void SetOffset(float x, float y, float frames);        // 0x140669700
    void sub_140669800();
    void UpdateTitle();                                    // 0x140669820
    void UpdateTtlTitle();                                 // 0x140669860

private:
    void CleanupBootAndCamera();                    // 0x140668790, undoes StartScene and brings back what was saved
    void InitializeScene(const void* param);        // 0x1406698c0
    void DrawScene(Job::HandlePrefix* job);         // 0x140669ac0, section 0x15
    void UpdateScene(Job::HandlePrefix* job);       // 0x140669e20, section 0x14
    void WaitScene(Job::HandlePrefix* job);         // 0x14066a000, until the files are there
    void StartScene();                              // 0x14066a270
    void DrawSceneEnd(Job::HandlePrefix* job);      // shares 0x14015d560, section 0x18
    void DrawBackground(Job::HandlePrefix* job);    // 0x140669ce0, section 0x17
    void UpdateBackground(Job::HandlePrefix* job);  // 0x140669dd0, section 0x14
    void WaitBackground(Job::HandlePrefix* job);    // 0x14066a0c0, section 0x14, until the files are there

    int m_unk20;                                 // +0x020 not 0: the background is drawn only if m_unk28 is set
    int m_unk24;                                 // +0x024
    int m_unk28;                                 // +0x028
    int m_unk2c;                                 // +0x02c not 0: the background is not drawn while m_unk20 is 0
    int m_unk30;                                 // +0x030
    int m_unk34;                                 // +0x034
    int m_unk38;                                 // +0x038
    int m_unk3c;                                 // +0x03c
    int m_unk40;                                 // +0x040
    int m_pad44;                                 // +0x044
    int m_has_saved48;                           // +0x048 the scene belongs to somebody else, whose state follows
    int m_bg_transparent4c;                      // +0x04c
    int m_enable50;                              // +0x050 of the post effects, the flags 0,
    int m_enable54;                              // +0x054 7,
    int m_enable58;                              // +0x058 2
    int m_enable5c;                              // +0x05c and 14
    int m_bg_fill60;                             // +0x060
    const Eva::EmCamera* m_prev_camera68;        // +0x068
    const Eva::EmCamera* m_camera70;             // +0x070
    MenuDrawParam m_draw_param78;                // +0x078
    MenuSlotTable m_slotse0;                     // +0x0e0
    SingletonObjList* m_singletons180;          // +0x180
    Battle::CharacterFileTable m_chara_files188; // +0x188 (0x20B)
    Common::SceneResourceManager m_scene_res;    // +0x1a8 (0x408B)
    std::vector<Character*> m_vec5b0;            // +0x5b0 (0x18B)
    int m_unk5c8;                                // +0x5c8
    int m_pad5cc;                                // +0x5cc
    Common::IJobSectionCallback* m_callback5d0;  // +0x5d0 of section 9
    Common::IJobSectionCallback* m_callback5d8;  // +0x5d8 of section 10
    MenuSub5E0* m_sub5e0;                        // +0x5e0
    CmnBg* m_obj5e8;                             // +0x5e8
    Job::HandlePrefix* m_listener5f0;            // +0x5f0 updates the background
    Job::HandlePrefix* m_listener5f8;            // +0x5f8 draws it
    Eva::EmVector m_vec600;                      // +0x600 offset of the scene: where the move starts
    Eva::EmVector m_vec610;                      // +0x610 and ends
    float m_offset_duration620;                  // +0x620
    float m_offset_time624;                      // +0x624
    TitleCmn* m_unk628;                          // +0x628
    MenuSub630* m_sub630;                        // +0x630
    Battle::CharacterFileTable m_chara_files638; // +0x638 (0x20B)
    Eva::EmTextureContainer* m_icon_textures658; // +0x658 CHATICON.emb
    Eva::IEmSpriteContainer* m_icons660;         // +0x660 CHATICON.ems
    MenuSceneObj* m_unk668;                      // +0x668
    XG::Monitor m_monitor;                       // +0x670
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
