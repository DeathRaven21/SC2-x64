#include "maui_control.h"
#include "vector_unwind.h"
#include "../uiscenecontroller_fixture.h"
#include <vector>

namespace controllers {
using bvser32::Word;

static void __cdecl Logger(const char* pattern,const char* text) {
    char buffer[120]{};
    std::snprintf(buffer,sizeof buffer,pattern,text);
    Log(buffer);
}
static U __cdecl Silent() { return 1; }
extern "C" __attribute__((used)) void __cdecl CaptureCue(stats32::Text* name) { Cue(name->c_str()); }
static __attribute__((naked)) void Music() {
    asm volatile("pushl %edi; call _CaptureCue; addl $4,%esp; ret");
}
struct Controller {
    U table,initialized;
    int id;
};
static void __thiscall Start(Controller* self) {
    Check(!self->initialized);
    Trace('+',self->id);
    self->initialized=1;
}
static void __thiscall Stop(Controller* self) {
    Check(self->initialized!=0);
    Trace('-',self->id);
    self->initialized=0;
}
static void __thiscall ActiveFlag(Controller* self,U flag) {
    Trace((flag&255)?'A':'D',self->id);
}
static void __thiscall Configure(Controller* self,U state,U tag,U value,U prev,U next) {
    Trace(tag==5?'T':'N',self->id);
    Call(0xa6d180,{0,P(self)},{state,tag,value,prev,next});
}
static void __thiscall ClearMachine(U,U flags) { Check(flags==1); }
static bool bubble;
static U __thiscall OnEvent(U manager) {
    if (bubble) { bubble=false; return 0x80000000; }
    return Call(0xa6d9d0,{0,0,0,0,0,manager});
}
static void __thiscall OnInitial(U manager) { Trace('I',int(Word(Word(manager+4)+16))); }

template<class T> static T* Allocate(U count) {
    if (!count) return nullptr;
    U bytes=count*sizeof(T);
    auto* p=reinterpret_cast<T*>(Call(0xefe00e,{},{bytes}));
    std::memset(p,0,bytes);
    return p;
}
template<class T> static void Assign(U* out,T* data,int count) {
    out[1]=P(data);
    out[2]=out[3]=out[1]+sizeof(T)*count;
}
template<class T> static void Fill(U* out,const std::vector<T>& source) {
    T* data=Allocate<T>(U(source.size()));
    Assign(out,data,int(source.size()));
    if (data) std::copy(source.begin(),source.end(),data);
}
struct Transition { int key,target;U history; };
struct Record { U value[4]; };
struct StateRow { U value[8]; };
struct Path { U value[6]; };

struct Original final : maui32::State {
    U manager[0x84/4]{},machine[12]{},controllerTable[7]{},machineTable[1]{};
    U pathNodes[Count][Count]{};
    Path paths[Count]{};
    Controller entries[Count]{};
    U m=P(manager);
    static void Storage() {
        for (U f:{0xa6de20,0xa6def0,0xa6dfd0}) {
            using vector32::Read;
            Check(!std::strcmp(reinterpret_cast<const char*>(Read(f+27)),"vector<T> too long"));
            U types=Read(Read(f+83)+12);
            Check(Read(types)==3);
            U type=Read(Read(types+4)+4);
            Check(!std::strcmp(reinterpret_cast<const char*>(type+8),".?AVlength_error@std@@"));
            Check(f+105+Read(f+101)==0xf0dc2a);
        }
        for (U f:{0xa6ddf0,0xa6dfa0,0xa6e080,0xa6e0a0}) Check(Call(f)==0x0fffffffu);
        for (U f:{0xa6ded0,0xa6e090}) Check(Call(f)==0x3fffffffu);
        for (U i=0;i<3;++i) {
            U buffer[4]{1,2,3,4};
            Call(0xa6daa0+i*0x60,{P(buffer)});
            Check(!buffer[1] && !buffer[2] && !buffer[3]);
            if (i==1) {
                Fill(buffer,std::vector<U>{22,33,44});
                Check(Call(0xa6db40,{0,P(buffer)})==3);
                Check(Word(Call(0xa6db50,{P(buffer),0,1}))==33);
            } else {
                auto* rows=Allocate<Record>(2);
                Assign(buffer,rows,2);
                U row=Call(i?0xa6dbb0:0xa6daf0,{1,P(buffer)});
                Check(row==P(rows+1));
                if (i) Fill(rows[1].value,std::vector<int>{1,2,3});
                else {
                    Fill(rows[1].value,std::vector<Transition>{{1,2,0},{3,4,1}});
                    Check(Call(0xa6dbc0,{row})==2 && Word(Call(0xa6dbe0,{1,row}))==3);
                }
            }
            Call(0xa6dab0+i*0x60,{0,0,0,0,P(buffer)});
            Check(!buffer[1] && !buffer[2] && !buffer[3]);
        }
        U* backing=Allocate<U>(9);
        backing[0]=1;
        backing[2]=P(Allocate<U>(1));
        Check(Call(0xa6d480,{P(backing+1)})==P(backing));
    }
    Original() {
        Storage();
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Logger));
        HookJump(0x50fd20,reinterpret_cast<void*>(Silent));
        HookJump(0x511a60,reinterpret_cast<void*>(Music));
        Run("withCue={musicCue='dramatic second movement'} integer={musicCue=27}");
        controllerTable[0]=0xa6d1e0;
        controllerTable[1]=P(reinterpret_cast<void*>(Start));
        controllerTable[2]=P(reinterpret_cast<void*>(Stop));
        controllerTable[3]=P(reinterpret_cast<void*>(ActiveFlag));
        controllerTable[4]=P(reinterpret_cast<void*>(Configure));
        controllerTable[5]=0xa6d1c0;
        controllerTable[6]=0xa6d1d0;
        machineTable[0]=P(reinterpret_cast<void*>(ClearMachine));
    }
    void Begin() {
        maui32::Byte(0x18ca4ce)=trial&1;
        Check(Call(0xa6d210,{},{m})==m);
        Check(Word(m)==0x139c518 && Word(m+0x80)==~0u);
        Check(!(Call(0xa6d900,{m,123})&255));
        Check(!Call(0xa6d8a0,{0,m}) && !Call(0xa6d8d0,{0,m}));
        auto* backing=Allocate<U>(1+8*Count);
        *backing=Count;
        auto* states=reinterpret_cast<StateRow*>(backing+1);
        machine[0]=P(machineTable);
        machine[2]=manager[2]=P(states);
        machine[3]=machine[4]=Active();
        machine[5]=P(paths);
        machine[7]=machine[8]=machine[9]=machine[10]=0;
        manager[1]=P(machine);
        auto* transitions=Allocate<Record>(Count);
        auto* dependencies=Allocate<Record>(Count);
        auto* controllers=Allocate<U>(Count);
        auto* objects=Allocate<U>(Count*5);
        auto* flags=Allocate<U>(2);
        Assign(manager+3,transitions,Count);
        Assign(manager+7,controllers,Count);
        Assign(manager+11,reinterpret_cast<U(*)[5]>(objects),Count);
        Assign(manager+24,flags,2);
        manager[0x5c/4]=Count;
        Assign(manager+28,dependencies,Count);
        for (int i=0;i<Count;++i) {
            auto& e=entries[i];
            Call(0xa6d200,{P(&e)});
            Check(e.table==0x139c4d8 && !e.initialized);
            e.table=P(controllerTable);
            e.id=i;
            e.initialized=Initialized(i);
            controllers[i]=Exists(i)?P(&e):0;
            if (Persistent(i)) flags[i/32]|=1u<<(i%32);
            Global(objects+5*i,Params(i));
            auto& state=states[i].value;
            if (i==1) state[1]=P(Allocate<U>(1));
            state[2]=Parent(i);
            state[3]=Initial(i);
            state[4]=P(reinterpret_cast<void*>(OnEvent));
            state[5]=P(reinterpret_cast<void*>(OnInitial));
            state[6]=0xa6da40;
            state[7]=0xa6da70;
            auto& path=paths[i].value;
            int n=0;
            for (int index=i;index!=-1;index=Parent(index)) pathNodes[i][n++]=index;
            std::reverse(pathNodes[i],pathNodes[i]+n);
            Assign(path,pathNodes[i],n);
            path[4]=Initial(i)==-1;
            path[5]=~0u;
            std::vector<int> links;
            Dependencies(i,[&](int id) { links.push_back(id); });
            Fill(dependencies[i].value,links);
            std::vector<Transition> events;
            Transitions(i,[&](int k,int t,bool h) { events.push_back({k,t,h}); });
            Fill(transitions[i].value,events);
        }
    }
    void Enter(int id) { Call(0xa6d4c0,{0,0,0,0,m},{U(id)}); }
    void Leave(int id) { Call(0xa6d7a0,{0,0,0,0,0,m},{U(id)}); }
    int Index(U p) { return p ? reinterpret_cast<Controller*>(p)->id : -1; }
    void Dispatch(int event) {
        manager[0x44/4]=manager[0x40/4];
        manager[0x54/4]=manager[0x50/4];
        bubble=(event==6 && trial%5==2);
        U r=Call(0xa6d900,{m,U(event)});
        Check(Call(0xa6e420,{P(machine)})==machine[4]);
        Check(manager[0x80/4]==U(event));
        Trace('R',r&255);
        Trace('S',int(machine[3]));
        Trace('P',int(machine[4]));
        Trace('C',Index(Call(0xa6d8a0,{0,m})));
        Trace('Q',Index(Call(0xa6d8d0,{0,m})));
        for (U i=0;i<Count;++i) {
            if (Call(0xa6d920,{m,0,i})&255) Trace('A',i);
            if (paths[i].value[5]!=~0u) Trace('H',i*100+paths[i].value[5]);
        }
        for (U p=manager[0x50/4];p!=manager[0x54/4];p+=4) Trace('X',Word(p));
        for (U p=manager[0x40/4];p!=manager[0x44/4];p+=4) Trace('E',Word(p));
    }
    void End() {
        if (machine[8]) Call(0xbbc8a0,{},{machine[8]});
        Check(Call(0xa6d2a0,{0,m},{0})==m);
        Check(!manager[1] && !manager[2] && !manager[4] && !manager[8] && !manager[12]);
        for (auto& e:entries) {
            Call(0xa6d1c0,{0,P(&e)},{0});
            Call(0xa6d1e0,{0,P(&e)},{0});
        }
        Check(!vm.Top());
    }
};
} // namespace controllers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return controllers::Run<controllers::Original>(argc,argv);
}
