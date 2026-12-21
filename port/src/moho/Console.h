#pragma once
#include "ConsoleArgs.h"
#include "ConsoleOutput.h"
#include "LuaBindings.h"
#include <functional>
#include <map>

namespace Moho {

class CConCommand;

// An instance owns the name index and its command history. Registered
// commands and Lua states borrow that instance, so create it first.
class Console {
public:
    // The global registry includes built-in commands, variables and statistics.
    // Explicit Console instances start empty.
    static Console& Get();
    Console() = default;
    Console(const Console&)=delete;
    Console& operator=(const Console&)=delete;

    CConCommand* Find(const char* name) const;
    ConsoleArgs Complete(const char* prefix) const;
    void AppendCommands(std::string& text,bool verbose) const;
    void Execute(const char* text);
    void ExecuteFormat(const char* format,...);
    void ExecuteSave(const char* text);
    void ExecuteLast();
    const ConsoleArgs& History() const { return mHistory; }

    void (*log)(const char*) = nullptr;
    static const LuaBinding bindings[2];
    void Register(lua_State* state);
private:
    friend class CConCommand;
    friend struct ConsoleCommands;
    struct Less { bool operator()(const std::string&,const std::string&) const; };
    std::map<std::string,CConCommand*,Less> mCommands;
    ConsoleArgs mHistory;
    bool mRepeating=false;
};

class CConCommand {
public:
    CConCommand(Console&,const char* name,const char* help);
    virtual ~CConCommand();
    CConCommand(const CConCommand&)=delete;
    CConCommand& operator=(const CConCommand&)=delete;
    virtual void Execute(const ConsoleArgs& args)=0;
    const char* Name() const { return mName.c_str(); }
    const char* Help() const { return mHelp.c_str(); }
protected:
    Console& mConsole;
private:
    const std::string mName,mHelp;
    const bool mNamed;
};

class CConFunc final : public CConCommand {
public:
    using Callback=std::function<void(const ConsoleArgs&)>;
    CConFunc(Console&,const char* name,const char* help,Callback);
    void Execute(const ConsoleArgs&) override;
private:
    Callback mCallback;
};

class CConAlias final : public CConCommand {
public:
    CConAlias(Console&,const char* name,const char* help,const char* command);
    void Execute(const ConsoleArgs&) override;
private:
    const std::string mCommand;
    bool mExpanding=false;
};

struct ConsoleCommands {
    explicit ConsoleCommands(Console&);
private:
    CConFunc mEcho,mList,mDump,mLast;
};

} // namespace Moho
