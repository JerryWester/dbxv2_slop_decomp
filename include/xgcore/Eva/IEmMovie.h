#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"

namespace XG {
namespace Eva {

struct EmMovieCreateParameter;
struct EmMovieInfo;
struct EmMovieTexture;

// Slot names are guesses from the player of the DLL (EmMoviePlayer) unless
// exported (GetPlayerNum, Create).
class XGCORE_API IEmMovie {
public:
    IEmMovie();
    virtual ~IEmMovie();                                                   // [0] +0x00
    virtual int Initialize() = 0;                                          // [1] +0x08
    virtual void Finalize() = 0;                                           // [2] +0x10
    virtual void* vf18() { return nullptr; }                               // [3] +0x18
    virtual unsigned int GetPlayerNum() const;                             // [4] +0x20
    virtual ErrorCode Create(const EmMovieCreateParameter& param);         // [5] +0x28
    virtual void Destroy() {}                                              // [6] +0x30
    virtual void Play() {}                                                 // [7] +0x38
    virtual void Stop() {}                                                 // [8] +0x40
    virtual void Pause(int pause) { (void)pause; }                         // [9] +0x48
    virtual int IsPaused() { return 1; }                                  // [10] +0x50
    virtual void Update() {}                                               // [11] +0x58
    virtual void Seek(double seconds) { (void)seconds; }                   // [12] +0x60
    virtual int IsEnd() { return 1; }                                      // [13] +0x68
    virtual void SetVolume(float volume) { (void)volume; }                 // [14] +0x70
    virtual void vf78(int, int) {}                                         // [15] +0x78
    virtual const EmMovieInfo* GetInfo() = 0;                              // [16] +0x80
    virtual EmMovieTexture* GetTexture(int index) { (void)index; return nullptr; }  // [17] +0x88
    virtual int IsInitialized() = 0;                                       // [18] +0x90

    static IEmMovie* GetInstance();
};

}  // namespace Eva
}  // namespace XG
