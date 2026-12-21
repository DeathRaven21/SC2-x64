#include "ai_brain_lua.h"
#include "entity_set.h"
#include "../aibuild_fixture.h"

namespace aibuild {
using namespace aibrain32;
using Category=category32::Category;
static U argument[5]{},wrapper;
static int __cdecl Require(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x64e5a0,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}

struct BP {
    U data[0x5a0/4]{};
    U Obj() const { return P(this); }
    Category& Buildable() { return *reinterpret_cast<Category*>(Obj()+0x578); }
};
struct Builder {
    U data[0x70/4]{0x1364dcc};
    U navigator[0x64/4]{0x136593c};
    U queue[8]{},slot[2]{},command[0x9c/4]{};
    void Configure(U unit,U f) {
        data[1]=unit;
        data[2]=(f>>1)&1;
        Word(unit+0x85c)=(f&1)?P(data):0;
        Word(unit+0x858)=(f&64)?P(navigator):0;
        Word(unit+0x758)=(f&128)?P(data):0;
        navigator[0x60/4]=(f>>8)&3;
        Word(unit+0x75c)=P(queue);
        queue[4]=P(slot);
        queue[5]=P(slot)+8;
        slot[0]=P(command)+4;
        command[0x98/4]=(f&32)?9:11;
    }
};

struct Original {
    script32::State vm;
    Sim sim;
    Brain self;
    U army[0x308/4]{0x137c9bc};
    BP bp[count];
    unit32::Unit units[count];
    unit32::Entity plain;
    Builder builder[count];
    entityset32::Set sets[5];
    Category mobile{},factory{},engineer{};
    std::string lookups;
    static inline Original* current=nullptr;
    Category& Allowed() { return *reinterpret_cast<Category*>(P(army)+0x1c0); }
    Category& Restricted() { return *reinterpret_cast<Category*>(units[0].Obj()+0x698); }
    static U __thiscall At(void*,U ordinal) {
        current->lookups+=std::to_string(ordinal)+",";
        for (U i=0;i<count;++i) if (ordinal==ordinals[i]) return current->bp[i].Obj();
        return 0;
    }
    static U __thiscall FindBp(void*,stats32::Text* name) {
        std::string key(name->c_str(),name->size);
        current->lookups+=key+",";
        for (U i=0;i<count;++i) if (key==names[i]) return current->bp[i].Obj();
        return 0;
    }
    static U __thiscall LookupSet(void*,const char* name) {
        current->lookups+=std::string(name)+",";
        if (!std::strcmp(name,"MOBILE")) return P(&current->mobile);
        if (!std::strcmp(name,"FACTORY")) return P(&current->factory);
        Check(!std::strcmp(name,"ENGINEER"));
        return P(&current->engineer);
    }
    void Set(Category& c,U mask) {
        c.Reset();
        c.Init();
        c.helper=P(&sim.rules);
        for (U n=0;n<count;++n) if (mask&(1u<<n)) c.Add(ordinals[n]);
    }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(army);
        self.At(0xcc)=P(&sim);
        sim.rules.vt[7]=P(reinterpret_cast<void*>(At));
        sim.rules.vt[15]=P(reinterpret_cast<void*>(FindBp));
        sim.rules.vt[50]=P(reinterpret_cast<void*>(LookupSet));
        army[0x268/4]=P(&sim);
        army[0x2f4/4]=P(sets);
        army[0x2f8/4]=army[0x2fc/4]=P(sets+5);
        army[0x300/4]=32;
        army[0x304/4]=36;
        for (U j=0;j<count;++j) {
            Word(bp[j].Obj()+0x5c)=ordinals[j];
            auto& u=units[j];
            Call(0x4fb060,{},{u.Entity()});
            unit32::SetupEntity(u.Entity(),true);
            scripttask32::Attach(vm,u.Entity(),Name(j).c_str());
            Word(u.Obj()+0x198)=Id(j);
            Word(u.Obj()+0x19c)=bp[j%5].Obj();
            Word(u.Obj()+0x1b0)=P(army);
            float pos[]{X(j),-500.f,Z(j)};
            std::memcpy(reinterpret_cast<void*>(u.Obj()+0xb0),pos,sizeof pos);
            Word(sets[j%5].end)=u.Entity();
            sets[j%5].end+=4;
        }
        Word(plain.Obj()+0x194)=bp[2].Obj();
        for (auto* c:{&Allowed(),&Restricted(),&bp[0].Buildable(),&mobile,&factory,&engineer}) c->Init();
        Set(mobile,4);
        Set(factory,31);
        Set(engineer,15);
        PutCategory(vm,sim.rules,"all",{32,33,34,35,36});
        PutCategory(vm,sim.rules,"even",{32,34,36});
        PutCategory(vm,sim.rules,"odd",{33,35});
        PutCategory(vm,sim.rules,"none",{});
        wrapper=P(vm.wrapper);
        U cb[7]{0x133b3ac,P("requireUnit"),P(""),P(""),0,P(reinterpret_cast<void*>(Require)),0};
        Call(0x501450,{0,P(cb)},{wrapper});
        U expired[13]{};
        Call(0x4fb060,{},{P(expired)});
        scripttask32::Attach(vm,P(expired),"dead");
        Call(0x4fb400,{},{P(expired)});
        for (auto* source:failures) {
            blueprint32::Run(vm,source);
            Release(argument);
        }
        Check(!vm.Top());
    }
    ~Original() {
        for (auto* c:{&Allowed(),&Restricted(),&bp[0].Buildable(),&mobile,&factory,&engineer}) c->Reset();
        for (auto& u:units) Call(0x4fb400,{},{u.Entity()});
        current=nullptr;
    }
    void Step(U i) {
        lookups.clear();
        Set(Allowed(),Mask(i,0));
        Set(bp[0].Buildable(),Mask(i,1));
        Set(Restricted(),Mask(i,2));
        for (U j=0;j<count;++j) {
            U f=Flags(i,j),u=units[j].Obj(),t=Target(i,j);
            Word(u+0x18c)=((f>>2)&1)|((f&8)<<5);
            Word(u+0x1a8)=(f&16)<<4;
            Word(u+0x318)=State(i,j);
            Word(u+0x78c)=t<count ? units[t].Entity()+4 : t==count ? plain.Obj()+4:0;
            builder[j].Configure(u,f);
            std::printf("%d%d",int(Call(0x79d170,{0,units[0].Obj()},{bp[j].Obj()})&255),
                        int(Call(0x79a5a0,{0,0,0,0,u})&255));
        }
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf(" %u %s %s\n",i,Result(vm).c_str(),lookups.c_str());
    }
};
} // namespace aibuild
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    for (std::uint32_t fn:{0x106d080,0x106d0e0,0x106d0f0,0x106d130}) Call(fn);
    aibrain32::Describe();
    return aibuild::Run<aibuild::Original>(argc,argv);
}
