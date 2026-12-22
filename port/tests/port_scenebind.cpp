#include "../src/moho/UISceneBindings.h"
#include "../src/moho/UIMap.h"
#include "../src/moho/MauiEvent.h"
#include "scenebind_fixture.h"

namespace scenebind {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    SceneActions table;
    Element target;
    explicit Native(U i) { target.id=i; }
    U Size() const { return U(table.Size()); }
    void Bind(const std::string& name,U code) {
        table.Bind(name.c_str(),[this,code](Element& item,const MauiEvent& event,const std::string& arg) {
            Check(&item==&target);
            if (arg=="remove") table.Unbind("action");
            return Trace(code,item.id,event.type,arg);
        });
    }
    void Unbind(const std::string& name) { table.Unbind(name.c_str()); }
    void Append(const std::string& name,const std::string& arg,U event) {
        target.AddActions(event,{{name,arg}});
    }
    bool Invoke(const std::string& name,const std::string& arg,U type) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        return table.Dispatch(target,event,name.c_str(),arg.c_str());
    }
    bool Submit(U type) {
        MauiEvent event;
        event.type=EMauiEventType(type);
        return target.Dispatch(event,table.Sink());
    }
};
} // namespace scenebind
int main(int argc,char** argv) {
    Moho::ui::SceneActions actions;
    Moho::ui::Element target;
    Moho::MauiEvent event;
    actions.Bind("twice",[calls=0](auto&,const auto&,const auto&) mutable { return ++calls==2; });
    scenebind::Check(!actions.Dispatch(target,event,"twice",""));
    scenebind::Check(actions.Dispatch(target,event,"twice",""));
    int result=scenebind::Run<scenebind::Native>(argc,argv);
    try { Moho::ui::CheckMapSize<32>(0x7fffffe);std::abort(); }
    catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}