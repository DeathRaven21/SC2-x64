#include "unit_archive.h"
#include "entity_db_archive.h"
#include "../entitydbser_fixture.h"

namespace entityser {
using namespace bvser32;
struct Original : unitarchive32::World {
    entityset32::Set sets[3];
    U registry=bptest::Describe(0x154e340,80),setType=Lookup(0x154e418);
    Original() {
        U desc[26]{};
        Call(0x76ea30,{P(desc)});
        for (U j:{18,20,21,23}) Check(desc[j]==Word(registry+4*j));
        U ref[2]{},storage[20]{};
        Call(0x770460,{},{P(ref)});
        Check(ref[1]==registry && ref[0]);
        Call(0x7704e0,{},{ref[0]});
        Call(0x770500,{},{P(ref),P(storage)});
        Check(ref[1]==registry && ref[0]==P(storage));
        Call(0x770560,{},{P(storage)});
        Call(0x770500,{},{P(ref),0});
        Check(ref[1]==registry && !ref[0]);
        auto* ptr=storage;
        Call(0x76cb10,{},{P(ptr)});
        Check(Call(0x770610,{0,0,0,0,P(ptr)},{0})==P(ptr));
        Call(0x76d190,{0,0,0,0,P(desc)});
        bptest::ReleaseType(registry);
    }
    void Bind(U archive,bool read) {
        World::Bind(archive,read);
        for (auto& set:sets) {
            U ref[]{P(&set),setType};
            if (read) Call(0xb668c0,{0,0,0,0,0,archive},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,archive});
        }
    }
    void Extras(U archive,bool read) {
        U owner[2]{},set=0;
        alignas(8) U pool[0xcb0/4]{};
        Call(0x4037b0,{},{P(pool)});
        if (read) {
            Call(0x771600,{P(owner),archive,0,0,0,P(&set)});
            Check(set==P(sets));
            Call(0x771b80,{P(owner),0,0,0,archive,P(&set)});
            Check(set==P(sets+1));
            Call(0x771fd0,{P(owner),0,0,0,archive,P(&set)});
            Check(set==P(sets+2));
            Call(0x771bb0,{0,0,0,0,archive},{P(pool),P(owner)});
            Check(Call(0x771680,{archive},{P(pool),P(owner)})==archive);
            U e=1;
            Check(Call(0x771590,{P(owner),0,0,0,0,archive},{P(&e)})==archive && !e);
        } else {
            set=P(sets);
            Call(0x771610,{P(&set),P(owner)},{archive});
            set=P(sets+1);
            Call(0x771b90,{P(&set),P(owner),0,0,0,archive});
            set=P(sets+2);
            Call(0x772030,{P(owner),set},{archive});
            Call(0x771be0,{},{archive,P(pool),P(owner)});
            Check(Call(0x7716c0,{0,0,0,0,0,archive},{P(pool),P(owner)})==archive);
            Check(Call(0x771560,{P(owner),0},{archive})==archive);
        }
        U ref[]{P(sets),setType};
        Check(Call(0x772240,{},{P(ref)})==P(sets) && !pool[0]);
        Call(0x403f30,{0,0,0,0,P(pool)});
    }
    static U New(U size) {
        U p=Call(0xefe00e,{},{size});
        std::memset(reinterpret_cast<void*>(p),0,size);
        return p;
    }
    void Add(Batch b) {
        U units[4]{},actors[5]{};
        for (U j=0;j<b.Count();++j) {
            U id=Allocate(b.Prefix(j));
            Check(id==b.Prefix(j));
            U e;
            if (j<b.Units()) {
                U p=units[j]=New(0x9b8);
                Check(Call(0x795480,{},{p,sim})==p);
                Word(p+0x19c)=P(blueprint);
                Word(p+0x818)=b.i*7+j;
                if (j%2) {
                    U q=Word(p+0x75c)=New(44);
                    Check(Call(0x794c10,{},{q,p})==q);
                    Word(q+0x24)=b.i*31+j;
                    *reinterpret_cast<unsigned char*>(q+0x28)=0;
                }
                e=p+8;
            } else {
                e=New(0x2c8);
                Call(0x75d460,{},{e,sim,0x800});
            }
            Word(e+0x190)=id;
            Word(e+0x1d8)=(b.i+j)%6;
            Call(0x76cdf0,{0,db},{id,e});
            actors[j]=e;
        }
        for (U j=0;j<b.Units();++j) {
            Call(0x664000,{units[j]+0x774,units[(j+1)%b.Units()]});
            Call(0x664000,{units[j]+0x78c,actors[b.Count()-1]});
        }
        if (b.Reserved()) Check(Allocate(Batch::reservation)==Batch::reservation);
        for (U j=b.Count();j--;) if (b.Pending(j)) {
            U e=actors[j],head=database[9];
            *reinterpret_cast<unsigned char*>(e+0x1a2)=1;
            U node=Call(0x7652b0,{},{head,Word(head+4),P(&e)});
            Call(0x7652f0,{0,db+32});
            Word(head+4)=node;
            Word(Word(node+4))=node;
        }
        for (U j=0;j<b.Sets();++j) Call(0x76d000,{P(sets+b.SetIndex(j)),db});
    }
    void CheckRestored(Batch b) {
        U node=database[7];
        for (U j=0;j<b.Sets();++j) {
            Check(node==P(sets+b.SetIndex(j)));
            node=Word(node+4);
        }
        Check(node==db+24);
        Check(database[2]==b.Count()+b.Reserved() && database[5]==database[2]);
        U pending=Word(database[9]);
        for (U j=b.Count();j--;) {
            U e=Find(b.Prefix(j));
            Check(e && Word(e+0x1a4)==sim && *reinterpret_cast<unsigned char*>(e+0x1a2)==b.Pending(j));
            if (j<b.Units()) {
                U p=e-8;
                Check(Word(p+0x19c)==P(blueprint) && Word(p+0x818)==b.i*7+j);
                Check(Word(p+0x774)==Find(b.Prefix((j+1)%b.Units()))-4);
                Check(Word(p+0x78c)==Find(b.Prefix(b.Count()-1))+4);
                U q=Word(p+0x75c);
                Check(bool(q)==bool(j%2) && (!q || Word(q+0x24)==b.i*31+j));
            }
            if (b.Pending(j)) {
                Check(pending!=database[9] && Word(pending+8)==e);
                pending=Word(pending);
            }
        }
        Check(pending==database[9]);
    }
    void Finish(Batch b,bool loaded) {
        if (b.Reserved()) Call(0x76cf70,{db},{Batch::reservation});
        Call(0x76ce40,{},{db});
        Check(!database[10]);
        for (U j=0;j<b.Count();++j) {
            U e=Find(b.Prefix(j));
            Check(bool(e)!=b.Pending(j));
            if (loaded) {
                U next=Allocate(b.Prefix(j));
                std::printf("%x ",next);
                Call(0x76cf70,{db},{next});
            }
            if (e) {
                if (j<b.Units()) Call(0x7a6dd0,{},{e-8});
                else Call(0x766c00,{},{e});
            }
        }
        Check(!database[2] && Word(head)==head);
        for (auto& set:sets) Call(0x76cc20,{P(&set)});
        Call(0x76cc90,{},{db});
        std::memset(database,0,sizeof(database));
        Call(0x76cb10,{},{db});
    }
    void Save(FILE* f,U i) {
        Add({i});
        {
            Writer a(f);
            Bind(P(&a),false);
            if (i%2) a.Write(registry,database);
            else Call(i%4?0x771cf0:0x771550,{db,0,0,0,0,P(&a)});
            if (i%3==0) Extras(P(&a),false);
        }
        Finish({i},false);
    }
    void Load(FILE* f,U i) {
        {
            Reader a(f);
            Bind(P(&a),true);
            if (i%2) a.Read(registry,database);
            else Call(i%4?0x771ce0:0x771540,{db},{P(&a)});
            if (i%3==0) Extras(P(&a),true);
        }
        CheckRestored({i});
        Finish({i},true);
    }
};
} // namespace entityser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitarchive32::RegisterUnit();
    dbarchive32::RegisterCollections();
    for (unsigned f:{0x10782c0,0x10782e0,0x76d240,0x76ea50,0x76d270,0x76d210,0xb661b0}) Call(f);
    int rc=entityser::Run<entityser::Original>(argc>1?std::atoi(argv[1]):512);
    Call(0x10acd40);
    Call(0x10acce0);
    dbarchive32::FinishCollections();
    unitarchive32::FinishUnit();
    return rc;
}
