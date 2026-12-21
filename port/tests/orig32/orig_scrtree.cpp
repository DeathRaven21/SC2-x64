#include "scr_window.h"
#include "script_state.h"
#include "../scrtree_fixture.h"
#include <memory>

namespace scrtree {
using namespace scrwx;
static U tree[0x144/4]{},activate;
static std::unique_ptr<script32::State> script;
static void Release() {
    unsigned index=0;
    for (auto& r:rows) if (r.object) {
        if (++index%2) Call(0x50ea80,{0,r.object},{1});
        else {
            Call(0x50ea60,{0,r.object});
            Call(0xbbc8a0,{},{r.object});
        }
        r.object=0;
    }
}
static U __stdcall NewTree(U self,U parent,int id,U style,String* label) {
    Check(parent==0x711);
    Create(id,style,label->text);
    W(self+0x28)=U(id);
    return self;
}
static void __fastcall AddColumn(int width,String* label,U self,int alignment) {
    Check(self==P(tree));
    Column(label->text,width,alignment);
}
static U* __thiscall Root(U,U* out,String* label,int a,int b,U data) {
    Check(a==-1 && b==-1 && !data);
    *out=Append(0,label->text);
    return out;
}
static U* __thiscall AppendRow(U,U* out,U* parent,String* label,int a,int b,U data) {
    Check(a==-1 && b==-1 && !data);
    *out=Append(*parent,label->text);
    return out;
}
static void __thiscall Bind(U,U id,U last,U event,U fn,U data) {
    Check(id==303 && last==~0u && event==875 && fn==0x50ee60 && !data);
    activate=fn;
}
static void __thiscall DeleteChildren(U,U* parent) {
    Release();
    Clear(*parent);
}
static void __thiscall SetData(U,U* id,U object) {
    Check(W(object)==0x1349d1c);
    rows.at(*id).object=object;
}
static U __thiscall Data(U,U* id) { return rows.at(*id).object; }
static void __thiscall SetText(U,U* id,int column,String* value) { Set(*id,column,value->text); }
static void __thiscall SortChildren(U,U* parent) { Sort(*parent); }
static U __thiscall HasChildren(U,U* id) { return !rows.at(*id).children.empty(); }
static U __thiscall Expanded(U,U* id) { return rows.at(*id).expanded; }
static void __thiscall Open(U,U* id) { Expand(*id,true); }
static void __thiscall Close(U,U* id) { Expand(*id,false); }
static void __thiscall Destroy(U) { Release();rows.clear(); }
static void Start() {
    Prepare();
    script=std::make_unique<script32::State>();
    HookJump(0x4d00e0,Fn(NewTree));
    HookJump(0x4d0170,Fn(AddColumn));
    HookJump(0xce4ee0,Fn(Root));
    HookJump(0xce9920,Fn(AppendRow));
    HookJump(0xcc9270,Fn(Bind));
    HookJump(0xcece80,Fn(DeleteChildren));
    HookJump(0xce4c70,Fn(SetData));
    HookJump(0xce4c50,Fn(Data));
    HookJump(0xce9790,Fn(SetText));
    HookJump(0xce4f20,Fn(SortChildren));
    HookJump(0xce4d20,Fn(HasChildren));
    HookJump(0xce4d30,Fn(Expanded));
    HookJump(0xceb520,Fn(Open));
    HookJump(0xceb540,Fn(Close));
    HookJump(0xce00e0,Fn(Destroy));
    W(0x15783c8)=875;
    int id=303;
    Call(0x50eac0,{},{P(tree),0x711,P(&id),104,55,~0u});
    Check(activate && Call(0x50eab0)==0x133f27c);
}
static void Refresh(const std::string& source) {
    Check(!script->Run(source.c_str()));
    U L=script->Get(),values[count][13]{};
    U watches[4]={0,P(values),P(values+count),P(values+count)};
    for (U i=0;i<count;++i) {
        U value[5]{};
        stats32::Text label{};
        stats32::Init(label,keys[i]);
        Call(0x46f8c0,{},{L,P(keys[i])});
        Call(0x46f450,{0,P(value)},{P(script->wrapper),~0u});
        Call(0x50e5a0,{P(&label),0,0,0,0,P(values[i])},{P(value)});
        Call(0x41f710,{0,P(value)});
        Call(0x426690,{},{L,1});
        Call(0x4034a0,{0,P(&label)});
    }
    Call(0x50ecf0,{0,0,0,0,0,P(tree)},{P(watches)});
    for (auto& watch:values) Call(0x50e610,{0,P(watch)});
    Check(!script->Top());
    storage.clear();
}
static void Activate(U id) {
    U event[30]{};event[29]=id;
    Call(activate,{0,P(tree)},{P(event)});
    Check(!script->Top());
}
static void Finish() {
    Call(0x50ecb0,{0,P(tree)},{0});
    script.reset();
}
} // namespace scrtree
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return scrtree::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
