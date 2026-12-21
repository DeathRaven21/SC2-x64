#include "EmitterConsole.h"
#include "Disk.h"
#include "EffectBlueprint.h"
#include "GameRules.h"
#include "RuntimeEffect.h"
#include "Sim.h"
#include "SimConsoleCommands.h"
#include "gpg/Log.h"
#include "gpg/Str.h"

namespace Moho {
std::vector<std::string> EmitterConsoleHost::List(const char* root,const char* mask,bool recurse) {
    return DISK_GetFileSystem()->List(root,mask,recurse);
}

EmitterConsole::EmitterConsole(Console& console,SimConsoleContext& context)
    : mContext(context),
      mCreate(console,"EFX_CreateEmitterWindow","Create emitter control window",
              [this](const ConsoleArgs& args) { Open(args,false); }),          // 0x1077650
      mTrim(console,"EFX_SaveTrimmedEmitters","Saves out emitter data with reduced data.",
            [this](const ConsoleArgs& args) { Open(args,true); })              // 0x1077690
{}

void EmitterConsole::Open(const ConsoleArgs& args,bool trim) {
    if (!mHost) return;
    auto position=mContext.cursor;
    auto& selected=mContext.selected;
    auto first=selected.begin();
    while (first!=selected.end() && !first->second.Get()) first=selected.erase(first);
    auto* entity=first!=selected.end() && args.size()>=2?first->second.Get():nullptr;
    const char* bone=entity?args[1].c_str():nullptr;
    auto frame=std::make_unique<WEmitterWx>(*mWindows,*mHost,position,entity,bone);
    if (trim) SaveTrimmed(*frame,position);
    mHost->ShowEmitter(std::move(frame),true);
}

void EmitterConsole::SaveTrimmed(WEmitterWx& frame,const gpg::Vector3& position) {
    // The frame owns one simulation acquisition. The batch loop takes
    // another, releasing it before the host shows the completed frame.
    auto& sim=mHost->AcquireSim();
    struct Release {
        EmitterConsoleHost& host;
        ~Release() { host.ReleaseSim(); }
    } release{*mHost};
    auto& preview=frame.Preview();
    IEffect* effect=nullptr;
    for (const auto& file:mHost->List("/effects/Emitters","*_emit.bp",true)) {
        gpg::LOG_Printf("Saving trimmed emitter: %s",file.c_str());
        auto* bp=sim.mRules->FindEffect(RResId(file.c_str()));
        if (!bp) continue;
        if (bp->AsEmitter())
            effect=sim.mEffects->CreateAtPosition(position,file.c_str(),-1,true);
        if (!effect) continue;
        auto path=gpg::STR_Utf8ToWide(mHost->Resolve(file.c_str()).c_str());
        auto name=gpg::STR_Utf8ToWide(bp->mBlueprintId.mName.c_str());
        preview.mBlueprint=file;
        preview.mEffect.Set(effect);
        preview.Populate();
        auto split=name.rfind(L'_');
        if (split==std::wstring::npos) name.clear();
        else name.erase(split);
        auto slash=name.rfind(L'/');
        if (slash!=std::wstring::npos) name.erase(0,slash+1);
        preview.Write(path,name);
        preview.Apply();
        auto* runtime=dynamic_cast<CEffectImpl*>(effect);
        (runtime?runtime->mOwner:sim.mEffects)->Destroy(*effect);
    }
}
} // namespace Moho
