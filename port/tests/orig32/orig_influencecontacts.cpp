#include "influence_map.h"
#include "sim_unit_map.h"
#include <iterator>
#include "bvser.h"
#include "../influencecontacts_fixture.h"

namespace influence32 {
// The original unlinks a node before reading its scale for the checksum.
// Keep deleted blocks live until the current Update has finished.
static bool updating=false;
static void* pending[nUnits*2+16];
static U discarded=0;
static void __cdecl Release(void* p) {
    if (!updating) std::free(p);
    else {
        Require(discarded<std::size(pending));
        pending[discarded++]=p;
    }
}
static void AddBit(U set,U index) {
    U result[3]{};
    Call(0x404650,{0,0,0,0,index,P(result)},{set});
}
struct Rules {
    U* vt=methods;
    U methods[51]{},command[10]{},extractors[10]{};
    unsigned queries=0;
    static U __thiscall Lookup(Rules* self,const char* name) {
        ++self->queries;
        if (!std::strcmp(name,"COMMAND")) return P(self->command);
        Require(!std::strcmp(name,"MASSEXTRACTION"));
        return P(self->extractors);
    }
    Rules() {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        for (auto* c:{command,extractors}) Call(0x402ec0,{0,P(c+2)});
        AddBit(P(command+2),Ordinal(8));
        AddBit(P(extractors+2),Ordinal(11));
    }
    ~Rules() {
        for (auto* c:{command,extractors}) Call(0x402df0,{0,P(c+2)});
    }
};
struct Original : Map {
    Rules rules;
    U heights[3]{0,cols*32+1,rows*32+1},terrain[6]{P(heights),0,0,0,cols*32,rows*32};
    U sim[0xb70/4]{},army[nArmies][0x320/4]{},armies[nArmies]{};
    U vt[5]{0,0,0,0,0x5a7620},bp[nTypes][0x938/4]{};
    U events[nUnits][0x768/4]{},perArmy[nUnits][nArmies][13]{};
    unitmap32::DB<nUnits> db;
    static void Byte(U p,bool value) { *reinterpret_cast<unsigned char*>(p)=value; }
    Original() {
        for (int i=0;i<nArmies;++i) {
            armies[i]=P(army[i]);
            auto* a=army[i];
            a[0]=0x137c9bc;
            a[2]=i;
            a[0x268/4]=P(sim);
        }
        for (U i:{0xe0,0x100,0x120}) Call(0x402ec0,{0,armies[viewer]+i});
        AddBit(armies[viewer]+0x100,0);
        AddBit(armies[viewer]+0x120,2);
        AddBit(armies[viewer]+0x120,3);
        for (int i=0;i<nTypes;++i) {
            auto* b=bp[i];
            b[0]=P(vt);
            b[0x5c/4]=Ordinal(i);
            b[0x650/4]=Bits(Cost(i));
            b[0x7b4/4]=Motion(i);
            Byte(P(b)+0x2d6,Flies(i));
            b[0x3fc/4]=Air(i);
            b[0x418/4]=Surface(i);
            b[0x404/4]=Economy(i);
        }
        for (int j=0;j<nUnits;++j) {
            auto* e=events[j];
            e[0]=0x136715c;
            e[0x194/4]=P(bp[j%nTypes]);
            e[0x198/4]=Id(j);
            e[0x75c/4]=P(perArmy[j]);
            db.nodes[j].key=Id(j);
        }
        sim[0x8cc/4]=P(&rules);
        sim[0x8d0/4]=P(terrain);
        sim[0x938/4]=P(armies);
        sim[0x93c/4]=sim[0x940/4]=P(armies+nArmies);
        sim[0x9cc/4]=P(&db);
        Call(0xb7f3f0,{P(sim)+0x58});
        Init(P(sim),armies[viewer]);
        U sentinel=0;
        Call(0x82d210,{P(&sentinel)});
        Require(sentinel==0xf0000000);
        VerifyStorage();
    }
    // Check the two index trees and three vector element sizes against
    // the executable's own iterator and bounds helpers.
    static void VerifyIndex(U tree,U node,bool location) {
        U id=Word(node+12),head=Word(tree+4),root=Word(head+4);
        U data[2]{};
        Call(location ? 0x8323d0:0x831c60,{P(data),tree},{P(&id)});
        Require(data[0]==node);
        Call(location ? 0x834320:0x833480,{tree},{P(data),node+12});
        Require(data[0]==node && !(data[1]&255));
        Require(Call(location ? 0x8324a0:0x831cf0,{root})==Word(head+8));
        Require(Call(location ? 0x8324c0:0x831d10,{root})==Word(head));
        Require(Call(location ? 0x8324e0:0x831d30,{tree})==head+8);
        Require(Call(location ? 0x8324f0:0x831d40,{tree})==head+4);
        Call(location ? 0x830920:0x8302e0,{P(data),tree});
        Require(data[0]==(location ? head:Word(head)));
        if (!location) {
            Call(0x8302f0,{P(data),tree});
            Require(data[0]==head && Call(0x831c90,{tree})==head);
        }
        data[0]=head;
        Call(location ? 0x835720:0x8357a0,{0,0,0,0,P(data)});
        Require(data[0]==Word(head+8));
        Call(location ? 0x835730:0x8357b0,{0,0,P(data),0,P(data+1)});
        Require(data[0]==head && data[1]==Word(head+8));
    }
    void VerifyStorage() {
        U cells=Value()+32;
        Require(Call(0x830cc0,{cells})==cols*rows);
        U data[4]{};
        Call(0x830ca0,{P(data),cells});Call(0x830cb0,{P(data+1),cells});
        Require(data[0]==Cell(0) && data[1]==Cell(cols*rows));
        for (U i=0;i<cols*rows;++i) {
            U at=Cell(i);
            for (U f:{0x830ce0,0x830cf0}) Require(Call(f,{i,0,cells})==at);
            for (U scores:{at+12,at+28}) {
                for (U f:{0x830660,0x830670}) {
                    Call(f,{P(data),scores});
                    Require(data[0]==Word(scores+4));
                }
                for (U f:{0x830680,0x830690}) {
                    Call(f,{P(data),scores});
                    Require(data[0]==Word(scores+8));
                }
                Require(Call(0x8306a0,{scores})==nArmies);
                for (U f:{0x8306c0,0x8306d0})
                    Require(Call(f,{2,scores})==Word(scores+4)+40);
            }
            Require(Call(0x8307b0,{2,at+44})==Word(at+48)+80);
        }
        for (U f:{0x830620,0x830770,0x830c80}) {
            std::memset(data,-1,sizeof data);
            Call(f,{P(data)});
            Require(!data[1] && !data[2] && !data[3]);
            if (f==0x830c80) Call(0x830c90,{P(data)});
            else {
                data[1]=Call(0xefe00e,{},{40});
                data[2]=data[3]=data[1]+40;
                Call(f+16,{0,0,0,0,P(data)});
            }
            Require(!data[1] && !data[2] && !data[3]);
        }
        U cell[15]{};
        for (U f:{0x8302b0,0x831da0}) {
            Call(0x82c660,{},{P(cell)});
            Call(f,{P(cell)});
            Require(!cell[1] && !cell[2]);
        }
        Call(0x830850,{0,0,0,0,P(cell)});
        Require(cell[1] && !cell[2]);
        U id=4;
        Word(Call(0x830880,{P(cell),P(&id)}))=77;
        Require(cell[2]==1);
        Call(0x830bf0,{P(cell)});
        Require(cell[1] && !cell[2]);
        Call(0x8308f0,{P(cell)});
        Require(!cell[1] && !cell[2]);
    }
    ~Original() {
        Reset();
        for (U i:{0xe0,0x100,0x120}) Call(0x402df0,{0,armies[viewer]+i});
    }
    void DisableArmy(int i,bool v) { Byte(armies[i]+0x1e8,v); }
    void Status(int j,bool hidden,bool dead,U layer,U flags) {
        U p=P(events[j]);
        db.nodes[j].value=hidden ? 0:p;
        Word(p+0x14c)=layer;
        Byte(p+0x185,dead);
        perArmy[j][viewer][1]=flags;
        Require(bool(Call(0x82c700,{viewer,p})&255)==bool(flags&4));
        Require(bool(Call(0x82c720,{viewer,p})&255)==bool(flags&16));
    }
    void Add(U id,const Point& p,int b) { Call(0x82cfe0,{},{Value(),id,P(&p),P(bp[b])}); }
    void Refresh(U id,const Point& p,int b) { Call(0x82d300,{Value()},{id,P(&p),P(bp[b])}); }
    void Erase(U id) { Call(0x82d260,{},{Value(),id}); }
    void Update() {
        updating=true;
        Call(0x82d8d0,{},{Value()});
        updating=false;
        while (discarded) std::free(pending[--discarded]);
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        for (auto v:digest) Show(v);
        Show(rules.queries);
    }
    int Count() { return int(raw[7]); }
    int Describe(int j) {
        U id=Id(j),found=0;
        Call(0x830c20,{P(&found),Value()+20},{P(&id)});
        if (found==raw[6]) return 0;
        VerifyIndex(Value()+20,found,true);
        U index=Word(found+16),at=Cell(int(index));
        Call(0x8305c0,{P(&found),at},{P(&id)});
        Require(found!=Word(at+4));
        VerifyIndex(at,found,false);
        U e[10]{};
        Call(0x82d220,{P(e),found+16});
        Require(e[0]==id && e[1]==armies[j/12]);
        Show(j);Show(index);Show(e[2]);Show(e[3]);Show(e[4]);
        Show((e[5]-P(bp))/sizeof(bp[0]));Show(e[6]);Show(e[7]&255);Show(e[8]);Show(e[9]);
        return 1;
    }
};
} // namespace influence32

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xbbc8a0,reinterpret_cast<void*>(influence32::Release));
    return influence::Updates<influence32::Original>(argc>1?std::atoi(argv[1]):512);
}
