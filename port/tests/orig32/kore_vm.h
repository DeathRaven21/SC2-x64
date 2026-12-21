#pragma once
#include "bvser.h"
#include "lua_stack.h"
#include "../kore_fixture.h"
#include <deque>
#include <map>

namespace koretest {
using namespace bvser32;
using V=luastack32::Slot;
struct Node {
    U header[3]{5<<3,0,0},table[7]{},meta[35]{};
    std::vector<std::pair<V,V>> items;
    std::vector<U> array,nodes;
    static Node& From(U p) { return *reinterpret_cast<Node*>(p-12); }
};
struct Graph {
    luastack32::Stack vm;
    std::deque<Node> tables;
    std::map<std::string,V> strings;
    V named,name;
    U owner[2]{},global[0x234/4]{},collector[12]{};
    std::vector<V> stack;
    Graph() {
        vm.state[0]=P(global);
        vm.state[0x44/4]=P(collector);
        collector[3]=(scenario&1) ? 6 : 3;
        global[0x230/4]=P(collector);
        vm.state[0x38/4]=0x1001;
        Call(0x4ddc80,{},{P(owner),P(vm.state)});
        KEXPECT(owner[0]==P(vm.state) && owner[1]==Lookup(0x152fc58));
    }
    V Boolean(bool b) { return V::Boolean(b); }
    V Number(float n) { return V::Number(n); }
    V Table(U a,U h) {
        auto& t=tables.emplace_back();
        t.table[2]=h;
        t.table[6]=a;
        return {5,P(t.table)};
    }
    V String(const std::string& s) {
        auto [it,added]=strings.emplace(s,V{});
        if (added) it->second=vm.String(s.data(),s.size());
        return it->second;
    }
    void Names() {
        named=Table(0,0x80000000);
        name=String("_G.builtin");
    }
    V Named() { return named; }
    void Entry(V t,V k,V v) { Node::From(t.value).items.emplace_back(k,v); }
    void Meta(V t,V m) {
        auto& node=Node::From(t.value);
        node.meta[0x88/4]=m.value;
        node.table[0]=P(node.meta);
    }
    void Push(V v) { stack.push_back(v); }
    void Save(FILE* f);
    void Load(FILE* f);
    void Validate();
};
static Graph* active;
static U objectType;
static U __cdecl Intern(U state,const char* text,U n) {
    KEXPECT(state==P(active->vm.state));
    return active->String(std::string(text,n)).value;
}
// Keep the VM's array packing, hash rounding and table constructor. Only the
// three raw allocations are redirected so the test can own the storage.
static void __cdecl AllocateTable(U state,U size,U a,U h,U* out) {
    KEXPECT(state==P(active->vm.state) && size==28 && a<65536 && h<65536);
    auto& node=active->tables.emplace_back();
    node.array.resize((a+3)/4);
    node.nodes.resize((h+3)/4);
    out[0]=P(node.table);
    out[1]=P(node.array.data());
    out[2]=P(node.nodes.data());
}
static void __thiscall ByString(U self,U key,V* out) {
    auto it=V{4,key};
    *out={};
    if (self==0x1001) {
        if (std::strcmp(it.Text(),"__serialize_name_for_object")==0) *out={5,0x1002};
        if (std::strcmp(it.Text(),"__serialize_object_for_name")==0) *out={5,0x1003};
    } else {
        KEXPECT(self==0x1003);
        if (key==active->name.value) *out=active->named;
    }
}
static void __thiscall ByValue(U self,U state,V* key,V* out) {
    KEXPECT(self==0x1002 && state==P(active->vm.state));
    *out=(key->value==active->named.value) ? active->name : V{};
}
static void __cdecl Reserve(U state,U n) { KEXPECT(state==P(active->vm.state) && n==3); }
static void __cdecl Next(U state,V* t,V* key,V* value) {
    KEXPECT(state==P(active->vm.state) && t->tag==5 && t+1==key && key+1==value);
    auto& v=Node::From(t->value).items;
    auto it=v.begin();
    if (key->tag) {
        while (it!=v.end() && (it->first.tag!=key->tag || it->first.value!=key->value)) ++it;
        KEXPECT(it!=v.end());
        ++it;
    }
    if (it==v.end()) *key=*value={};
    else { *key=it->first; *value=it->second; }
}
static void __cdecl Set(U state,V* t,V* key,V* value) {
    KEXPECT(state==P(active->vm.state) && t->tag==5);
    active->Entry(*t,*key,*value);
}
static void __cdecl Metatable(U state,V* t,V* meta) {
    KEXPECT(state==P(active->vm.state) && t->tag==5 && meta->tag==5);
    active->Meta(*t,*meta);
}
static unsigned collections;
static int __cdecl Collect(U state,U what,U n) {
    KEXPECT(state==P(active->vm.state) && what==2 && n==1);
    ++collections;
    return 0;
}
inline void Graph::Validate() {
    auto serialize=[&] {
        collections=0;
        KEXPECT(vm.Invoke(0x4dd050)==1 && collections==((scenario&1) ? 2u : 3u));
        auto result=vm.Item(vm.Top());
        KEXPECT(result.tag==4);
        auto size=Word(result.value);
        KEXPECT(size>0 && size<65536);
        std::fwrite(result.Text(),1,size,stdout);
        return result;
    };
    active=this;
    for (auto& value:stack) vm.Push(value);
    vm.Push({});
    vm.Push(Boolean(true));
    auto saved=serialize();
    vm.SetTop(0);
    vm.Push(saved);
    vm.Push(Boolean(false));
    int count=vm.Invoke(0x4dd450);
    KEXPECT(count==int(stack.size()) && vm.Top()==count);
    serialize();
    vm.SetTop(0);
}
static void Prepare() {
    HookJump(0xed8960,reinterpret_cast<void*>(Collect));
    Redirect();
    for (U fn:{0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,
               0x1065920,0x1065940,0x1065970,0x10659b0,0x1065c60}) Call(fn);
    Call(0xb661b0);
    objectType=Lookup(0x152fc70);
    KEXPECT(objectType && Word(objectType+8)==8);
    KEXPECT(Word(objectType+20)==0x4de500 && Word(objectType+28)==0x4de4e0);
    HookJump(0xed5d30,reinterpret_cast<void*>(Intern));
    HookJump(0xed5a20,reinterpret_cast<void*>(AllocateTable));
    HookJump(0xed55c0,reinterpret_cast<void*>(ByString));
    HookJump(0xed5590,reinterpret_cast<void*>(ByValue));
    HookJump(0xecf040,reinterpret_cast<void*>(Reserve));
    HookJump(0xecb970,reinterpret_cast<void*>(Next));
    HookJump(0xecb8d0,reinterpret_cast<void*>(Set));
    HookJump(0xed6930,reinterpret_cast<void*>(Metatable));
}
inline void Graph::Save(FILE* f) {
    active=this;
    Writer writer(f);
    for (auto& value:stack) {
        if (!value.tag) break;
        Call(0xb66df0,{P(&writer),0,0,0,objectType},{P(&value),P(owner)});
    }
    V nil{};
    U empty[2]{};
    Call(0xb66df0,{P(&writer),0,0,0,objectType},{P(&nil),P(empty)});
    KEXPECT(!vm.Top());
}
inline void Graph::Load(FILE* f) {
    active=this;
    Reader reader(f);
    stack.clear();
    for (;;) {
        V value{};
        Call(0xb66560,{objectType,0,0,0,P(&reader)},{P(&value),P(owner)});
        if (!value.tag) break;
        KEXPECT(stack.size()<64);
        stack.push_back(value);
    }
}
} // namespace koretest
