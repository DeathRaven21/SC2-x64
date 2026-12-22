#include "bvser.h"
#include "statvalues.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../sceneentries_fixture.h"

namespace sceneentries {
using bvser32::Word;
constexpr U list=0x18f2430;
struct Original {
    U nodes[40][17]{},files[40]{};
    U Id(U node) { return node?(node-P(nodes))/sizeof(nodes[0]):~0u; }
    Original() {
        Check(Call(0xb2a840,{},{0})==list);
        Call(0xb29030,{list});
        Check(!Word(list+4) && !Word(list+8) && !Word(list+12));
    }
    ~Original() {
        for (U p=Word(list+4);p!=Word(list+8);p+=8) Call(0x4034a0,{0,Word(p)+0x28});
        if (Word(list+4)) Call(0xbbc8a0,{},{Word(list+4)});
        Word(list+4)=Word(list+8)=Word(list+12)=0;
    }
    void Insert(U id,U at,bool append,bool wrap) {
        auto pair=nodes[id];
        stats32::Init(*reinterpret_cast<stats32::Text*>(pair+10),Name(id).c_str());
        U slot[]{P(pair),P(files+id)};
        if (append) Call(0xb28f20,{0,0,P(slot)});
        else if (wrap) {
            U result=0;
            Check(Call(0xb28f90,{0,0,P(slot),0,0,list},{P(&result),Word(list+4)+8*at})==P(&result));
            Check(result==Word(list+4)+8*at && Word(result)==P(pair));
        }
        else Call(0xb2a5f0,{0,list},{Word(list+4)+8*at,P(slot)});
    }
    void Retire(U at,U end) {
        for (U p=at;p!=end;p+=8) Call(0x4034a0,{0,Word(p)+0x28});
    }
    void Erase(U first,U last,bool one) {
        U start=Word(list+4)+8*first,end=Word(list+4)+8*last,result=~0u;
        Retire(start,end);
        if (one) Check(Call(0xb28fd0,{P(&result),0,0,0,0,list},{start})==P(&result));
        else Check(Call(0xb2a520,{P(&result)},{start,end})==P(&result));
        Check(result==start);
    }
    void Clear() {
        Retire(Word(list+4),Word(list+8));
        Call(0xb29010);
    }
    void Dump() {
        U first=Word(list+4),last=Word(list+8),cap=Word(list+12);
        std::printf(" [%u/%u]",(last-first)/8,(cap-first)/8);
        for (U p=first;p!=last;p+=8) {
            U id=Id(Word(p));
            Check(id<40 && Word(p+4)==P(files+id));
            std::printf(" %u",id);
        }
    }
    void Move(U id,bool back) {
        U p=nodes[id][16]?P(nodes[id]):0;
        Call(back?0xb26e50:0xb26ee0,{0,list,p});
    }
    void Lookup(const char* name) { std::printf(" =%u",Id(Call(0xb26cf0,{},{list,P(name)}))); }
};
void Fill() {
    U source[]={23,71},slots[16]{};
    for (U n=0;n<=8;++n) {
        Check(Call(0xb2a820,{0,0,P(source),0,n,P(slots)})==P(slots)+8*n);
        for (U i=0;i<2*n;++i) Check(slots[i]==source[i%2]);
        std::memset(slots,0,sizeof(slots));
        Check(Call(0xb2fa40,{0,0,P(slots)},{n,P(source)})==P(slots)+8*n);
        for (U i=0;i<2*n;++i) Check(slots[i]==source[i%2]);
    }
}
} // namespace sceneentries
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    vector32::Cleanup(0xb2a5f0,{0xb2a73e,0xb2a74a});
    sceneentries::Fill();
    int result=sceneentries::Run<sceneentries::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
    Call(0xb2c380);
    sceneentries::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}