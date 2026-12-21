#include "bvser.h"
#include "../mapareas_fixture.h"

namespace mapareas {
using namespace bvser32;
struct Original {
    U heights[3]{0,65,33};
    struct Map { U samples,other; Rect2i playable; } map{P(heights),0,{3,4,55,21}};
    U sim[0xb00/4]{};
    U saved=P(sim)+0xa58,frame=P(sim)+0xa48;
    Original() { Word(P(sim)+0x8d0)=P(&map); }
    ~Original() {
        for (auto v:{saved,frame})
            if (Word(v+4)) Call(0xefe003,{},{Word(v+4)});
    }
    static Rect2i* Resize(U v,unsigned count) {
        Call(0x87f860,{v,count});
        return reinterpret_cast<Rect2i*>(Word(v+4));
    }
    void Save(FILE* file,Input input) {
        map.playable=input.Playable();
        auto* data=Resize(saved,input.Count());
        for (unsigned i=0;i<input.Count();++i) data[i]=input.Area(i);
        *Resize(frame,1)=input.Area(-2);
        Writer a(file);
        Call(0x877720,{0,0,0,0,0,P(sim)},{P(&a)});
    }
    void Load(FILE* file,Input input) {
        Resize(saved,input.Old());
        auto* data=Resize(frame,input.Pending());
        for (unsigned i=0;i<input.Pending();++i) data[i]=input.Area(-1);
        Reader a(file);
        Call(0x877870,{},{P(sim),P(&a)});
        Emit(map.playable);
        U published[4]{};
        Call(0x4540d0,{0,frame,P(published)});
        if (Word(frame+4)!=Word(frame+8)) std::abort();
        for (auto v:{saved,P(published)}) {
            auto size=(Word(v+8)-Word(v+4))/sizeof(Rect2i);
            if (size!=(v==saved || input.Count()?input.Count():input.Pending())) std::abort();
            for (unsigned i=0;i<size;++i) Emit(reinterpret_cast<Rect2i*>(Word(v+4))[i]);
        }
        if (published[1]) Call(0xefe003,{},{published[1]});
    }
};
} // namespace mapareas

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0xb5d550); Call(0xb5e800);
    Call(0xb6fe20); Call(0xb703a0); Call(0xb661b0);
    return mapareas::Run<mapareas::Original>(argc,argv);
}
