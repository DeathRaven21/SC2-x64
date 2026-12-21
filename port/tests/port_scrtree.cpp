#include "../src/moho/ScrWatchCtrl.h"
#include "../src/moho/ScriptState.h"
#include "scrtree_fixture.h"
#include <memory>
extern "C" {
#include <lua.h>
}

namespace scrtree {
using namespace Moho;
struct Host final : ScrWatchHost {
    void CreateTree(ScrWatchCtrl&,int id,U style,const wchar_t* name) override { Create(id,style,name); }
    void AddColumn(const wchar_t* name,int w,int a) override { Column(name,w,a); }
    Item AddRoot(const wchar_t* label) override { return scrtree::Append(0,label); }
    void BindActivation(int id) override { Check(id==303); }
    void DeleteChildren(Item p) override { Clear(U(p)); }
    Item Append(Item p,const std::wstring& s) override { return scrtree::Append(U(p),s.c_str()); }
    void SetText(Item id,int c,const std::wstring& s) override { Set(U(id),c,s.c_str()); }
    void SortChildren(Item p) override { Sort(U(p)); }
    bool HasChildren(Item id) const override { return !rows.at(id).children.empty(); }
    bool Expanded(Item id) const override { return rows.at(id).expanded; }
    void Expand(Item id) override { scrtree::Expand(U(id),true); }
    void Collapse(Item id) override { scrtree::Expand(U(id),false); }
    void DestroyTree() override { rows.clear(); }
};
static Host host;
static std::unique_ptr<ScriptState> script;
static std::unique_ptr<ScrWatchCtrl> tree;
static void Start() {
    script=std::make_unique<ScriptState>();
    tree=std::make_unique<ScrWatchCtrl>(host,303,std::array<int,3>{104,55,-1});
}
static void Refresh(const std::string& source) {
    Check(!script->Run(source,"@tree"));
    auto* L=script->Get();
    std::vector<ScrWatch> watches;
    for (auto* name:keys) {
        lua_getglobal(L,name);
        watches.emplace_back(name,LuaObject(L,-1));
        lua_pop(L,1);
    }
    tree->Refresh(watches);
    Check(!lua_gettop(L));
}
static void Activate(U id) {
    tree->Activate(id);
    Check(!lua_gettop(script->Get()));
}
static void Finish() {
    tree.reset();
    script.reset();
}
} // namespace scrtree
int main(int argc,char** argv) {
    return scrtree::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
