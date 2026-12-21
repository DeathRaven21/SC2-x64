#include "platoon_order_host.h"
#include "catalog_tree.h"
#include "ai_marker.h"
#include "spatial_entities.h"
#include "../engreclaim_fixture.h"

namespace ore {
using namespace platoon32;
struct Original : porder::Original {
    Scenario q;
    spatial32::Space space{256,256};
    marker32::Utility markers{sim};
    rulecatalog::Tree names;
    unitmap32::DB<N+K> index;
    U root=0,task=0;
    std::uint16_t field[257*257]{};
    U strategy[0xfc/4]{},base[0xc4/4]{},engineers[0x84/4]{},factories[0x84/4]{},item[0x68/4]{};
    unsigned char cells[16*16]{};
    U layer[4]{16|(16u<<16),0,0,P(cells)},ptr=P(layer),table[2]{P(&ptr),P(&ptr)};
    U paths[5]{0,P(table),P(table+2),P(table),P(table+2)},manager=P(paths),navVT[25]{},nav=P(navVT);
    Platoon pool;
    alignas(8) U objects[K][0x2f0/4]{};
    static U __thiscall Lookup(void* arg,const char* name) {
        if (!std::strcmp(name,"RECLAIMABLE")) return P(&current->capture);
        return LookupSet(arg,name);
    }
    static U __thiscall Parse(void*,Category* out,const char* key) {
        Check(!std::strcmp(key,"STRUCTURE -FACTORY"));
        out->Init();
        out->helper=P(&current->rules);
        return P(out);
    }
    static Point* __thiscall Goal(void*,Point* out) { Value(0xcd);*out={12,13,14};return out; }
    static void __thiscall Stop(void*,int flag) { Check(!flag);Value(0xab); }
    explicit Original(Scenario s) : porder::Original(Trial{s.Empty()?13:11}),q(s) {
        Word(sim+0x928)=P(&space);
        heights[0]=P(field);
        heights[1]=heights[2]=257;
        map[4]=map[5]=256;
        map[0x1534/4]=0;
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        if (s.Kind()!=22) capture.Add(32);
        Word(sim+0x8f4)=markers.obj;
        Word(sim+0x92c)=P(&manager);
        if (q.Rally()) {
            auto p=s.Marker();
            markers.Put(3,p.x,p.y,p.z,"rally");
        }
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        Check(Call(0x91d580,{},{P(base)})==P(base));
        auto position=s.Base();
        std::memcpy(base+0xa0/4,&position,12);
        base[0x34/4]=P(brain);base[0x38/4]=P(factories);base[0x3c/4]=P(engineers);
        base[0x68/4]=1;base[0xac/4]=Bits(40.f);
        base[0x9c/4]=0;
        platoon32::Assign(P(base)+0x4c,"INITIAL");
        strategy[0x4c/4]=P(brain);
        names.Add("INITIAL",base);
        names.Finish(P(strategy)+0x54);
        brain[0xd4/4]=P(strategy);
        pool.Init(world,"ArmyPool","AI","pattern");
        pool.At(0x34)=sim;
        navVT[8]=P(reinterpret_cast<void*>(Stop));
        navVT[12]=P(reinterpret_cast<void*>(Goal));
        for (int j=0;j<N;++j) {
            index.nodes[j].key=1+j;
            index.nodes[j].value=units[j].Entity();
            platoon32::Assign(types[j].Obj()+8,"actor");
        }
        std::memcpy(world.db,&index,12);
        for (int j=0;j<K;++j) {
            auto* p=objects[j];
            unit32::SetupEntity(P(p));
            if (j!=1) p[0]=0x137bf74;
            index.nodes[N+j].key=p[0x190/4]=100+j;
            index.nodes[N+j].value=P(p);
            p[0x194/4]=types[0].Obj();
            p[0x1a4/4]=sim;
            p[0x2cc/4]=Bits(s.Mass(j));
            auto v=s.Spot(j);
            auto box=s.Bounds(j);
            space.Add(P(p),s.Mask(j));
            space.Update(P(p),&v,&box);
        }
        item[0x5c/4]=8;
        for (int j=0;j<2;++j) {
            U u=units[j].Obj();
            auto v=s.Origin();
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&v,12);
            Word(u+0x35c)=s.Air()?5:1;
            *reinterpret_cast<unsigned char*>(u+0x9af)=s.Connected();
            Word(u+0x738)=s.Capable()?~0u:0;
            Word(u+0x858)=P(&nav);
            if (s.Owner()) {
                Call(0x91de10,{},{P(base),u});
                Word(u+0x884)=P(item);
            }
            Word(u+0x18c)=s.Dead(j)?256:0;
            if (j && s.Extra()) Call(0x8421d0,{0,0,0,0,0,1},{platoon.Obj(),u});
        }
    }
    ~Original() {
        base[0x38/4]=base[0x3c/4]=0;
        Call(0x91d620,{},{P(base)});
        for (auto& unit:units) Word(unit.Obj()+0x858)=0;
        for (auto& p:objects) space.Remove(P(p));
    }
    void Sort() {
        U a[K]{};
        U n=q.SortCount();
        for (U j=0;j<n;++j) a[j]=P(objects[j]);
        auto origin=q.Origin();
        U v=0;
        Call(0x8cf890,{P(&v),P(&origin)});
        Check(v==P(&origin));
        Value(Call(0x8cf8a0,{0,a[n-1],a[0]},{P(&v)}));
        U heap[K]{};
        std::memcpy(heap,a,n*4);
        Call(0x8d2210,{P(heap+n),0,0,0,0,P(heap)},{v});
        for (U j=0;j<n;++j) Value(Word(heap[j]+0x190));
        switch (q.i%3) {
        case 0: Call(0x8d2600,{P(heap),0,P(heap+n)},{v});break;
        case 1: Call(0x8d26e0,{P(heap),P(heap+n)},{v});break;
        case 2: Call(0x8d2710,{P(heap),P(heap+n-1),0,0,P(heap+n-1)},{heap[n-1],v});break;
        }
        for (U j=0;j<n;++j) Value(Word(heap[j]+0x190));
        Call(0x8d2250,{P(heap+n-1),0,0,0,0,P(heap)},{v});
        for (U j=0;j<n;++j) Value(Word(heap[j]+0x190));
        Call(0x8d0e50,{},{P(a),P(a+n),q.Budget(),v});
        for (U j=0;j<n;++j) Value(Word(a[j]+0x190));
    }
    void Begin() {
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
        if (q.Patrol()) {
            U temp[0x58/4]{};
            Check(Call(0x8cf4b0,{},{P(temp),root})==P(temp));
            Value(temp[0x40/4]!=0);
            Call(0x8cf510,{0,0,P(temp)});
        }
        Word(root+0x40)=q.Patrol()?8:31;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==(q.Patrol()?0x138555c:0x13855a8));
    }
    int Phase() const { return int(Word(task+0x24)); }
    int Step(int step) {
        U u=Word(task+0x40);
        if (u) {
            u-=4;
            if (q.Moves(step)) *reinterpret_cast<float*>(u+0xb0)+=.25f;
            if (q.State(step)) Word(u+0x318)|=1u<<29;
            if (q.Killed(step)) Word(u+0x18c)=256;
        }
        auto result=Call(q.Patrol()?0x8cf910:0x8d0270,{0,task});
        Value(result);Value(Phase());Value(u?Word(u+0x198):0);
        Value(item[0x5c/4]);
        auto target=Word(task+0x48);
        Value(q.Patrol()?Word(task+0x54):target?Word(target-4+0x190):0);
        if (Phase()==1) {
            auto p=task+(q.Patrol()?0x48:0x50);
            Value(Word(p));Value(Word(p+4));Value(Word(p+8));
        }
        return int(result);
    }
    void LoseTarget() {
        U p=Word(task+0x48);
        Check(p!=0);
        if (q.Expire()) {
            U link=Word(p);
            while (link) {
                U next=Word(link+4);
                Word(link)=Word(link+4)=0;
                link=next;
            }
            Word(p)=0;
        } else *reinterpret_cast<unsigned char*>(p-4+0x1a1)=1;
    }
    void Close() {
        Call(0x900960,{0,root},{1});
        platoon.At(0x100)=0;
        for (auto& member:units) {
            U u=member.Obj();
            Value(Word(u+0x880)==P(base));Value(Word(u+0x884)!=0);
            Value(Call(0x841720,{platoon.Obj()},{u})&255);
            Value(Call(0x841720,{pool.Obj()},{u})&255);
            Check(!Word(u+4));
        }
    }
};
} // namespace ore

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    Call(0x1083d40);
    int result=ore::Cases<ore::Original>(argc,argv);
    porder::Finish();
    return result;
}
