#pragma once
#include "XG/Api.h"
#include "Eva/CoreStores.h"

namespace XG {
namespace Eva {

class IEmZip;

class XGCORE_API IEmZipSystem {
public:
    IEmZipSystem();
    virtual void Uninstantiate();

    static EmResult Initialize();
    static IEmZip* CreateJob();
    static void ReleaseJob(IEmZip* job);
    static void Execute();
    static int GetProcessSize();
    static int GetProgressSize();
    static void ResetProgress();

protected:
    virtual ~IEmZipSystem();
};

}  // namespace Eva
}  // namespace XG
