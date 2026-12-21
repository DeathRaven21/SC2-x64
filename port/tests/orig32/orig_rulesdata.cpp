#include "rule_entities.h"
#include "vfs.h"
#include "abilitytypes.h"
#include "skirmish_bp.h"
#include "../rulesdata_fixture.h"
#include "stock_simulation_original.h"

namespace rulesdata {
using namespace bind32;

static U __thiscall Resolve(U self,U output,const char* name,U info) {
    Check(self==P(&fs) && !info);
    auto path=meshbp::Resolve(name);
    return Call(0x4058a0,{0,output},{P(path.c_str())});
}
static void Setup() {
    bind32::Entities();
    methods[3]=P(reinterpret_cast<void*>(Resolve));
    HookJump(0xf21edc,reinterpret_cast<void*>(ability32::FormatText));
    // Entity setup has already installed the shared path, layer, string,
    // category, animation tree, class and primitive type registrations.
    for (U f=0x1068090;f<=0x10682f0;f+=32) Call(f);
    for (U f:{0x106b940,0x106b960,0x10683a0,0x10683c0,0x10683e0,0x1068310,0x1068330,0x1068360,
              0x1068f40,0x1068f60,0x1068f80,0x1068fb0,0x1068ff0,
              0x51c3f0,0x1068410,0x1068430,0x1068450,0x1068470,0x1068490,0x10684b0,0x10684d0,0x1068500,
              0x1068540,0x1068560,0x1068590,0x10685d0,0x10685f0,0x1068610,0x1068640,0x1068680,0x10686a0,
              0x1067040,0x1067060,0x1068cf0,0x1068d10,0x1068d50,0x1068830,0x1068840,0x1068860,0x1068880,0x10688a0,
              0x1067a50,0x1067a70,0x1067c90,0x1067cb0}) Call(f);
    for (U f=0x1084120;f<0x1084600;f+=96) { Call(f); Call(f+32); }
    for (U f:{0x10692d0,0x10692e0,0x1069300,0x10694a0,0x10695e0,0x1069600,
              0x1069760,0x1069780,0x10697a0}) Call(f);
    for (U f=0x1069850;f<0x1069950;f+=32) Call(f);
    skirmish32::RegisterBlueprints();
    bind32::Install({});
    CategoryBindings();
    for (U i=0;i<25;++i) Call(0x106a160+16*i);
}

struct Driver : EntitiesSession {
    explicit Driver(const char* code,const std::string& mods={})
        :EntitiesSession(code ? code : "debug.debug=nil doscript('/lua/RuleInit.lua')",false,mods) {
        auto L=State(rules);
        int top=bpdata::Stack{L}.Top();
        Check(top==0 || top==1);
        if (top) bpdata::Stack{L}.Pop(1);
    }
    void Simulation(const char*) { stocksim::Original(rules); }
    bool Next(std::string& source,std::string& kind) {
        auto L=State(rules);
        if (!bpdata::Read(stdin,L,source,kind)) return false;
        U obj[5]{};
        Call(0x46f450,{0,P(obj)},{Wrapper(rules),U(-1)});
        Call(0x426690,{},{L,1});
        Set(L,obj,"input");
        Release(obj);
        return true;
    }
    const char* Type(U obj) const {
        auto type=Call(Slot(obj,0),{0,obj});
        return bptest::Name(type);
    }
    void Effects(U offset) const {
        U header=Word(rules+offset+8);
        for (U node=Word(header);node!=header;node=Word(node)) {
            U obj=Word(node+12);
            Check(Word(obj+4)==rules);
            auto* id=reinterpret_cast<stats32::Text*>(obj+8);
            Emit(Type(obj),id->c_str(),U32(Word(node+8))+Snapshot(obj));
        }
    }
    void Report() const {
        Call(0x5b4600,{0,rules});
        U count=Call(0x5acc30,{0,rules});
        for (U i=0;i<count;++i) {
            U obj=Call(0x5b6f60,{0,rules},{i});
            Check(obj && Word(obj+0x5c)==i);
            auto result=U32(i);
            std::string type=Type(obj);
            if (type=="RUnitBlueprint") {
                result+=U32((Word(obj+0x8e8)-Word(obj+0x8e4))/4);
                for (U p=Word(obj+0x8e4);p!=Word(obj+0x8e8);p+=4) {
                    U weapon=Word(p),ordinal=Word(weapon+0x5c);
                    Check(Call(0x5b6f60,{0,rules},{ordinal})==weapon);
                    result+=U32(ordinal);
                }
                result+=Build(obj);
            }
            if (type=="RWeaponBlueprint") result+=U32(Word(obj+0x3bc));
            U value[5]{};
            Check(Call(0x55b530,{0,0,0,0,obj,P(value)},{Wrapper(rules)})==P(value));
            Call(0x4267e0,{0,P(value)});
            result+=Text(bpdata::Export(State(rules),-1));
            Call(0x426690,{},{State(rules),1});
            Release(value);
            Emit(type,reinterpret_cast<Blueprint*>(obj)->id.c_str(),result+Snapshot(obj));
        }
        Effects(0xe4);
        Effects(0x8c);
        Effects(0xb8);
        U head=Word(Word(rules+0x1ec)+4);
        for (U node=Word(head);node!=head;Call(0x5bb630,{0,0,P(&node)})) {
            auto* key=reinterpret_cast<stats32::Text*>(node+16);
            Emit("category",key->c_str(),Category(node+0x30));
        }
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    rulesdata::Setup();
    if (rulesdata::SimFiles(argc,argv)) stocksim::Initialize();
    int result;
    if (rulesdata::FromFiles(argc,argv)) {
        // Enable only debug and bitlib in addition to the restricted VM.
        auto* libs=reinterpret_cast<uint32_t*>(0x131f2f0);
        std::copy_n(libs+14,2,libs+8);
        std::copy_n(libs+20,2,libs+10);
        libs[12]=0;
        for (uint32_t entry:{0x5b2f50,0x5b2fe0,0x503150,0x503350,0x46fe40,0x470060,0x470500,0x470620,0x470740,0x470840,
                             0x1066590,0x10665a0,0x10665b0,0x1066b20,0x1066b80}) Call(entry);
        for (uint32_t f=0x1066830;f<=0x1066890;f+=16) Call(f);
        SetImport(0x10c556c,reinterpret_cast<void*>(FileTimeToLocalFileTime));
        SetImport(0x10c5568,reinterpret_cast<void*>(FileTimeToSystemTime));
        SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
        bvser32::Word(0x18ca488)=0;
        vfs32::Prepare(nullptr);
        watch32::Install();
        {
            vfs32::Vfs files({},".");
            files.Add("data","/",true);
            if (argc>3) files.Add(argv[3],"/",false);
            if (rulesdata::SimFiles(argc,argv)) files.Add("loc.scd","/",false);
            result=rulesdata::FromDisk<rulesdata::Driver>(argc,argv);
        }
        disk32::Finish();
    } else result=rulesdata::Run<rulesdata::Driver>(argc,argv);
    entitytest::Shutdown();
    return result;
}
