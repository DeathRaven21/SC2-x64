#include "matchmeta_fixture.h"
#include "../src/moho/PatchableMetadata.h"
#include "../src/moho/UserLuaConsole.h"
#include "../src/moho/ScrDiskWatcher.h"
#include "../src/moho/ThreadDispatch.h"
#include <iterator>
extern "C" {
#include <lua.h>
}

namespace matchmeta {
using Moho::PatchableMetadata;
struct Native {
    PatchableMetadata& data;
    bool In(U pool,const std::string& id) const { return pool?data.Unranked(id):data.Ranked(id); }
    U Size(U t) const { return U(t==2 ? data.brackets.size() : data.maps.ids[t].size()); }
    void Lookup(float rating) const {
        PatchableMetadata::Bracket row{0x111,0x222,rating<2000?"previous name":"",0};
        bool ok=data.FindBracket(rating,row);
        std::printf(" %u",U(ok));
        row.flag=0x83;
        auto copy=row;
        row.name.clear();
        Verify(copy.flag==0x83);
        Show(copy.minimum,copy.maximum,copy.name.c_str());
    }
    void Dump(U t) const {
        std::printf(" %u",Size(t));
        if (t<2) for (auto& name:data.maps.ids[t]) std::printf(" %s",name.c_str());
        else for (auto& row:data.brackets) Show(row.minimum,row.maximum,row.name.c_str());
    }
    void Erase(U t,U first,U last) {
        auto erase=[=](auto& tree) {
            auto end=std::next(tree.begin(),last);
            Verify(tree.erase(std::next(tree.begin(),first),end)==end);
        };
        if (t<2) erase(data.maps.ids[t]);
        else erase(data.brackets);
    }
};
} // namespace matchmeta

int main(int argc,char** argv) {
    using namespace matchmeta;
    using namespace Moho;
    MainThreadDispatcher().RegisterCurrentThread();
    CDiskWatchHost watch;
    UserLuaState state(&watch);
    UserLuaConsole::Scope active(state);
    auto* L=state.Get();
    auto& vm=state.VM();
    Verify(!vm.Run(setup,"@init"));
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Verify(!vm.Run(Prepare(i),"@metadata"));
        PatchableMetadata data(L);
        Native native{data};
        Read(native,i);
        Verify(!lua_gettop(L));
    }
    Verify(!vm.Run("assert(imports=="+std::to_string(count)+") prepare(1) imports=0","@check"));
    auto& single=PatchableMetadata::Get();
    Verify(&PatchableMetadata::Get()==&single && !vm.Run("assert(imports==1)","@single"));
}
