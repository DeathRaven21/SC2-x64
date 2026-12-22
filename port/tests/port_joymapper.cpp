#include "joymapper_fixture.h"
#include "../src/moho/JoyEventMapper.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Log.h"
#include <iterator>
#include <memory>
extern "C" {
#include <lua.h>
}

namespace joymapper {
using namespace Moho;
struct BindingTable {
    CJoyEventMapper::Bindings bindings;
    U Size() const { return U(bindings.size()); }
    void Insert(U k,int v) {
        auto [at,added]=bindings.emplace(k,v);
        std::printf("%u %u %d ",U(added),at->first,at->second);
    }
    void Erase(U first,U last) {
        auto a=std::next(bindings.begin(),first);
        auto b=std::next(bindings.begin(),last);
        auto next=bindings.erase(a,b);
        Check(next==b && next==std::next(bindings.begin(),first));
        std::printf("%u ",Size());
        for (auto it=bindings.rbegin();it!=bindings.rend();++it)
            std::printf("%u %d ",it->first,it->second);
        std::puts("");
    }
};
struct Native : gpg::LogTarget {
    using Table=BindingTable;
    ScriptState vm;
    std::unique_ptr<CJoyEventMapper> mapper;
    explicit Native(const std::string& script) {
        Check(!vm.Run(script,"@fixture"));
        gpg::GetLogBuffer()->AddTarget(this);
        mapper=std::make_unique<CJoyEventMapper>(vm.Get());
        Check(!lua_gettop(vm.Get()));
    }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) std::printf("%s",text.c_str());
    }
    void Describe(int k) {
        auto name=mapper->Name(unsigned(k));
        std::printf("%s %d %d %d %d %d\n",name.c_str(),mapper->Index(name),mapper->Lookup(k),
                    mapper->Reverse(k),mapper->MapButton(k),mapper->UnmapButton(k));
    }
    void Remap(const Trial& t) {
        auto live=t.current;
        JoystickEvent e(live);
        Check(!e.type && !std::memcmp(&e.state,&live,sizeof live));
        e.type=t.type;e.button=t.button;e.stick=t.stick;e.trigger=t.trigger;e.time=t.time;
        e.state=t.saved;
        int code=e.Code();
        auto result=mapper->Remap(e);
        Check(result.live==&e.state);
        std::printf("%d %d %d %d %d ",code,result.type,result.button,result.stick,result.trigger);
        floats::Print(result.time);
        Print(e.state);Print(result.state);Print(live);std::puts("");
    }
};
} // namespace joymapper
int main(int argc,char** argv) { return joymapper::Run<joymapper::Native>(argc,argv); }
