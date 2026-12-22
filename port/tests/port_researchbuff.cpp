#include "researchbuff_fixture.h"
#include "../src/moho/ResearchTooltip.h"
#include "../src/moho/LuaObject.h"
#include "../src/moho/ScriptState.h"
#include <iterator>
#include <map>
extern "C" {
#include <lua.h>
}

namespace researchbuff {
// ResearchTooltip owns the VM-side registration and lookup. Mirror the
// ordered container to compare iterator operations and value lifetimes too.
struct Native {
    Moho::ScriptState ui;
    Moho::ResearchTooltip tooltip{ui.Get()};
    std::map<std::string,Moho::LuaObject> entries;
    explicit Native(unsigned) {}
    U Size() const { return U(entries.size()); }
    void Insert(U k,U v) {
        Check(!ui.Run(Source(k,v).c_str(),"@buff"));
        lua_getglobal(ui.Get(),"latest");
        entries.emplace(Key(k),Moho::LuaObject(ui.Get(),-1));
        lua_pop(ui.Get(),1);
    }
    void Pair(const std::string& a,const std::string& b) {
        std::pair<std::string,std::string> copy(a.c_str(),b.c_str());
        StringPair(copy.first,copy.second);
    }
    void Dump() {
        std::printf("[%u ",Size());
        for (auto it=entries.begin();it!=entries.end();++it) {
            auto copy=*it;
            Check(copy.second.Push());
            lua_getfield(ui.Get(),-1,"Damage");
            lua_getfield(ui.Get(),-1,"Add");
            std::printf("%s:%d ",copy.first.c_str(),int(lua_tointeger(ui.Get(),-1)));
            lua_pop(ui.Get(),3);
        }
        for (auto it=entries.rbegin();it!=entries.rend();++it) std::printf("%s ",it->first.c_str());
        std::printf("] ");
    }
    void Lookup(const std::string& key) {
        auto low=entries.lower_bound(key),found=entries.find(key);
        std::printf("%s/%s ",low==entries.end()?"-":low->first.c_str(),
                    found==entries.end()?"-":tooltip.Expand(Template(key)).c_str());
        Check(!lua_gettop(ui.Get()));
    }
    void Erase(U first,U last) {
        auto result=entries.erase(std::next(entries.begin(),first),std::next(entries.begin(),last));
        std::printf("erase:%s ",result==entries.end()?"-":result->first.c_str());
    }
    void Clear() { entries.clear(); }
};
}
int main(int argc,char** argv) { return researchbuff::Run<researchbuff::Native>(argc,argv); }
