#include "LuaDoc.h"
#include "CategoryLua.h"
#include "CommandLine.h"
#include "DiskBootstrap.h"
#include "DiskLua.h"
#include "DoScript.h"
#include "Localization.h"
#include "LuaConsole.h"
#include "LuaLog.h"
#include "LuaOrientation.h"
#include "LuaTask.h"
#include "LuaVectorMath.h"
#include "LuaVectors.h"
#include "LuaUtility.h"
#include "PerformanceLua.h"
#include "PrefetchSet.h"
#include "ScrPause.h"
#include "ScriptColor.h"
#include "SimulationTime.h"
#include "SoundLua.h"
#include "gpg/Log.h"
#include <algorithm>
#include <memory>
#include <tuple>

namespace Moho {
namespace {
void WriteGroup(const LuaInitGroup& group) {                                   // 0x500eb0
    gpg::LogContext outer(group.Name());
    using Entry=std::tuple<std::string,std::string,std::string>;
    std::vector<Entry> entries;
    entries.reserve(100);
    for (auto* f=group.First();f;f=f->Next()) {
        if (f->Help() && f->Name() && f->Category())
            entries.emplace_back(f->Category(),f->Name(),f->Help());
    }
    std::sort(entries.begin(),entries.end());                                  // 0x50bdc0
    for (auto i=entries.begin();i!=entries.end();) {
        const auto& category=std::get<0>(*i);
        auto label=std::string(group.Name())+'.'+category;
        gpg::LogContext middle(label.c_str());
        do {
            gpg::LogContext inner(std::get<1>(*i).c_str());
            gpg::LOG_Printf("%s",std::get<2>(*i).c_str());
            ++i;
        } while (i!=entries.end() && std::get<0>(*i)==category);
        // 0x5012b9 advances the same index again. This skips one entry
        // after the category, even when it was a category of its own.
        if (i!=entries.end()) ++i;
    }
}

// These descriptors are for documentation only. There is no Lua VM or
// borrowed service context at console startup.
struct DefaultDocs {
    LuaInitGroups groups;
    SoundLuaBindings sounds{groups};
    CategoryLuaBindings categories{groups};
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;

    void Add(LuaInitGroup& group,const LuaBinding& binding,const char* category="<global>") {
        forms.push_back(std::make_unique<CScrLuaBinder>(group,binding,category));
    }
    template<std::size_t N> void Add(LuaInitGroup& group,const LuaBinding (&entries)[N]) {
        for (const auto& entry:entries) Add(group,entry);
    }
    DefaultDocs() {
        Add(groups.core,PerformanceLua::bindings);
        Add(groups.core,CommandLine::bindings);
        Add(groups.user,Console::bindings);
        Add(groups.user,LuaConsole::bindings);
        Add(groups.core,DiskBindings);
        Add(groups.core,LocalizationBindings);
        Add(groups.core,PrefetchBindings[0]);
        Add(groups.core,PrefetchBindings[1],"CPrefetchSet");
        Add(groups.core,PrefetchBindings[2],"CPrefetchSet");
        Add(groups.core,ScriptColorBindings);
        Add(groups.core,ScrTraceBinding);
        Add(groups.core,CScriptObject::IsDestroyed);
        Add(groups.core,CLuaTask::Bindings);
        Add(groups.user,LuaPrintBinding);
        Add(groups.core,LuaLogBindings);
        Add(groups.core,DoScriptBindings);
        Add(groups.core,LuaVectorBindings);
        Add(groups.core,LuaVectorMathBindings);
        Add(groups.core,LuaUtilityBindings);
        Add(groups.core,LuaOrientationBindings);
        Add(groups.core,SecondsPerTickBinding);
        Add(groups.unsafe,DiskFolderBinding);
    }
};
} // namespace

void WriteLuaDoc(const LuaInitGroups& groups) {
    for (auto* g=groups.Head();g;g=g->Next()) WriteGroup(*g);
}

LuaDocCommand::LuaDocCommand(Console& console,const LuaInitGroups* groups)
    : mCommand(console,"LUADOC","Dump out documentation for Lua functions",
               [groups](const ConsoleArgs&) {
                   if (groups) WriteLuaDoc(*groups);
                   else {
                       static const DefaultDocs defaults;
                       WriteLuaDoc(defaults.groups);
                   }
               }) {}
} // namespace Moho
