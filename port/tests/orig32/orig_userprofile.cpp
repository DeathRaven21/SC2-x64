#include "blueprint.h"
#include "../userprofile_fixture.h"
namespace profiletest {
using bvser32::Word;

// The profile formatter consumes the lower word of a 64-bit display ID.
// This isolated data source has no client, authentication or network API.
struct Identity {
    static std::uint64_t* __thiscall Read(Identity* self,std::uint64_t* out) {
        *out=(std::uint64_t(0xabcdeff1u)<<32)|self->number;
        return out;
    }
    static inline Identity* current=nullptr;
    static Identity* __cdecl Source() { return current; }
    U* table;
    U methods[3]{0,0,P(reinterpret_cast<void*>(Read))};
    U number=0;
    Identity() : table(methods) {}
};
struct Original {
    Identity identity;
    script32::State state;
    U data[29]{};
    Original() {
        Check(Call(0xac7f90,{},{P(data)})==P(data));
        Word(0x18f1c90)=P(data);
        Word(0x18ca654)=P(state.wrapper);
        SetImport(0x10c5b30,reinterpret_cast<void*>(Identity::Source));
        for (U f:{0x1066560,0xacb0d0,0xacb340}) Call(f);
        Call(0x500e80,{0x1528294,0,0,0,0,P(state.wrapper)});
    }
    ~Original() {
        Identity::current=nullptr;
        Word(0x18f1c90)=Word(0x18ca654)=0;
        Call(0xac8020,{0,P(data)});
    }
    void Script(const std::string& code) { blueprint32::Run(state,code); }
    std::string Result() { return blueprint32::Result(state); }
    void Select(const std::string& name,U id,bool supplied) {
        reftest::Text key;
        key.assign(name.c_str(),name.size());
        identity.number=id;
        Identity::current=supplied?&identity:nullptr;
        Call(0xac9c00,{},{P(&key)});
        Check(!state.Top() && !Call(0x41f670,{},{data[22]}));
    }
};
} // namespace profiletest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return profiletest::Run<profiletest::Original>(argc,argv);
}
