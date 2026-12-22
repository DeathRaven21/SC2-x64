#include "frontend_scene.h"
#include "blueprint.h"
#include "../optionsedit_fixture.h"

namespace optionsedit {
using frontend32::Word;
using frontend32::Byte;
constexpr U self=0x18f6d10;
static U wrapper,methods[8],manager,device[11],display[6];
static frontend32::Control* items;
static std::string captions[Count];
static U __cdecl Lua() { return wrapper; }
static U __fastcall Current(U p) { Check(p==P(&manager));return P(device); }
static void __fastcall Sound(U p,U,const stats32::Text* name) { Check(p==0x18f0c20);Cue(name->c_str()); }
static int Id(U ptr) {
    for (int i=0;i<Count;++i) if (items[i].Address()==ptr) return i;
    Check(false);
    return -1;
}
static void __stdcall Label(U p,const stats32::Text* str,U translate,U b) {
    Check(!b);
    std::string value(str->c_str(),str->size);
    captions[Id(p)]=translate?"LOC("+value+")":value;
}
struct Original {
    script32::State vm;
    frontend32::Scene page;
    frontend32::Control widgets[Count];
    U defs[Count][24]{},records[count][52]{};
    Original() {
        frontend32::Prepare();
        stats32::PrepareValues(true);
        char name[64]{};
        int length=_snprintf(name,sizeof(name),reinterpret_cast<const char*>(0x13b2d98),1);
        Check(length==10 && !std::strcmp(name,"selection0"));
        items=widgets;
        frontend32::refresh=[](U ptr) { Refresh(Id(ptr)); };
        frontend32::localize=Lookup;
        wrapper=P(vm.wrapper);
        methods[2]=P(reinterpret_cast<void*>(Current));
        methods[7]=P(reinterpret_cast<void*>(Sound));
        manager=Word(0x18f0c20)=P(methods);
        Word(0x18f3238)=P(&manager);
        device[10]=P(display);
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        blueprint32::Run(vm,script);
        Check(Call(0xc5e2a0)==self);
        Word(self)=Word(self+4)=page.Address();
        page.Reset(true,true);
        for (int j=0;j<Count;++j) {
            widgets[j].Init(names[j]);
            defs[j][23]=j;
            widgets[j].data[18]=P(defs[j]);
            page.Add(widgets[j]);
        }
        widgets[Lock].data[16]=widgets[Owner].Address();
        widgets[List].data[20]=3;
        Word(self+0x20)=P(records);
        Word(self+0x24)=Word(self+0x28)=P(records+count);
        for (int j=0;j<count;++j) {
            U p=P(records[j]);
            Call(0xc5e1a0,{},{p});
            stats32::Init(*reinterpret_cast<stats32::Text*>(p+4),keys[j]);
            stats32::Init(*reinterpret_cast<stats32::Text*>(p+0x24),groups[j]);
            stats32::Init(*reinterpret_cast<stats32::Text*>(p+0xa0),tips[j]);
            Word(p+0x20)=types[j];
            Word(p+0x40)=(j+1)%3;
            Word(p+0x44)=11;
            Word(p+0x50)=U(-18);
            Word(p+0x54)=72;
            if (j<5) {
                widgets[Flag+j].data[20]=j;
                Word(p+(j==1?0x5c:0x60))=widgets[Flag+j].Address();
            }
            blueprint32::Get(wrapper,records[j]+35,j==4?"absent":"update");
            if (j!=1) for (int k=0;k<3;++k) {
                U choice[16]{};
                stats32::Init(*reinterpret_cast<stats32::Text*>(choice),labels[k]);
                stats32::Init(*reinterpret_cast<stats32::Text*>(choice+7),strings[k]);
                choice[14]=numbers[k];
                choice[15]=k!=0;
                Call(0xc661c0,{0,P(choice),0,0,0,p+0xbc});
                Call(0xc61530,{},{P(choice)});
            }
        }
    }
    ~Original() {
        for (auto& record:records) Call(0xc61390,{},{P(record)});
        Word(self+0x20)=Word(self+0x24)=Word(self+0x28)=0;
        Call(0xc5e350);
        Word(0x18f3238)=Word(0x18f0c20)=0;
    }
    void Start() {
        blueprint32::Run(vm,"result=''");
        Byte(0x18ca540)=trial.Controller();
        Byte(P(display)+0x14)=trial.Fullscreen();
        Word(self+0x30)=widgets[trial.Selected()].Address();
        for (int j=0;j<Count;++j) {
            captions[j]="initial";
            widgets[j].data[0x98/4]=trial.State(j);
            widgets[j].Flag(0x9d)=widgets[j].Flag(0x78)=1;
        }
        for (int j=0;j<count;++j) {
            U p=P(records[j]);
            Word(p+0x48)=trial.Index(j);
            Word(p+0x4c)=trial.Number(j);
            Byte(p)=0;
            Byte(p+0xcc)=trial.Pending(j);
            Word(p+0x58)=trial.Step();
        }
    }
    void Display() { Call(0xc615b0,{},{self}); }
    void Mark(const char* key) {
        stats32::Text text{};
        stats32::Init(text,key);
        Call(0xc62c30,{0,0,0,0,0,P(&text)});
        stats32::Take(text);
    }
    void SelectNumber(int n,bool silent) {
        stats32::Text text{};
        stats32::Init(text,"level");
        U a[7];
        std::memcpy(a,&text,sizeof(a));
        Call(0xc62b40,{0,0,0,0,0,U(n)},{a[0],a[1],a[2],a[3],a[4],a[5],a[6],U(silent)});
    }
    void Select(int j) { Call(0xc62f70,{0,self},{widgets[j].Address()}); }
    void Cycle(int row,bool previous) { Call(0xc628d0,{0,U(row)},{U(previous)}); }
    void Drag(float fill) {
        widgets[Bar].data[0xa4/4]=floats::Bits(fill);
        stats32::Text text{};
        stats32::Init(text,names[Bar]);
        Call(0xc62e70,{P(&text),0,0,0,self});
        stats32::Take(text);
    }
    void Dispatch(Action action,const char* arg,int index) {
        widgets[List].data[0xd0/4]=U(index);
        U event[15]{};
        event[6]=trial.KeyCode();
        constexpr U actions[]{0xc64cb0,0xc64d40,0xc64de0,0xc64e60,0xc64ee0};
        Check(frontend32::Dispatch(actions[action],widgets[List],event,arg));
    }
    void Dump() {
        Check(!vm.Top());
        std::printf(" |%d %08x",Id(Word(self+0x30)),widgets[Bar].data[0xa4/4]);
        for (int j=0;j<Flag;++j) std::printf("%d",int(widgets[j].data[0x98/4]));
        std::printf(" %d%d",int(widgets[Tip].Flag(0x78)),int(widgets[Owner].Flag(0x9d)));
        for (int j:{Flag,Number,Text,Lock,Tip}) std::printf(" %s",captions[j].c_str());
        for (auto& v:records) Field(v[0x48/4],v[0x4c/4],Byte(P(v)),Byte(P(v)+0xcc));
    }
    void Result() { std::printf(" %s",blueprint32::Result(vm).c_str()); }
};
} // namespace optionsedit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return optionsedit::Run<optionsedit::Original>(argc,argv);
}
