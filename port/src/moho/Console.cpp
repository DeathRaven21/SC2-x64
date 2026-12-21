#include "Console.h"
#include "gpg/CStringLess.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cstdarg>
#include <cstring>
#include <utility>

namespace Moho {

bool Console::Less::operator()(const std::string& a,const std::string& b) const {
    return gpg::CStringLessNoCase{}(a.c_str(),b.c_str());
}

CConCommand::CConCommand(Console& console,const char* name,const char* help)
    : mConsole(console),mName(name?name:""),mHelp(help?help:""),mNamed(name!=nullptr) {
    // 0x422320 keeps the first registration for a given spelling.
    if (mNamed) console.mCommands.emplace(mName,this);
}
CConCommand::~CConCommand() { // 0x4224f0, 0x422450
    // The original unregisters by name, even for a duplicate command.
    if (mNamed) mConsole.mCommands.erase(mName);
}

CConFunc::CConFunc(Console& console,const char* name,const char* help,Callback callback)
    : CConCommand(console,name,help),mCallback(std::move(callback)) {} // 0x422510
void CConFunc::Execute(const ConsoleArgs& args) { mCallback(args); } // 0x422540

CConAlias::CConAlias(Console& console,const char* name,const char* help,const char* command)
    : CConCommand(console,name,help),mCommand(command) {} // 0x422550

// Avoid unbounded expansion of cyclic aliases or a saved repeat command.
struct ActiveCommand {
    bool& active;
    explicit ActiveCommand(bool& flag) : active(flag) { active=true; }
    ~ActiveCommand() { active=false; }
};

void CConAlias::Execute(const ConsoleArgs& args) { // 0x4225f0
    if (mExpanding) return;
    ActiveCommand active(mExpanding);
    std::string command=mCommand;
    if (args.size()>1) {
        command+=' ';
        command+=JoinConsoleArgs(ConsoleArgs(args.begin()+1,args.end()));
    }
    mConsole.Execute(command.c_str());
}

CConCommand* Console::Find(const char* name) const { // 0x4212a0, 0x423870
    if (!name) return nullptr;
    auto found=mCommands.find(name);
    return found==mCommands.end() ? nullptr : found->second;
}
ConsoleArgs Console::Complete(const char* prefix) const { // 0x420910
    ConsoleArgs names;
    if (!prefix || !*prefix) return names;
    const auto length=std::strlen(prefix);
    for (auto it=mCommands.lower_bound(prefix);it!=mCommands.end();++it) {
        if (_strnicmp(prefix,it->first.c_str(),length)) break;
        names.push_back(it->first);
    }
    return names;
}
void Console::AppendCommands(std::string& text,bool verbose) const { // 0x420790
    if (verbose) text+=gpg::STR_Printf("%d console commands available:\n",int(mCommands.size()));
    for (const auto& entry:mCommands) {
        const auto* cmd=entry.second;
        if (verbose) text+=gpg::STR_Printf("  %s - %s\n",cmd->Name(),cmd->Help());
        else text+=gpg::STR_Printf("%s\n",cmd->Name());
    }
}
void Console::Execute(const char* text) { // 0x420dc0
    std::string line=text?text:"";
    while (!line.empty()) {
        ConsoleArgs args;
        std::string remainder;
        ParseConsoleCommand(line.c_str(),args,remainder);
        if (!args.empty()) {
            if (auto* command=Find(args.front().c_str())) command->Execute(args);
            else ConsolePrint("Unknown console command \"%s\"",args.front().c_str());
        }
        line=std::move(remainder);
    }
}
void Console::ExecuteFormat(const char* format,...) { // 0x421000
    va_list args;
    va_start(args,format);
    auto text=gpg::STR_VPrintf(format,args);
    va_end(args);
    Execute(text.c_str());
}
void Console::ExecuteSave(const char* text) { // 0x421130
    if (!text || !*text) return;
    mHistory.insert(mHistory.begin(),std::string(text));
    if (mHistory.size()>100) mHistory.pop_back();
    Execute(mHistory.front().c_str());
}
void Console::ExecuteLast() { // 0x421250, 0x423060
    if (mHistory.empty() || mRepeating) return;
    ActiveCommand active(mRepeating);
    Execute(mHistory.front().c_str());
}

static int ConExecute(lua_State* state) { // 0x420d00, 0x420d90
    auto& console=*static_cast<Console*>(LuaBindingContext(state));
    console.Execute(LuaArgument(state,1).ToString());
    return 0;
}
static int ConExecuteSave(lua_State* state) { // 0x421080, 0x421110
    auto& console=*static_cast<Console*>(LuaBindingContext(state));
    console.ExecuteSave(LuaArgument(state,1).ToString());
    return 0;
}
const LuaBinding Console::bindings[2]={ // 0x420d30, 0x4210b0
    {"ConExecute","ConExecute('command string') -- Perform a console command",ConExecute},
    {"ConExecuteSave","ConExecuteSave('command string') -- Perform a console command, saved to stack",ConExecuteSave}
};
void Console::Register(lua_State* state) {
    RegisterLuaBindings(state,bindings,2,this);
}

static void Echo(const ConsoleArgs& args) { // 0x422d40
    if (args.size()<2) return;
    std::string text=args[1];
    for (std::size_t i=2;i<args.size();++i) {
        text+=' ';
        text+=args[i];
    }
    ConsolePrint("%s",text.c_str());
}

ConsoleCommands::ConsoleCommands(Console& console)
    : mEcho(console,"CON_Echo","Echo out input to function.",Echo),
      mList(console,"CON_ListCommands","List all console commands and variables.",
            [&console](const ConsoleArgs&) { // 0x422e90
                for (const auto& entry:console.mCommands) {
                    auto* c=entry.second;
                    ConsolePrint("  %-25s %s",c->Name(),c->Help());
                }
            }),
      mDump(console,"CON_DumpCommandsForWiki","List all console commands and variables in wiki-friendly format.",
            [&console](const ConsoleArgs&) { // 0x422ee0
                std::string text="\n{| style=\"width:100%\" border=\"0\"\n! Command !! Description\n";
                for (const auto& entry:console.mCommands) {
                    auto* c=entry.second;
                    text+="|-\n|";
                    text+=c->Name();
                    text+="\n|";
                    text+=c->Help();
                    text+='\n';
                }
                text+="|}\n";
                if (console.log) console.log(text.c_str());
                else gpg::LOG_Printf("%s",text.c_str());
            }),
      mLast(console,"CON_ExecuteLastCommand","Repeat the last command.",
            [&console](const ConsoleArgs&) { console.ExecuteLast(); }) {}

} // namespace Moho
