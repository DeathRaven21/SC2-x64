#include "SimOverlayCommand.h"
#include "DebugCollision.h"
#include "DebugGpNav.h"
#include "DebugGrid.h"
#include "DebugWeapons.h"
#include "Sim.h"
#include "SimConsole.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
using Descriptor=RDebugOverlayClass;

void Describe(Sim& sim,const Descriptor& type) {
    SIM_Message(sim,"  %s - %s",type.Label(),type.Help());
}

void Toggle(Sim& sim,Descriptor& type) {
    auto& active=sim.mDebugOverlays;
    auto it=std::find_if(active.begin(),active.end(),
        [&](const auto& overlay) { return overlay->GetClass()==&type; });
    if (it!=active.end()) {
        (*it)->Unlink();
        active.erase(it);
        return;
    }
    auto ref=gpg::REF_UpcastStatic(type.NewRef(),gpg::RTYPE_Of<RDebugOverlay>());
    std::shared_ptr<RDebugOverlay> overlay(static_cast<RDebugOverlay*>(ref.mObj));
    active.push_back(std::move(overlay));
    SIM_BindDebugOverlays(sim);
}

void DebugOverlay(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {          // 0x7338e0
    // The callback repeats the dispatcher's check, including the sync byte.
    if (!SIM_CheckCheats(sim)) return;
    if (args.size()>2) {
        SIM_Message(sim,"usage: %s [name]",args.front().c_str());
        return;
    }
    auto& root=Descriptor::Registry();
    if (args.size()==2) {
        const char* name=args[1].c_str();
        auto length=std::strlen(name);
        std::vector<Descriptor*> matches;
        for (auto* node=root.mNext;node!=&root;node=node->mNext) {
            auto* type=static_cast<Descriptor*>(node);
            if (!_stricmp(name,type->Label())) {
                Toggle(sim,*type);
                return;
            }
            if (!_strnicmp(type->Label(),name,length)) matches.push_back(type);
        }
        if (matches.size()==1) {
            Toggle(sim,*matches.front());
            return;
        }
        if (!matches.empty()) {
            SIM_Message(sim,"Ambiguous debug overlay: %s.",name);
            SIM_Message(sim,"Could be any of:");
            for (auto* type:matches) Describe(sim,*type);
            return;
        }
        SIM_Message(sim,"Unknown debug overlay: %s",name);
    }
    SIM_Message(sim,"Available overlays");
    for (auto* node=root.mNext;node!=&root;node=node->mNext)
        Describe(sim,*static_cast<Descriptor*>(node));
}
} // namespace

void SIM_BindDebugOverlays(Sim& sim) {
    if (!sim.mBeatServices) return;
    // In the original the listener list belongs to Sim. Native hosts can
    // supply or replace its beat driver after the command has been issued.
    auto* root=&sim.mBeatServices->mListeners;
    for (const auto& overlay:sim.mDebugOverlays) {
        auto* node=root->mNext;
        while (node!=root && node!=overlay.get()) node=node->mNext;
        if (node==root) overlay->MoveToTailOf(root);
    }
}

void SIM_RegisterOverlayCommands() {
    static CSimConFunc command("dbg",false,DebugOverlay);                     // 0x10770c0
    static const bool initialized=[] {
        RegisterCollisionOverlay();
        RegisterGpNavOverlay();
        RegisterGridOverlays();
        RegisterWeaponsOverlay();
        // Descriptors join the registry on their first type lookup.
        gpg::RTYPE_Of<RDebugCollision>();
        gpg::RTYPE_Of<RDebugGpNav>();
        gpg::RTYPE_Of<RDebugGrid>();
        gpg::RTYPE_Of<RDebugRadar>();
        gpg::RTYPE_Of<RDebugWeapons>();
        return true;
    }();
    (void)initialized;
}
} // namespace Moho
