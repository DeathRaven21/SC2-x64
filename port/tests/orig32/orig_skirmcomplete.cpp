#include "ai_brain_lua.h"
#include "skirm_resource.h"
#include "unit_runtime.h"
#include "../skirmcomplete_fixture.h"

namespace completion {
using namespace aibrain32;
using Category=category32::Category;
static void Text(U p,const char* key) {
    auto& text=*reinterpret_cast<stats32::Text*>(p);
    text.capacity=15;
    text.size=std::strlen(key);
    Check(text.size<=text.capacity);
    std::memcpy(text.small,key,text.size+1);
}

struct Original {
    static inline Original* current=nullptr;
    script32::State vm;
    Brain brain;
    Sim sim;
    skirmres::Original global,local;
    U armyTable[2]{},army[0x300/4]{P(armyTable)},base[0x80/4]{};
    U events[0x50/4]{},strategy[0xfc/4]{},points[2][12]{},locations[2]{P(points[0]),P(points[1])};
    U event[3][0xb8/4]{},eventPtr[3]{},responses[2][0x34/4]{},response[3]{};
    U responseBP[2][0x90/4]{},conditions[2][2]{},research[3][7]{};
    U bpTable[5]{},bp[3][0x5c0/4]{};
    unit32::Unit units[3];
    Category defense{};

    static U __thiscall GetSim(void*) { return P(&current->sim); }
    static U __thiscall At(void*,U n) { Check(n==44);return P(current->bp[1]); }
    static U __thiscall Find(void*,stats32::Text* name) {
        Check(!std::strcmp(name->c_str(),"two"));
        return P(current->bp[1]);
    }
    static U __thiscall CategoryFor(void*,const char* key) {
        Check(!std::strcmp(key,"DEFENSE"));
        return P(&current->defense);
    }
    static U __thiscall Parse(void*,Category* c,const char* key) {
        if (!std::strcmp(key,"MASSPRODUCTION, ENERGYPRODUCTION, FACTORY")) current->Set(*c,3);
        else if (!std::strcmp(key,"FACTORY")) current->Set(*c,2);
        else {
            Check(!std::strcmp(key,"UPGRADEMODULE, ENGINEER"));
            current->Set(*c,0);
        }
        return P(c);
    }
    static bool __thiscall Mobile(U* bp) { return bp[0x80/4]!=0; }
    static void __stdcall ApplyResponse(U resp) {
        Check(resp==P(current->responses[0]) || resp==P(current->responses[1]));
        Value(resp==P(current->responses[0]) ? 0x1001:0x1002);
        Value(Word(resp+0x10));
        Value(Word(resp+8));
    }
    void Set(Category& cat,U mask) {
        cat.Init();
        cat.helper=P(&sim.rules);
        for (U j=0;j<3;++j) if ((mask>>j)&1) cat.Add(Ordinals[j]);
    }
    Category& Allowed() { return *reinterpret_cast<Category*>(P(army)+0x1c0); }
    Category& Buildable(U i) { return *reinterpret_cast<Category*>(P(bp[i])+0x578); }
    Category& Group(U i) { return *reinterpret_cast<Category*>(P(event[i])+0x10); }
    U Bucket(U i) { return Call(0x936b50,{0,0,P(&i),0,0,P(events)+0x24}); }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,Init);
        brain.Attach(vm,"brain");
        brain.At(0xcc)=P(&sim);
        brain.At(0xd4)=P(strategy);
        sim.rules.vt[7]=P(reinterpret_cast<void*>(At));
        sim.rules.vt[15]=P(reinterpret_cast<void*>(Find));
        sim.rules.vt[50]=P(reinterpret_cast<void*>(CategoryFor));
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        armyTable[1]=P(reinterpret_cast<void*>(GetSim));
        bpTable[4]=P(reinterpret_cast<void*>(Mobile));
        Set(Allowed(),2);
        Set(defense,5);
        Check(Call(0x9355c0,{},{P(events)})==P(events));
        Check(Call(0x95e750,{},{locations[0]})==locations[0]);
        Check(Call(0x95e7b0,{},{locations[1],Bits(25),Bits(-1234),0})==locations[1]);
        strategy[0x4c/4]=P(&brain);
        strategy[0x60/4]=P(events);
        strategy[0x68/4]=P(locations);
        strategy[0x6c/4]=strategy[0x70/4]=P(locations+2);
        strategy[0x7c/4]=global.m;
        base[0x44/4]=local.m;
        for (U j=0;j<3;++j) {
            bp[j][0]=P(bpTable);
            bp[j][1]=P(&sim.rules);
            Text(P(bp[j])+8,Names[j]);
            bp[j][0x5c/4]=Ordinals[j];
            bp[j][0x504/4]=Bits(80);
            bp[j][0x520/4]=Bits(100);
            bp[j][0x524/4]=Bits(20);
            Set(Buildable(j),2);
            auto& u=units[j];
            Call(0x4fb060,{},{u.Entity()});
            unit32::SetupEntity(u.Entity(),true);
            scripttask32::Attach(vm,u.Entity(),Names[j]);
            Word(u.Obj()+0x198)=skirmres::Id(j);
            Word(u.Obj()+0x19c)=P(bp[j]);
            Word(u.Obj()+0x1ac)=P(&sim);
            Word(u.Obj()+0x1b0)=P(army);
            Word(u.Obj()+0x6ec)=Bits(j+2);
            Word(u.Obj()+0x6f0)=Bits(2*j+1);
            Word(u.Obj()+0x6f8)=Bits(j+1);
            Word(u.Obj()+0x714)=Bits(.5f);
            Word(u.Obj()+0x718)=Bits(.75f);
            Set(Group(j),j==0 ? 3:5);
            U b=Bucket(j);
            eventPtr[j]=P(event[j]);
            Word(b+4)=P(eventPtr+j);
            Word(b+8)=Word(b+12)=P(eventPtr+j+1);
            response[j]=P(responses[j==1]);
            event[j][0xac/4]=P(response+j);
            event[j][0xb0/4]=P(response+j+1);
            Text(P(research[j]),j==0 ? "Tier1":"Tier2");
        }
        event[2][0x68/4]=P(research);
        event[2][0x6c/4]=P(research+3);
        for (U j=0;j<2;++j) {
            Text(P(responseBP[j])+8,j ? "bye":"new");
            responses[j][0x24/4]=P(responseBP[j]);
            conditions[j][0]=P(event[j]);
            conditions[j][1]=P(event[2]);
            responses[j][0x18/4]=P(conditions[j]);
            responses[j][0x1c/4]=P(conditions[j]+(j ? 1:2));
        }
    }
    void ClearNode(U head,U node) {
        if (node!=head) {
            ClearNode(head,Word(node));
            ClearNode(head,Word(node+8));
            Call(0x4034a0,{0,node+12});
            Call(0xbbc8a0,{},{node});
        }
    }
    ~Original() {
        for (U j=0;j<3;++j) {
            U b=Bucket(j);
            Word(b+4)=Word(b+8)=Word(b+12)=0;
            Buildable(j).Reset();
            Group(j).Reset();
            Call(0x4fb400,{},{units[j].Entity()});
        }
        brain.At(0xd4)=0;
        Call(0x9357b0,{},{P(events)});
        for (auto& point:points) {
            U head=point[2];
            ClearNode(head,Word(head+4));
            Call(0xbbc8a0,{},{head});
        }
        Allowed().Reset();
        defense.Reset();
        current=nullptr;
    }
    void Prepare(U i) {
        for (U j=0;j<3;++j) {
            auto p=units[j].Obj();
            Word(p+0xb0)=Bits(X(i,j));
            Word(p+0xb4)=Bits(600);
            Word(p+0x880)=((i+j)&1) ? P(base):0;
            bp[j][0x80/4]=(i>>j)&1;
            event[j][2]=event[j][0x38/4]=0;
            event[j][0xa0/4]=(i+j)%3+1;
            global.Reserve(j,3,4,8);
            if (Word(p+0x880)) local.Reserve(j,3,4,8);
        }
        for (U j=0;j<2;++j) {
            responses[j][2]=responses[j][4]=0;
            responseBP[j][0x6c/4]=(i+j)%3;
            responseBP[j][0x60/4]=i%13==0;
        }
    }
    void Complete(U j) { blueprint32::Run(vm,"complete("+std::string(Names[j])+")"); }
    void Destroy(U j) { Call(0x9672c0,{},{P(strategy),units[j].Obj()}); }
    void Unlock(const char* key) {
        U text[7]{};
        Text(P(text),key);
        Call(0x967610,{0,0,0,0,P(strategy)},{0,text[1],text[2],text[3],text[4],text[5],15});
    }
    void Dump() {
        for (auto& e:event) { Value(e[2]);Value(e[0x38/4]); }
        for (auto& resp:responses) { Value(resp[2]);Value(resp[4]); }
        for (auto& point:points) {
            Value(point[7]);Value(point[3]);
            for (auto& u:units) Value(Call(0x95eae0,{0,u.Obj(),0,0,0,P(point)}));
        }
        Value(global.manager[7]); Value(local.manager[7]);
        for (U k:{0x28,0x50}) Value((Word(global.m+k+12)-Word(global.m+k+8))/4);
        for (U j:{0,1}) {
            auto b=global.Budget(j);
            Value(Word(b+0x2c));Value(Word(b+0x30));
        }
    }
};
} // namespace completion

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    HookJump(0x934e20,reinterpret_cast<void*>(completion::Original::ApplyResponse));
    Call(0x106d2b0);
    aibrain32::Describe();
    return completion::Cases<completion::Original>(argc,argv);
}
