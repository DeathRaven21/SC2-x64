#include "transport_events.h"
#include "../transportevents_fixture.h"

namespace transportevents {
using namespace bvser32;
struct Original {
    U event,iface,listener;
    U locator[5]{0,0,0,0x1546a84,0},vt[2]{P(locator),0};
    U nodes[count][3]{},channels[2][3]{{0x136860c},{0x136860c}};
    Original() {
        Redirect();
        for (U f:{0x6a75e0,0x6a2720,0x6a8b40,0x6a2750,0x6a30d0,0x6a3100,0x6a8020,0x6a3130}) Call(f);
        transport32::RegisterEvents();
        Call(0xb661b0);
        event=bptest::Describe(0x154690c,4);
        iface=bptest::Describe(0x15469a8,12);
        U channel=bptest::Describe(0x1546a48,8);
        listener=bptest::Describe(0x1546a84,12);
        Check(Call(0x6aa170)==event && Call(0x6aa210)==iface && Call(0x6ad180)==channel && Call(0x6aec20)==listener);
        std::printf("%s",reinterpret_cast<const char*>(Word(event+0x64)));
        for (U p=Word(event+0x6c);p!=Word(event+0x70);p+=8)
            std::printf(" %s=%d",reinterpret_cast<const char*>(Word(p+4)),int(Word(p)));
        std::puts("");
        Check(Word(Word(iface+0x2c)+8)==4);
        bptest::ReleaseType(iface);
        for (U j=0;j<2;++j) {
            U tmp[32]{};
            Call(0x41f430,{},{P(tmp)});tmp[0]=Word(event);
            if (j) Call(0x6a25c0,{0,0,0,0,P(tmp)});
            else Call(0x6a25a0,{0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        U raw[26]{};
        Call(0xb5cb00,{0,P(raw)});
        Call(0x6a30a0,{P(raw)});
        Check(Word(raw[11]+4)==channel);
        Call(0x6a3060,{0,0,0,0,P(raw)});
        Check(raw[0]==0x131f4a4);
        for (auto& n:nodes) {
            n[0]=P(vt+1);
            Call(0x6a8ad0,{P(n+1)});
        }
        for (auto& c:channels) Call(0x6a75b0,{P(c+1)});
    }
    ~Original() {
        for (auto& n:nodes) Call(0x6a8ae0,{P(n+1)});
        for (auto& c:channels) Call(0x6a75c0,{P(c+1)});
        transport32::FinishEvents();
    }
    void Bind(U a,bool reading) {
        for (auto& n:nodes) {
            U ref[]{P(n),listener};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void Save(FILE* file,U i) {
        Writer writer(file);
        U obj=P(channels[0]),head=obj+4,a=P(&writer),owner[2]{},value=Value(i);
        Bind(a,false);
        for (U j=0;j<N(i);++j) Call(0x6a8a80,{P(nodes+Index(i,j)),head});
        writer.Write(event,&value);
        switch (i%4) {
        case 0:writer.Write(iface,channels[0]);break;
        case 1:Call(0x6af7a0,{0,0,0,0,0,a},{obj,P(owner)});break;
        case 2:Call(0x6afa80,{},{a,obj,P(owner)});break;
        default:Call(0x6aebe0,{},{a,head,P(owner)});break;
        }
        Call(0x6ac620,{P(owner),N(i)?P(nodes+Index(i,0)):0},{a});
    }
    void Load(FILE* file,U i) {
        Reader reader(file);
        U obj=P(channels[1]),head=obj+4,a=P(&reader),owner[2]{},value=~Value(i),target=1;
        Bind(a,true);
        reader.Read(event,&value);
        Check(value==Value(i));
        switch (i%4) {
        case 0:reader.Read(iface,channels[1]);break;
        case 1:Call(0x6af690,{a},{obj,P(owner)});break;
        case 2:Call(0x6afa50,{0,0,0,0,a},{obj,P(owner)});break;
        default:Call(0x6aebb0,{0,0,0,0,a},{head,P(owner)});break;
        }
        Call(0x6ac5c0,{P(owner),0,0,0,a,P(&target)});
        Check(target==(N(i)?P(nodes+Index(i,0)):0));
        Check(Call(0x6a8a70,{P(channels[0]+1)})&255);
        for (U j=0;j<N(i);++j) {
            U first=0,p=P(nodes+Index(i,j));
            Call(0x6a8a60,{P(&first),head});
            Check(first==p+4 && Call(0x6a8ab0,{head})==p);
        }
        Check(Call(0x6a8a70,{head})&255);
    }
};
} // namespace transportevents
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<transportevents::Original>(argc>1?std::atoi(argv[1]):1024);
}
