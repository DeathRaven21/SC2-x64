#include "userdirectories_fixture.h"
#include "../src/moho/UserDirectories.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}
namespace userdirectories {
struct Native final : Moho::UserDirectories {
    Moho::ScriptState state;
    const Trial* sample=nullptr;
    void Setup(const Trial& t) {
        sample=&t;
        Check(!state.Run(t.Script().c_str(),"@directories"));
    }
    bool Documents(std::wstring& out) const override { return sample->Documents(out); }
    void Create(const std::wstring& path) const override { sample->Create(path); }
    void Move() {
        Moho::UserDirectoryTransfer transfer;
        transfer.createTree=[this](const auto& path){sample->Create(path);};
        transfer.move=[this](const auto& from,const auto& to){return sample->Move(from,to);};
        transfer.log=[](const char* message){std::printf("log(%s)",message);};
        MoveLegacy(state.Get(),transfer);
        Check(!lua_gettop(state.Get()));
    }
    void Initialize() {
        CreateLegacyTree(state.Get());
        Check(!lua_gettop(state.Get()));
    }
    std::string GetPath(U selector) {
        auto* s=state.Get();
        auto result=selector==0?Current(s):selector==1?Legacy(s):Screenshots(s);
        Check(!lua_gettop(s));
        return result;
    }
};
} // namespace userdirectories
int main(int argc,char** argv) {
    return userdirectories::Run<userdirectories::Native>(argc,argv);
}
