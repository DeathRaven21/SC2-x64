#include "unit_runtime.h"
#include "console.h"
#include "script_state.h"
#include "taskcounts.h"
#include "../purge_fixture.h"

namespace purge {
using bvser32::Word;
struct Original {
    script32::State vm;
    U sim[0xb70/4]{},raw[20]{},db=P(raw),head=P(sim)+0xae8,command;
    unit32::Entity objects[count];
    U& Field(U offset) { return sim[offset/4]; }
    Original() {
        Call(0xb7f3f0,{P(sim)+0x58});
        Field(0x954)=0xff;
        Field(0x8dc)=P(vm.wrapper);
        Word(head)=Word(head+4)=head;
        Call(0x1078350);
        console32::TempText name("Purge");
        command=Call(0x861f70,{},{P(&name)});
        Check(command==0x18dd264 && Word(command+12)==0x76d760 && !(Word(command+8)&255));
        Check(Call(0x76cb10,{},{db})==db);
        for (U i=0;i<count;++i) {
            U prefix=Prefix(i),e=objects[i].Obj(),id=0;
            if ((prefix>>28)==3) Word(e)=0x136715c;
            Word(e+0x1a4)=P(sim);
            Call(0x76cd60,{},{db,P(&id),prefix});
            Word(e+0x190)=id;
            Call(0x76cdf0,{0,db},{id,e});
        }
    }
    ~Original() {
        for (auto& e:objects) Call(0x76cf70,{db},{Word(e.Obj()+0x190)});
        Call(0x76cc90,{},{db});
        Call(0x10acdd0);
        for (U offset:{0x90c,0x9fc,0xaac}) if (Field(offset)) Call(0xbbc8a0,{},{Field(offset)});
    }
    void Prepare(bool enabled,bool active) {
        *reinterpret_cast<unsigned char*>(P(sim)+0x906)=enabled;
        Field(0x9cc)=active ? db : 0;
    }
    void Direct() {
        console32::TempArgs args;
        args.Push("Purge");args.Push("prop");args.Push("1");
        Call(Word(command+12),{},{P(sim),P(&args),0,0,0});
    }
    void Execute(const char* line) { Call(0x861fa0,{},{P(sim),P(line),0,0,0}); }
    void Show() {
        for (U p=Field(0xaac);p!=Field(0xab0);p+=sizeof(console32::Text)) {
            std::printf("[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Field(0xab0)=Field(0xaac);
        U queue=P(sim)+0xac8,blocks=Word(queue+0x10),size=Word(queue+0x1c);
        for (U i=0;i<size;++i) floats::Print(Word(Word(Word(blocks+4*(i/4))+4*(i%4))+0x190));
        for (U i=0;i<Word(queue+0x14);++i) if (U block=Word(blocks+4*i)) Call(0xbbc8a0,{},{block});
        if (blocks) Call(0xbbc8a0,{},{blocks});
        std::memset(reinterpret_cast<void*>(queue),0,32);
        std::putchar('/');
        while (Word(head+4)!=head) {
            U node=Word(head+4),e=node-0x60;
            auto& destroyed=*reinterpret_cast<unsigned char*>(e+0x1a1);
            Check(destroyed);
            floats::Print(Word(e+0x190));
            destroyed=0;
            Call(0x76cc20,{node});
        }
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        floats::Print(digest);
    }
};
} // namespace purge

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=purge::Run<purge::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
