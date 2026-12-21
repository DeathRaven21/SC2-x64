#include "simconser_fixture.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimConsoleArchive.h"
#include "gpg/Archive.h"
#include "gpg/Log.h"

namespace consolearchive {
using namespace Moho;
using namespace gpg;
static std::unique_ptr<CSimConFunc> function;
struct Monitor final : LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Require(category==1);
        Emit(text);
    }
};

struct Native {
    Sim sim;
    static void Register() {
        SIM_RegisterVariables();
        function=std::make_unique<CSimConFunc>("ArchiveFunc",false,
            [](Sim&,const ConsoleArgs&,SimCommandArgs) { std::abort(); });
    }
    static void Finish() { function.reset(); }
    CSimConVarBase& Var(U i) { return *CSimConCommand::Find(names[i])->AsVariable(); }
    void Set(U i,Sample s) {
        auto* p=Var(i).Instance(sim).Value();
        if (i==4) *static_cast<std::string*>(p)=s.Text();
        else if (i==0) *static_cast<bool*>(p)=s.Word(i)!=0;
        else if (i==2) *static_cast<unsigned char*>(p)=static_cast<unsigned char>(s.Word(i));
        else { U bits=s.Word(i); std::memcpy(p,&bits,4); }
    }
    void Save(FILE* file,Sample s) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        s.Prefix([&](const char* text){ a.WriteString(text); });
        for (U i=5;i;--i) if (s.Present(i-1)) Set(i-1,s);
        WriteSimConsole(a,sim);
    }
    void Load(FILE* file,Sample s) {
        Monitor monitor;
        GetLogBuffer()->AddTarget(&monitor);
        CSimConVarInstanceBase* prior[5]{};
        for (U i=0;i<5;++i) if (s.Prior(i)) {
            Set(i,{s.n+55});
            prior[i]=&Var(i).Instance(sim);
        }
        BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        ReadSimConsole(a,sim);
        auto& values=sim.mConsole.mValues;
        std::vector<CSimConVarInstanceBase*> slots;
        for (U i=0;i<5;++i) {
            auto index=Var(i).mIndex;
            auto* v=index<values.size()?values[index].get():nullptr;
            slots.push_back(v);
            if (prior[i]) Require(prior[i]==v);
            Emit(v!=nullptr);
            if (!v) continue;
            auto* p=v->Value();
            if (i==4) Emit(*static_cast<std::string*>(p));
            else if (i==0) Emit(*static_cast<bool*>(p));
            else if (i==2) Emit(*static_cast<unsigned char*>(p));
            else { U bits; std::memcpy(&bits,p,4); Emit(bits); }
        }
        // Exercise the erase helper independently. A current registration
        // index already fits in the full registry, so lookup normally grows.
        U start=s.n%6,stop=start+(s.n/6)%(6-start);
        auto result=slots.erase(slots.begin()+start,slots.begin()+stop);
        Require(result==slots.begin()+start && slots.size()==5+start-stop);
        for (U i=0;i<slots.size();++i) {
            U index=Var(i<start?i:i+stop-start).mIndex;
            Require(slots[i]==(index<values.size()?values[index].get():nullptr));
        }
    }
};
} // namespace consolearchive
int main(int argc,char** argv) {
    return consolearchive::Run<consolearchive::Native>(argc,argv);
}
