#include "kore_runtime.h"
#include "korefunc_script.inc"
#include "../src/moho/KoreArchive.h"

// Only valid functions built from our fixture source are invoked. Malformed
// method graphs must be rejected by the loader before they reach the caller.
static void RejectBadMethods() {
    using namespace Moho::Kore;
    korelua::VM vm;
    State graph;
    auto* fn=graph.NewFunction();
    auto* m=graph.NewMethod();
    auto* env=graph.NewTable(0,0x80000000u);
    fn->method=m;
    fn->environment=Value::Reference(Value::Table,env);
    m->maxStack=2;
    graph.stack.push_back(Value::Reference(Value::Function,fn));
    auto reject=[&] {
        std::string bytes=ToString(graph);
        lua_pushcfunction(vm.L,SerializeFromString);
        lua_pushlstring(vm.L,bytes.data(),bytes.size());
        if (lua_pcall(vm.L,1,1,0)==0 || lua_gettop(vm.L)!=1) std::abort();
        lua_pop(vm.L,1);
    };
    reject();
    m->code.push_back(0);
    reject();
    m->code[0]=0x0080001e; // RETURN 0 1
    m->methods.push_back(m);
    reject();
    m->methods.clear();
    m->constants.push_back(fn->environment);
    reject();
    m->constants.clear();
    m->upvalueNames.push_back(graph.Intern("missing"));
    reject();
}
int main(int argc,char** argv) {
    RejectBadMethods();
    return korelua::Run(argc>1 ? unsigned(std::atoi(argv[1])) : 512);
}
