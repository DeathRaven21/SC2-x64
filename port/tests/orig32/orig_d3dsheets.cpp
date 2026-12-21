#include "d3dsheets_probe.h"

namespace sheets {
static U fmt[3], indices, vertices, borrowed;
static void Begin(U type,U usage,U n,U loan) {
    Call(0x4441a0,{P(fmt)});
    Call(0x441be0,{0,0,type,0,0,P(fmt)});
    Trace('s',formatData[1],Virtual(P(fmt),0));
    for (U i=0; i<numStreams; ++i) Trace('t',Virtual(P(fmt),4,{i}));
    U streams[MaxStreams]{};
    borrowed=0;
    if (loan<MaxStreams) {
        borrowed=P(std::calloc(1,0x28));
        Call(0x444690,{borrowed,P(device)},{n+10,strides[loan],U(!usage)});
        Check(Call(0x4447d0,{0,0,0,0,0,borrowed})&255);
        streams[loan]=borrowed;
    }
    indices=Call(0x444240,{0,P(device),n},{P(std::calloc(1,0x2c)),usage});
    vertices=Call(0x444980,{},{P(std::calloc(1,0x40)),P(device),P(fmt),n,usage,borrowed?P(streams):0});
    Trace('g',Virtual(indices,8)==P(device),Virtual(vertices,8)==P(device),
          Virtual(vertices,16)==P(fmt),Virtual(vertices,32,{loan})==borrowed);
    if (n) Trace('c',Call(0x444dc0,{0,0,0,0,vertices})&255);
}
static U BufferId(U p,bool index=false) {
    Ref r{};
    Virtual(p,index ? 16 : 4,{P(&r)});
    U id=sheets::Id(r);
    if (index) Call(0x4442f0,{P(&r)});
    else Call(0x444700,{0,P(&r)});
    return id;
}
static void CheckIndices(U first,U size,bool a,bool b) {
    Trace('x',Virtual(indices,12),Virtual(indices,20),BufferId(indices,true));
    bool mapped = Virtual(indices,28,{first,size,a,b})!=0;
    Trace('m',mapped);
    Virtual(indices,32);
    Virtual(indices,36);
    Virtual(indices,40);
}
static void CheckVertices(U first,U size,bool a,bool b) {
    U count=Virtual(vertices,28);
    Trace('y',Virtual(vertices,12),Virtual(vertices,20),count,
          Virtual(vertices,32,{count})==0,Virtual(vertices,32,{~0u})==0);
    for (U i=0; i<count; ++i) {
        U stream=Virtual(vertices,32,{i});
        U id=BufferId(stream);
        Trace('b',i,id);
        if (id) {
            bool mapped=Virtual(stream,8,{first,size,a,b})!=0;
            Trace('m',mapped);
        }
        Virtual(stream,12);
    }
    Virtual(vertices,36);
    Virtual(vertices,40);
}
static void Resize(U n) {
    bool ir=Virtual(indices,24,{n})&255;
    bool vr=Virtual(vertices,24,{n})&255;
    Trace('r',ir,vr,Virtual(indices,20),Virtual(vertices,20));
}
static void Lose() {
    Call(0x4444d0,{indices});
    Call(0x444d40,{0,0,0,0,0,vertices});
    Check(!Virtual(indices,28,{0,1,0,0}));
    Virtual(indices,32);
}
static void Restore(bool fail) {
    failNext=fail;
    bool ir=Call(0x4443d0,{0,0,0,0,0,indices})&255;
    failNext=fail;
    bool vr=Call(0x444ca0,{},{vertices})&255;
    failNext=false;
    Trace('R',ir,vr);
}
static void End() {
    Virtual(indices,4);
    Virtual(vertices,4);
    if (borrowed) {
        Trace('B',BufferId(borrowed));
        Call(0x4448c0,{borrowed});
        Virtual(borrowed,0,{1});
    }
    Call(0x4442f0,{P(fmt+1)});
    Call(0x4441b0,{P(fmt)});
    CheckReferences();
}
} // namespace sheets
#include "../d3dsheets_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return sheets::Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
