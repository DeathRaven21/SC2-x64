#include "bvser.h"
#include "statvalues.h"

namespace {
using namespace bvser32;
using Node=stats32::Node;
using Stats=stats32::Stats;
struct Tree {
    Stats data{};
    Tree() { Call(0x40b650,{0,0,0,0,P(&data)}); }
    ~Tree() { Call(0x40b880,{0,0,0,0,P(&data)}); }
};
void Sample(Node& n) { stats32::SampleTree(n,19); }
unsigned History(Node& n) { return unsigned(n.mHistory.end-n.mHistory.begin); }
void Text(Node& n,const char* s,const char* prev) {
    Call(0x4034a0,{0,P(&n.mString)});
    Call(0x4034a0,{0,P(&n.mPrevString)});
    stats32::Init(n.mString,s);
    stats32::Init(n.mPrevString,prev);
    U result[2]{};
    if (Call(0x41ef40,{P(result),P(&n.mString)})!=P(result) ||
        result[0]!=0xfffffffcu || result[1]!=P(n.mString.c_str())) std::abort();
}
void RemoveRoot(Stats& s) {
    if (s.mRoot) Call(s.mRoot->vt[0],{0,P(s.mRoot)},{1});
    s.mRoot=nullptr;
}
U itemType,treeType;

void Info(U t,unsigned size) {
    U slots=0;
    for (unsigned i=0;i<6;++i) if (Word(t+0x48+4*i)) slots|=1u<<i;
    U name=Call(Slot(t,3),{0,t});
    std::printf("%s %d %d %x %d %d %d %d",reinterpret_cast<const char*>(name),
                Call(0xb5c9c0,{},{name})==t,Word(t+12),slots,Word(t+8)==size,
                Word(t+28)!=0,Word(t+20)!=0,Word(t+24)!=0);
    if (U e=Call(Slot(t,8),{0,t})) {
        if (e!=t) std::abort();
        std::printf(" %s",reinterpret_cast<const char*>(Word(e+0x64)));
        for (U p=Word(e+0x6c);p!=Word(e+0x70);p+=8)
            std::printf(" %s=%d",reinterpret_cast<const char*>(Word(p+4)),int(Word(p)));
    }
    std::putchar('\n');
}

void Destructors() {
    for (U f:{0x41c030u,0x41c300u,0x41c580u,0x41e3d0u,0x41f170u}) {
        for (U flags:{0u,1u}) {
            U t=P(std::calloc(1,0x78));
            if (f==0x41c580 || f==0x41e3d0) Call(0xb5cb00,{0,t});
            else {
                Call(0x41f430,{},{t});
                Call(f==0x41c300?0x41c330:0x41c060,{},{t});
            }
            if (Call(f,{0,t},{flags})!=t) std::abort();
            if (!flags) {
                if (Word(t)!=0x131f4a4 || Word(t+0x6c) || Word(t+0x70) || Word(t+0x74)) std::abort();
                std::free(reinterpret_cast<void*>(t));
            }
        }
    }
}

void Setup() {
    Redirect();
    stats32::PrepareValues();
    Destructors();
    Call(0x41bfa0); Call(0x41d380);
    Call(0x41c270); Call(0x41d3e0);
    Call(0x41c4e0); Call(0x41d060);
    Call(0x41e320);
    itemType=Lookup(0x151cf64);
    treeType=Lookup(0x151cee4);
    for (int phase=0;phase<2;++phase) {
        if (phase) Call(0xb661b0);
        Info(Lookup(0x152c210),4);
        Info(Lookup(0x152c230),4);
        Info(itemType,sizeof(Node));
        Info(treeType,sizeof(Stats));
    }
    Node node{};
    U ref[2]{};
    for (U p:{P(&node),0u}) {
        if (Call(Word(itemType+0x54),{},{P(ref),p})!=P(ref) || ref[1]!=itemType || ref[0]!=p) std::abort();
        if (p) {
            std::puts(node.mName.c_str());
            Call(Word(itemType+0x5c),{},{p});
        }
    }
    Call(Word(itemType+0x48),{},{P(ref)});
    std::puts(reinterpret_cast<Node*>(ref[0])->mName.c_str());
    Call(Word(itemType+0x50),{},{ref[0]});
    Call(Word(itemType+0x50),{},{0});
    Call(Word(treeType+0x50),{},{0});
}

void Save(FILE* file,Stats& s,unsigned mode) {
    Writer a(file);
    if (mode==1) {
        U r[2]{};
        Call(0x41e260,{P(&s),0,0,0,P(r)});
        Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(r),2,0});
        Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(r),1,0});
    } else if (mode==2) a.Write(itemType,s.Root());
    else if (mode==3) Call(0x41e070,{0,P(s.Root())},{P(&a)});
    else if (mode==5) Call(Word(itemType+0x14),{},{P(&a),P(s.Root()),0,0});
    else a.Write(treeType,&s);
}
void Load(FILE* file,Stats& s,unsigned mode);
} // namespace

#include "../statreflect_script.inc"

namespace {
void Load(FILE* file,Stats& s,unsigned mode) {
    Reader a(file);
    if (mode==1) {
        U first=Call(0xb66610,{},{P(&a),0});
        U again=Call(0xb66610,{},{P(&a),0});
        std::printf("%d %d %d ",first==again,Word(first+4)==treeType,Word(first+16));
        Trace(reinterpret_cast<Stats*>(Word(first))->Root());
    } else if (mode==2) a.Read(itemType,s.Root());
    else if (mode==3) Call(0x41e380,{0,0,0,0,P(&s.mRoot),P(&a)},{0});
    else if (mode==5) Call(Word(itemType+0x1c),{},{P(&a),P(s.Root()),0,0});
    else a.Read(treeType,&s);
}
} // namespace

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1?std::atoi(argv[1]):1000,"statreflect_orig.tmp");
}
