#include "vector_length.h"
#include "../visibleindex_fixture.h"

namespace visibleindex {
// This map helper saved EBP *after* establishing its SEH record and
// replaced it with the parent node before checking the length.
__attribute__((naked)) static void __stdcall CaptureLimit(U,U) {
    __asm__ volatile("pushl 8(%esp)\n\tpushl 8(%esp)\n\tcall _CaptureVectorLengthError\n\t"
                     "movl %fs:0,%esp\n\tmovl -0x4c(%esp),%ebp\n\tpopl %eax\n\t"
                     "movl %eax,%fs:0\n\taddl $8,%esp\n\tret");
}
struct Original {
    U index[3]{},entities[8]{};
    static U Word(U p) { return *reinterpret_cast<U*>(p); }
    Original() {
        if (trial&1) Check(Call(0xa8f910,{0,0,0,0,P(index)})==P(index));
        else Call(0xa91bb0,{0,0,0,0,P(index)});
        Check(Call(0xa90c40,{P(index)})==index[1]+8);
        Check(Call(0xa90c50,{P(index)})==index[1]+4);
    }
    ~Original() {
        Call((trial&1)?0xa8f940:0xa90cb0,{P(index)});
        Check(!index[1] && !index[2]);
    }
    U Target(U node) const {
        U p=Word(node+16);
        return p?(p-P(entities))/4+1:0;
    }
    U Size() const {
        Check(Call(0xa91c80,{P(index)})==index[2]);
        return index[2];
    }
    void Add(U id,U target) {
        U entry[]{id,target?P(entities+target-1):0},result[2]{};
        Check(Call(0xa8f990,{P(index)},{P(result),P(entry)})==P(result));
        Check(Word(result[0]+12)==id);
        Check(Call(0xa91be0,{P(index),0,P(&id)})==result[0]);
        Inserted(result[1]&255,Target(result[0]));
    }
    U At(U i) {
        U cursor=0;
        Call(0xa8f970,{P(&cursor),P(index)});
        while (i--) {
            U previous=cursor,out=0;
            Call(0xa92970,{0,0,P(&cursor),0,P(&out)});
            Check(previous==out);
        }
        return cursor;
    }
    void Next(U it) const {
        if (it==index[1]) std::printf(" -");
        else Item(Word(it+12),Target(it));
    }
    void Erase(U i) {
        U out=0;
        Check(Call(0xa8fa50,{},{P(index),P(&out),At(i)})==P(&out));
        Next(out);
    }
    void Remove(U first,U last) {
        U out=0;
        Check(Call(0xa91af0,{0,0,0,0,P(index),P(&out)},{At(first),At(last)})==P(&out));
        Next(out);
    }
    void Trace() {
        std::printf(" [%u]",Size());
        U cursor=0,end=0;
        Call(0xa8f980,{P(&end),P(index)});
        Call(0xa90000,{P(&cursor),end});
        Check(cursor==index[1]);
        if (Size()) {
            U root=Word(cursor+4);
            Check(Call(0xa487f0,{root})==Word(cursor));
            Check(Call(0xa90c20,{root})==Word(cursor+8));
        }
        for (U i=0;i<Size();++i) {
            if (i&1) Call(0xa90f50,{0,0,0,0,P(&cursor)});
            else Call(0xa92980,{0,0,P(&cursor)});
            Check(cursor!=index[1]);
            U entry=Call(0xa90150,{P(&cursor)});
            Check(entry==cursor+12);
            Item(Word(entry),Target(cursor));
        }
        Check(cursor==Word(index[1]));
    }
    static void Limit() {
        Original probe;
        probe.index[2]=0x1ffffffe;
        vector32::expectedMessage="map/set<T> too long";
        HookJump(0xf0dc2a,reinterpret_cast<void*>(CaptureLimit));
        Call(0xa90a20,{0,0,0,0,0,P(probe.index)},{0,0,0,0});
        Check(vector32::captured);
        probe.index[2]=0;
    }
};
} // namespace visibleindex
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return visibleindex::Run<visibleindex::Original>(argc,argv);
}
