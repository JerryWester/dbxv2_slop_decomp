#pragma once

namespace XG {
namespace Game { namespace Common { struct OggyUiPrefix; }}
// GUESS: method names and signatures; RTTI gives the class names. Textures that
// a movie can use under a name, grouped by movie file id.
class OggyTextureSet {
public:
    virtual void SetCount(unsigned int count) = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void SetTexture(unsigned int index, const wchar_t* name, void* texture, unsigned int width,
                            unsigned int height) = 0;  // +0x18
};

// GUESS: distinct borrowed result of manager slot12. Only slots0/2 are observed;
// slot1 is unknown. No full extent, ownership or relationship to OggyTextureSet
// is recovered. Names/text retain the MsgData API's opaque pointer contract.
class OggyManagerSlot12Object {
public:
    virtual void vf00(int value) = 0;
    virtual void vf01() = 0;  // Unreviewed placeholder, +0x08.
    virtual void vf02(int mapped, const void* name, const void* text) = 0;  // +0x10
};
static_assert(sizeof(OggyManagerSlot12Object) == 8, "Observed vptr-only borrowed prefix");

class OggyManager {
public:
    virtual ~OggyManager();
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual OggyManagerSlot12Object* vf12(int id) = 0;  // +0x60, GUESS contract
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual OggyTextureSet* GetTextureSet(int id) = 0;  // +0x88
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    // GUESS: names. SaveIcon and TextDrawMulti observe these movie services.
    virtual Game::Common::OggyUiPrefix* CreateMovie(const void* movie, unsigned int movie_size,
                                                   const void* textures, unsigned int texture_size) = 0;  // +0xa8
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void ReleaseMovie(Game::Common::OggyUiPrefix* movie) = 0;  // +0xc8
};

class COggyMutex;
class COggyPlayer;
struct OggyRect;

class COggyManager : public OggyManager {
public:
    COggyMutex* GetMutex();  // 0x140793b80
    // GUESS: names, from the calls COggyPlayer makes.
    const void* GetPlayerConfig();            // 0x140793b60
    void SelectTextTranslate(int index);      // 0x1407940b0
    void ClearTextTranslate();                // 0x140792bb0
    void SelectTextureSet(int index);         // 0x1407941b0
    void ClearTextureSet();                   // 0x140792bd0
    void QueueDraw(void* context, COggyPlayer* player, void (*callback)(void* player, void* payload), void* payload,
                   void* region_a, void* region_b, int unknown6, int unknown7, const OggyRect* clip);  // 0x140793490
};

class COggyMutexLocker {
public:
    explicit COggyMutexLocker(COggyMutex* mutex);  // 0x1407944e0
    virtual ~COggyMutexLocker();                   // 0x140794540

private:
    COggyMutex* m_mutex;
};

OggyManager* sub_140790710();  // GUESS: the current manager
}  // namespace XG
