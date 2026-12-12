#pragma once

namespace XG {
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
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual OggyTextureSet* GetTextureSet(int id) = 0;  // +0x88
};

class COggyMutex;

class COggyManager : public OggyManager {
public:
    COggyMutex* GetMutex();  // 0x140793b80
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
