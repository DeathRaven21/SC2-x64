#include "SimConsole.h"
#include "ArmyDebugCommands.h"
#include "EffectConsole.h"
#include "NavigationConsole.h"
#include "UnitDebugCommands.h"
#include "SimDebugCommands.h"
#include "SimOverlayCommand.h"
#include "Sim.h"
#include "SimVectorCount.h"
#include "Entity.h"
#include "EntityDB.h"
#include "EntityRuntime.h"
#include "SimArmy.h"
#include "AiReconDB.h"
#include "PhysicsCommands.h"
#include "ResourceManager.h"
#include "ScaResource.h"
#include "gpg/Log.h"
#include "gpg/CStringLess.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <map>
#include <stdexcept>

namespace Moho {
namespace {
struct Less {
    bool operator()(const std::string& a,const std::string& b) const {
        return gpg::CStringLessNoCase{}(a.c_str(),b.c_str());
    }
};
struct Registry {
    std::map<std::string,CSimConCommand*,Less> commands;
    unsigned next=0;
};
Registry& Commands() {
    static Registry registry;
    return registry;
}

void Purge(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {                 // 0x76d760
    if (!SIM_CheckCheats(sim)) return;
    if (args.size()<2) {
        SIM_Message(sim,"Usage: purge <type> [army]");
        return;
    }
    auto* db=sim.mEntities;
    if (!db) return;
    const char* name=args[1].c_str();
    int army=args.size()>2 ? std::atoi(args[2].c_str()) : -1;
    if (!_stricmp(name,"all") || !_strnicmp(name,"entity",4)) {
        // The full pass ignores the optional army and skips recon blips.
        for (const auto& entry:db->Entries())
            if (auto* e=entry.second; e && !e->AsBlip()) MarkDestroyed(*e);
        return;
    }

    unsigned type;
    if (!_strnicmp(name,"projectile",4)) type=1;
    else if (!_strnicmp(name,"unit",4)) type=0;
    else if (!_strnicmp(name,"shield",6)) type=4;
    else if (!_strnicmp(name,"other",5)) type=5;
    else if (!_strnicmp(name,"prop",4)) type=2;
    else {
        SIM_Message(sim,"Unknown type %s",name);
        return;
    }

    auto range=db->ByType(type);
    if (army>=0) {
        // In the original the army is incremented before ORing in the type.
        // Stop at an inverted interval instead of incrementing past end().
        unsigned first=((type<<8)|unsigned(army)) & 0xfff;
        unsigned last=((type<<8)|(unsigned(army)+1)) & 0xfff;
        if (first>=last) return;
        range={db->ArmyRange(first).first,db->ArmyRange(last).first};
    }
    for (const auto& entry:range)
        if (entry.second) MarkDestroyed(*entry.second);
}

void ReconFlush(Sim& sim,const ConsoleArgs&,SimCommandArgs) {               // 0x6809f0
    auto count=sim.mArmies.size();
    for (std::size_t i=0;i<count;++i) {
        auto* db=static_cast<CAiReconDBImpl*>(sim.mArmies[i]->GetRecon());
        db->ClearAll();
    }
}

void DumpSCAInfo(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {            // 0x71a420
    if (args.empty()) {
        SIM_Message(sim,"Insufficient args: got %i, expected %i",0,1);
        return;
    }
    // The original checks only that the command name is present, then
    // reads the second string. Treat an absent filename as empty.
    const char* name=args.size()>1?args[1].c_str():"";
    if (!*name) {
        SIM_Message(sim,"DumpSCAInfo: Got empty filename");
        return;
    }
    auto clip=GetScaResource(ResourceManager::Get(),name);
    if (!clip) {
        SIM_Message(sim,"DumpSCAInfo: Couldn't find anim");
        return;
    }
    const auto& header=clip->Header();
    gpg::LOG_Printf("Information for animation: %s",name);
    gpg::LOG_Printf("Number of bones: %d",int(header.bones));
    gpg::LOG_Printf("Number of frames: %d",int(header.frames));
    gpg::LOG_Printf("Duration: %f",double(header.duration));
    if (int(header.bones)>0) {
        gpg::LOG_Printf("Bone Names:");
        for (unsigned i=0;i<header.bones;++i) {
            auto* bone=clip->BoneName(i);
            if (!bone) break;
            gpg::LOG_Printf("%s",bone);
        }
    }
}

using Variables=std::vector<std::unique_ptr<CSimConVarBase>>;
template<class T> void Add(Variables& out,const char* name,bool unrestricted,T value) {
    out.push_back(std::make_unique<TSimConVar<T>>(name,unrestricted,std::move(value)));
}
} // namespace

CSimConCommand::CSimConCommand(const char* name,bool unrestricted)
    : mName(name),mUnrestricted(unrestricted) {
    // 0x8628c0 indexes by name, then 0x861e29 overwrites the stored pointer.
    Commands().commands[mName]=this;
}
CSimConCommand::~CSimConCommand() {
    Commands().commands.erase(mName);                                         // 0x8629e0
}
CSimConCommand* CSimConCommand::Find(const std::string& name) {
    auto& commands=Commands().commands;
    auto it=commands.find(name);                                               // 0x862a40
    return it==commands.end() ? nullptr : it->second;
}

CSimConVarBase::CSimConVarBase(const char* name,bool unrestricted)
    : CSimConCommand(name,unrestricted),mIndex(Commands().next++) {}

CSimConVarInstanceBase& CSimConVarBase::Instance(Sim& sim) const {
    auto& slots=sim.mConsole.mValues;
    if (mIndex>=slots.size()) slots.resize(SimVectorCount<4>(Commands().next)); // 0x8802e0, 0x884030
    auto& slot=slots[mIndex];
    if (!slot) slot=Create();
    return *slot;
}

void CSimConVarBase::Execute(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {
    Instance(sim).Apply(args);
}

void SIM_Message(Sim& sim,const char* format,...) {
    std::va_list args;
    va_start(args,format);
    try {
        sim.mConsole.mMessages.push_back(gpg::STR_VPrintf(format,args));
    } catch (...) {
        va_end(args);
        throw;
    }
    va_end(args);
}

const char* SIM_CommandSender(const Sim& sim) {
    const auto& c=sim.mConsole;
    return c.mSender==0xff || c.mSender>=c.mNames.size() ? "???" : c.mNames[c.mSender].c_str();
}

bool SIM_CheckCheats(Sim& sim) {
    auto& c=sim.mConsole;
    auto& senders=c.mRequesters;
    if (c.mSender!=0xff && std::find(senders.begin(),senders.end(),c.mSender)==senders.end())
        senders.push_back(c.mSender);
    sim.mSync.Update(&c.mCheatsEnabled,1);
    return c.mCheatsEnabled;
}

void SIM_ExecuteCommand(Sim& sim,const char* text,SimCommandArgs context) {
    SIM_RegisterVariables();
    std::string line=text?text:"";
    ConsoleArgs args;
    while (!line.empty()) {
        std::string remainder;
        ParseConsoleCommand(line.c_str(),args,remainder);
        if (!args.empty()) {
            auto* command=CSimConCommand::Find(args[0]);
            if (!command) {
                SIM_Message(sim,"Unknown sim command '%s' [invoked by %s]",
                    args[0].c_str(),SIM_CommandSender(sim));
            } else {
                const bool unrestricted=command->mUnrestricted;
                if (!unrestricted) {
                    if (!SIM_CheckCheats(sim)) return;
                    SIM_Message(sim,"%s: %s",SIM_CommandSender(sim),JoinConsoleArgs(args).c_str());
                }
                try {
                    command->Execute(sim,args,context);
                } catch (const std::exception& e) {
                    if (!unrestricted)
                        SIM_Message(sim,"error running sim console command %s: %s",text,e.what());
                }
            }
        }
        line=std::move(remainder);
    }
}

void SIM_RegisterVariables() {
    // Keep the original registration order. The simulation indexes slots
    // by registration ordinal and allocates the values on demand.
    static const auto variables=[] {
        Variables vars;
        Add<bool>(vars,"AI_RunOpponentAI",true,true);                            // 0x106c5c0
        Add<int>(vars,"AI_DebugArmyIndex",true,-1);                              // 0x106c640
        Add<bool>(vars,"AI_RenderDebugAttackVectors",true,false);                // 0x106c6c0
        Add<bool>(vars,"AI_RenderDebugPlayableRect",true,false);                 // 0x106c740
        Add<bool>(vars,"AI_DebugPathGraphs",true,false);                         // 0x106c7c0
        Add<int>(vars,"AI_DebugPathGraphs_Type",true,0);                         // 0x106c840
        Add<bool>(vars,"AI_DebugCollision",false,false);                         // 0x106c8c0
        Add<bool>(vars,"AI_DebugPlatoons",false,false);                          // 0x106c940
        Add<bool>(vars,"AI_DebugIgnorePlayableRect",false,false);                // 0x106c9c0
        Add<bool>(vars,"gpnav_DebugPaths",false,false);                          // 0x106dd50
        Add<bool>(vars,"gpnav_FailDumps",false,false);                           // 0x106ddd0
        Add<bool>(vars,"ai_InstaBuild",false,false);                             // 0x1070d10
        Add<bool>(vars,"ai_FreeBuild",false,false);                              // 0x1070d90
        Add<float>(vars,"NeedRefuelThresholdRatio",false,0.2f);                  // 0x1074ae0
        Add<float>(vars,"NeedRepairThresholdRatio",false,0.75f);                 // 0x1074b60
        Add<bool>(vars,"gpnav_ShowCostField",false,false);                       // 0x1076cc0
        Add<bool>(vars,"gpnav_ShowFlowField",false,false);                       // 0x1076d40
        Add<bool>(vars,"gpnav_ShowAgentIds",false,false);                        // 0x1076dc0
        Add<bool>(vars,"gpnav_ShowHGrid",false,false);                           // 0x1076e40
        Add<bool>(vars,"gpnav_ShowPathWork",false,false);                        // 0x1076ec0
        Add<bool>(vars,"gpnav_ShowGroups",false,false);                          // 0x1076f40
        Add<bool>(vars,"NoDamage",false,false);                                  // 0x1078050
        Add<float>(vars,"tree_AccelFactor",false,0.1f);                          // 0x1078c50
        Add<float>(vars,"tree_SpringFactor",false,0.5f);                         // 0x1078cd0
        Add<float>(vars,"tree_DampFactor",false,0.5f);                           // 0x1078d50
        Add<float>(vars,"tree_UprootFactor",false,0.1f);                         // 0x1078dd0
        Add<bool>(vars,"ShowRaisedPlatforms",true,false);                        // 0x1079cf0
        Add<bool>(vars,"ShowUnitSnapToGround",true,false);                       // 0x1079d70
        Add<bool>(vars,"ren_ShowAnimTreeState",true,false);                      // 0x1079df0
        Add<float>(vars,"RandomElevationOffset",false,1.0f);                     // 0x107a470
        Add<float>(vars,"AirLookAheadMult",false,1.0f);                          // 0x107aa40
        Add<bool>(vars,"ShowAirHeight",false,false);                             // 0x107aac0
        Add<bool>(vars,"dbg_BombDropZone",false,false);                          // 0x107c450
        Add<int>(vars,"path_ArmyBudget",false,1000);                             // 0x107d940
        Add<bool>(vars,"imap_debug",false,false);                                // 0x107e210
        Add<bool>(vars,"imap_debug_grid",false,false);                           // 0x107e290
        Add<int>(vars,"imap_debug_grid_type",false,0);                           // 0x107e310
        Add<int>(vars,"imap_debug_grid_army",false,-1);                          // 0x107e390
        Add<bool>(vars,"gpnav_Stats",false,false);                               // 0x107e7d0
        Add<bool>(vars,"sim_TestVarBool",false,false);                           // 0x107f2f0
        Add<int>(vars,"sim_TestVar",false,0);                                    // 0x107f370
        Add<unsigned char>(vars,"sim_TestVarUByte",false,0);                     // 0x107f3f0
        Add<float>(vars,"sim_TestVarFloat",false,0.0f);                          // 0x107f470
        Add<std::string>(vars,"sim_TestVarStr",false,"yea!");                    // 0x107f4f0
        Add<bool>(vars,"path_BackgroundUpdate",false,true);                      // 0x107fc00
        Add<int>(vars,"path_BackgroundBudget",false,1000);                       // 0x107fc80
        Add<int>(vars,"sim_ChecksumPeriod",false,50);                            // 0x107fd00
        Add<int>(vars,"sim_SyncLogCount",false,100);                             // 0x107fd80
        Add<bool>(vars,"EnableQuickResearch",false,true);                        // 0x1081b80
        Add<float>(vars,"AI_NeuralCutoffAir",false,0.5f);                        // 0x1082b20
        Add<int>(vars,"AI_NeuralRethinkTimeAir",false,135);                      // 0x1082ba0
        Add<bool>(vars,"AI_AnnounceNeuralAirWeights",false,false);               // 0x1082c20
        Add<float>(vars,"AI_NeuralFriendMultAir",false,0.0f);                    // 0x1082ca0
        Add<float>(vars,"AI_NeuralCutoff",false,0.5f);                           // 0x1082d90
        Add<bool>(vars,"AI_AnnounceNeuralWeights",false,false);                  // 0x1082e10
        Add<int>(vars,"AI_NeuralRethinkTime",false,35);                          // 0x1082e90
        Add<bool>(vars,"AI_NeuralUseRandom",false,false);                        // 0x1082f10
        Add<float>(vars,"AI_NeuralFriendMult",false,0.0f);                       // 0x1082f90
        Add<float>(vars,"AI_NeuralCutoffNaval",false,0.5f);                      // 0x1083080
        Add<int>(vars,"AI_NeuralRethinkTimeNaval",false,35);                     // 0x1083100
        Add<bool>(vars,"AI_AnnounceNeuralNavalWeights",false,false);             // 0x1083180
        Add<float>(vars,"AI_NeuralFriendMultNaval",false,0.0f);                  // 0x1083200
        Add<bool>(vars,"ai_debug_expansion",false,false);                        // 0x1085230
        Add<bool>(vars,"ai_debug_attackpaths",false,false);                      // 0x10852b0
        Add<bool>(vars,"AI_NeuralNetDebug",false,false);                         // 0x1085330
        Add<bool>(vars,"ai_debug_econ",false,false);                             // 0x10853b0
        Add<bool>(vars,"ai_debug_recon",false,false);                            // 0x1085430
        Add<bool>(vars,"ai_debug_enemypicker",false,false);                      // 0x10857a0
        Add<bool>(vars,"ai_debug_distress",false,false);                         // 0x1085820
        return vars;
    }();
    static CSimConFunc flush("ReconFlush",false,ReconFlush);                  // 0x106f480
    static CSimConFunc dump("DumpSCAInfo",false,DumpSCAInfo);                // 0x1075a40
    static CSimConFunc purge("Purge",false,Purge);                            // 0x1078350
    EFFECT_RegisterCommands();
    SIM_RegisterDebugCommands();
    SIM_RegisterUnitDebugCommands();
    SIM_RegisterArmyDebugCommands();
    SIM_RegisterOverlayCommands();
    NAV_RegisterCommands();
    PHYS_RegisterCommands();
}

bool& SIM_EnableQuickResearch(Sim& sim) {
    SIM_RegisterVariables();
    auto* setting=dynamic_cast<TSimConVar<bool>*>(CSimConCommand::Find("EnableQuickResearch"));
    if (!setting) throw std::logic_error("EnableQuickResearch is missing or has the wrong type");
    return setting->Get(sim);
}

bool& SIM_RunOpponentAI(Sim& sim) {
    SIM_RegisterVariables();
    auto* setting=dynamic_cast<TSimConVar<bool>*>(CSimConCommand::Find("AI_RunOpponentAI"));
    if (!setting) throw std::logic_error("AI_RunOpponentAI is missing or has the wrong type");
    return setting->Get(sim);
}
} // namespace Moho
