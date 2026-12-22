#pragma once
#include "BlueprintType.h"
#include "PlatoonTask.h"
#include "gpg/Archive.h"

namespace Moho::plan_archive {
// Thread-owned plans have a blank constructor in addition to the live
// constructor which pushes a child onto an existing task stack. The
// archive restores the links only after it has read the complete stack.
template<class T,bool hasConstructHelper=true,int version=0>
void Register(const char* name,const char* descriptor,
              typename gpg::SerSaveLoadHelper<T>::LoadFn load,
              typename gpg::SerSaveLoadHelper<T>::SaveFn save) {
    static BlueprintType<T> type(name,descriptor,[](auto& t) {
        t.mVersion=version;
        t.Defaults();
        t.template Base<PlatoonTask>();
    });
    if constexpr (hasConstructHelper) {
        static gpg::SerConstructHelper<T> create(
            [](gpg::ReadArchive*,int,gpg::RRef*,gpg::SerConstructResult* out) {
                out->SetUnowned(gpg::REF_MakeDynamic(new T),0);
            },[](void* p) { delete static_cast<T*>(p); });
    }
    static gpg::SerSaveLoadHelper<T> transfer(load,save);
}

void RegisterAir();
void RegisterStructures();
void RegisterSurface();
void RegisterSilos();
void RegisterTravel();
void RegisterCommander();
void RegisterScouts();
void RegisterNeural();
void RegisterEngineers();
void RegisterGuards();
} // namespace Moho::plan_archive
