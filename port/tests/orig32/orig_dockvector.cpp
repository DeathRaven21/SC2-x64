#include "vector_length.h"
#include "vector_unwind.h"
#include "../dockvector_fixture.h"

namespace dockvector {
struct Original {
    stats32::Vector<Data> list{};
    U reserve;
    explicit Original(U capacity) : reserve(capacity) {
        Check(Call(0xa473d0,{P(&list)})==P(&list));
        Check(!list.begin && !list.end && !list.cap);
        if (capacity) Check(Call(0xa47c70,{0,0,0,0,capacity,P(&list)})&255);
    }
    ~Original() {
        Call(reserve?0xa47cc0:0xa473e0,{0,0,0,0,P(&list)});
        Check(!list.begin && !list.end && !list.cap);
    }
    void Insert(U index,const Data& data,U source,bool append) {
        const Data* input=list.begin && list.begin+source<list.end?list.begin+source:&data;
        if (append) Call(0xa47460,{P(&list)},{P(input)});
        else {
            Data* out=nullptr;
            Check(Call(0xa47c10,{0,0,0,0,0,P(&list)},
                       {P(&out),P(list.begin)+index*12,P(input)})==P(&out));
            Check(out==list.begin+index);
        }
    }
    void Dump() {
        Data *first=nullptr,*last=nullptr;
        Call(0xa47410,{P(&first),P(&list)});
        Call(0xa47420,{P(&last),P(&list)});
        Check(first==list.begin && last==list.end);
        U size=Call(0xa47430,{P(&list)}),capacity=Call(0xa47bf0,{0,P(&list)});
        Check(size==(P(last)-P(first))/12 && capacity==(P(list.cap)-P(first))/12);
        Check(Call(0xa47450,{P(&list)})==P(first));
        std::printf("%u/%u",size,capacity);
        for (auto* v=list.begin;v!=list.end;++v) Show(*v);
        std::puts("");
    }
    static void Limit() {
        Check(Call(0xa481c0)==0x15555555);
        for (U n:{1u,3u,13u,64u}) {
            Data sample{99,0xff812345,3};
            auto* raw=reinterpret_cast<Data*>(Call(0xa484f0,{0,n}));
            Call(0xa49a80,{0,0,P(raw)},{n,P(&sample)});
            for (U i=0;i<n;++i) Check(!std::memcmp(&sample,raw+i,12));
            Call(0xa484e0,{P(raw)});
        }
        vector32::Cleanup(0xa481e0,{0xa48367,0xa48373});
        Check(vector32::Read(0xa4836c)+0xa48370==0xbbc8a0);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xa48450);
        Check(vector32::captured);
    }
};
} // namespace dockvector
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return dockvector::Run<dockvector::Original>(argc,argv);
}
