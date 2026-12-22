#include "bvser.h"
#include "statvalues.h"
#include "../mapboards_fixture.h"

namespace mapboards {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U slots[29]{},service=P(slots);
static U __cdecl NoAccount() { return 0; }
static U __cdecl Stats() { return P(&service); }
static std::uint64_t __thiscall Find(U self,const char* name,U order,U display) {
    Check(self==P(&service));
    Search(name,order,display);
    return 0;
}
static U __cdecl Setup() { return 0x18f95a0; }
static U __stdcall LoadCatalog(U owner,U a,U b) {
    Check(owner==0x18f95a0);
    Load(a,b);
    return 0;
}
static void Redirect() {
    slots[20]=P(reinterpret_cast<void*>(&Find));
    Word(0x10c5b30)=P(reinterpret_cast<void*>(&NoAccount));
    Word(0x10c5b14)=P(reinterpret_cast<void*>(&Stats));
    HookJump(0xaff250,reinterpret_cast<void*>(Setup));
    HookJump(0xac1c80,reinterpret_cast<void*>(LoadCatalog));
}

struct Original {
    U owner[16]{},selected=P(owner)+12*Group(),maps=P(owner)+48;
    U records[12][0x114/4]{},handles[24][0x98/4]{};
    stats32::Text& Text(U i) { return *reinterpret_cast<stats32::Text*>(records[i]); }
    Original() {
        Byte(0x18ca670)=Byte(0x18f2341)=0;
        Word(0x18f959c)=1;
        Word(0x18f95a4)=P(records);
        Word(0x18f95a8)=P(records)+Maps()*0x114;
        for (U i=0;i<Maps();++i) stats32::Init(Text(i),Id(i).c_str());
        for (U i=0;i<5;++i) Call(0xb0c3e0,{0,0,0,0,P(owner)+12*i});
        for (auto& handle:handles) Call(0xaff090,{},{P(handle)});
    }
    ~Original() {
        for (U i=0;i<5;++i) Call(0xb0c410,{P(owner)+12*i});
        for (auto& handle:handles) Call(0xaff130,{0,P(handle)},{0});
        for (U i=0;i<Maps();++i) stats32::Take(Text(i));
        Word(0x18f959c)=Word(0x18f95a4)=Word(0x18f95a8)=0;
    }
    void LoadMaps() { Call(0xb08fd0,{},{P(owner)}); }
    U Lookup(U table,const char* key) {
        U out=0;
        Call(0xb0c550,{P(&out),table},{P(&key)});
        return out;
    }
    bool Add(U i) {
        U actor=P(handles[i]),info[11]{};
        Call(0xaff040,{0,0,0,0,P(info),P(keys[i])});
        Call(0xb0af20,{0,actor},{info[0],info[1],info[2],info[3],info[4],info[5],
                                 info[6],info[7],info[8],info[9],info[10]});
        U data[]{P(keys[i]),actor},result[2]{};
        Call(0xb0c460,{selected},{P(result),P(data)});
        Check(result[0]==Lookup(selected,keys[i]));
        return result[1]&255;
    }
    void Show() {
        U first=0,last=0;
        Call(0xb0c440,{P(&first),selected});
        Call(0xb0c450,{P(&last),selected});
        Check(last==Word(selected+4) && Lookup(selected,keys[24])==last);
        if (first!=last) {
            Check(Lookup(selected,reinterpret_cast<const char*>(Word(first+12)))==first);
            U back=Word(last+8);
            Check(Lookup(selected,reinterpret_cast<const char*>(Word(back+12)))==back);
        }
        bool all=Call(0xb0ab50,{0,0,0,0,P(owner)})&255;
        Check(all==Byte(P(owner)+0x3c));
        State(Word(maps+8),Word(selected+8),all,Call(0xb0ab10,{selected})&255);
    }
    void Complete(U table,const char* key,const std::string& name) {
        U node=Lookup(table,key),result[6]{};
        Check(node!=Word(table+4));
        U actor=Word(node+16);
        Check(name==reinterpret_cast<const char*>(Call(0xb0b170,{actor})));
        Call(0xb0aca0,{0,actor},{P(result),0});
    }
    void Mark(U i) { Complete(selected,keys[i],keys[i]); }
    void CompleteMap(U i) {
        Complete(maps,Text(i).c_str(),"Uni_"+Id(i));
        std::string copy=Id(i);
        Check(Lookup(maps,copy.c_str())==Word(maps+4));
    }
    void Erase(U first,U last) {
        U begin=Lookup(selected,keys[first]),end=Lookup(selected,keys[last]),next=0;
        Call(0xb0d7c0,{0,0,0,0,selected,P(&next)},{begin,end});
        Check(next==end);
    }
    void Clear() {
        U end=Word(maps+4),node=Word(end);
        while (node!=end) {
            Call(0xaff130,{0,Word(node+16)},{1});
            Call(0xb0df00,{0,0,P(&node)});
        }
        Call(0xb0c520,{selected});
        Call(0xb0c520,{maps});
    }
};
} // namespace mapboards
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    mapboards::Redirect();
    return mapboards::Run<mapboards::Original>(argc,argv);
}