#include "unit_methods.h"
#include "unit_command.h"
#include "statvalues.h"
#include "../unitluacast_fixture.h"

namespace unitluacast {
using namespace unitmethods32;
struct Original {
    script32::State vm;
    unit32::Unit actor,other,expired;
    unit32::Entity entity;
    Original() {
        blueprint32::Run(vm,init);
        auto attach=[&](U e,bool unit,const char* name) {
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,unit);
            scripttask32::Attach(vm,e,name);
        };
        attach(actor.Entity(),true,"actor");
        attach(other.Entity(),true,"other");
        attach(entity.Obj(),false,"entity");
        attach(expired.Entity(),true,"expired");
        blueprint32::Run(vm,refs);
        Call(0x4fb400,{},{expired.Entity()});
    }
    ~Original() {
        for (U e:{actor.Entity(),other.Entity(),entity.Obj()}) Call(0x4fb400,{},{e});
    }
    void Play(const Trial& t) {
        U value[5]{};
        Get(P(vm.wrapper),value,t.key);
        auto unit=Call(0x7d8d00,{0,0,0,0,0,P(value)});
        Release(value);
        Check(!unit || unit==actor.Obj() || unit==other.Obj());
        std::printf("%u ",!unit ? 0u:unit==actor.Obj()?1u:2u);
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P(t.key)});
        for (U i:{1u,2u,U(-1)}) std::printf("%u",Call(0x7d9fb0,{},{L,i})&1);
        Call(0x426690,{},{L,1});
        U a[2]{},b[2]{},move=t.move,command=t.command;
        Check(Call(0x7d8d90,{},{P(a),P(&move)})==P(a));
        Check(Call(0x7d8f50,{P(&command),0,0,0,P(b)})==P(b));
        Check(a[0]==P(&move) && a[1]==Lookup(0x1539c84));
        Check(b[0]==P(&command) && b[1]==Lookup(0x153cf60));
        for (auto* ref:{a,b}) {
            stats32::Text text{};
            Call(bvser32::Slot(ref[1],4),{0,ref[1]},{P(&text),P(ref)});
            std::printf(" %s",stats32::Take(text).c_str());
        }
        Call(0xecf870,{},{L,P(t.token.c_str())});
        U item[0xa8/4]{},word=Call(0x41b060,{},{L,U(-1)});
        item[0x24/4]=~t.previous;
        item[0x44/4]=t.previous;
        item[0x90/4]=t.type;
        item[0x94/4]=t.mode;
        stats32::Text label{};
        stats32::Init(label,"prior");
        std::memcpy(item+0x28/4,&label,sizeof label);
        Call(0x7d8f30,{0,0,P(item),0,P(&word)});
        Check(item[0x24/4]==word && !std::memcmp(item+0x28/4,&label,sizeof label));
        std::printf(" %u %u %u\n",item[0x44/4],item[0x90/4],item[0x94/4]);
        Call(0x426690,{},{L,1});
        Check(!vm.Top());
    }
};
} // namespace unitluacast
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitmethods32::Prepare();
    cmd32::RegisterCommand();
    for (unsigned f:{0x1069960,0x1069980,0xb661b0}) Call(f);
    return unitluacast::Run<unitluacast::Original>(argc,argv);
}
