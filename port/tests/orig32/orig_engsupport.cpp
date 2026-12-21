#include "platoon_order_host.h"
#include "spatial_entities.h"
#include "statvalues.h"
#include "../engsupport_fixture.h"

namespace support {
using namespace platoon32;
struct Original : porder::Original {
    Scenario q;
    spatial32::Space space{16,16};
    U enemy[0x308/4]{0x137c9bc,0,4};
    U base[0xc4/4]{},engineers[0x84/4]{},factories[0x84/4]{},item[0x68/4]{};
    U methods[6]{},spec[0x158/4]{P(methods)},root=0,task=0;
    U guards[N][N]{};
    Category builders{};
    static Original& Get() { return *static_cast<Original*>(current); }
    static U __thiscall Parse(void*,Category* out,const char* name) {
        Check(!std::strcmp(Get().q.Selection(),name));
        Value(0x70);
        out->Init();out->helper=P(&Get().rules);
        for (int j=0;j<N;++j) if (Get().q.Candidate(j)) out->Add(32+j);
        return P(out);
    }
    static U __thiscall Lookup(void* arg,const char* key) {
        if (!std::strcmp(key,"ENGINEER")) { Value(0x71);return P(&Get().builders); }
        return LookupSet(arg,key);
    }
    static U __thiscall AsEngineer(void* obj) { return Get().q.HasSpec()?P(obj):0; }
    stats32::Text& Selection() { return *reinterpret_cast<stats32::Text*>(P(spec)+0x110); }
    explicit Original(Scenario t) : porder::Original(Trial{t.Empty()?13:11}),q(t) {
        Word(sim+0x928)=P(&space);
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        methods[5]=P(reinterpret_cast<void*>(AsEngineer));
        builders.Init();
        auto position=q.Base();
        std::memcpy(base+0xa0/4,&position,12);
        base[0x34/4]=P(brain);base[0x38/4]=P(factories);base[0x3c/4]=P(engineers);
        base[0xac/4]=Bits(q.Radius());
        stats32::Init(Selection(),q.Selection());
        item[0x48/4]=P(spec);item[0x5c/4]=12;platoon.At(0xf8)=P(item);
        for (int j=0;j<N;++j) {
            U u=units[j].Obj();
            if (q.Engineer(j)) builders.Add(32+j);
            if (q.Foreign(j)) Word(u+0x1b0)=P(enemy);
            Word(u+0x738)=q.Allowed()?~0u:0;
            *reinterpret_cast<unsigned char*>(u+0x746)=q.Repairable(j);
            if (q.HasOwner()) Word(u+0x880)=P(base);
            Word(u+0x884)=P(item);
            U count=0;
            for (int k=0;k<N;++k) if (q.Guard(j,k)) guards[j][count++]=units[k].Entity();
            Word(u+0x7b8)=Word(u+0x7c4)=P(guards[j]);
            Word(u+0x7bc)=P(guards[j])+count*4;
            Word(u+0x7c0)=P(guards[j]+N);
            auto p=q.Location(j);
            auto b=q.Bounds(j);
            space.Add(u+8,0x100);
            space.Update(u+8,&p,&b);
            if (j==1 && q.Extra()) Call(0x8421d0,{0,0,0,0,0,1},{platoon.Obj(),u});
            Word(u+0x18c)=(q.Unfinished(j) && j?1:0)+(q.Dead(j)?256:0);
            Word(u+0x1a8)=q.Removed(j)?256:0;
            Word(u+0x31c)=q.State54(j)?1u<<22:0;
        }
    }
    ~Original() {
        for (auto& u:units) space.Remove(u.Entity());
        builders.Reset();
        Check(stats32::Take(Selection())==q.Selection());
    }
    void Begin() {
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
        U temp[0x48/4]{};
        if (q.Assist()) {
            Check(Call(0x8cab90,{},{P(temp),root})==P(temp));
            Value(temp[0x40/4]!=0);
            Call(0x8cabf0,{0,0,P(temp)});
        } else {
            Check(Call(0x8d2730,{0,0,0,0,P(temp)})==P(temp));
            Check(!temp[3] && !temp[0x40/4]);
            Call(0x8d27b0,{0,0,P(temp)});
        }
        Word(root+0x40)=q.Assist()?32:9;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==(q.Assist()?0x13852a4:0x138561c));
    }
    int Step(bool next) {
        U p=Word(task+0x40);
        if (next && q.Kill()) Word(p-4+0x18c)|=256;
        if (next && q.Expire()) {
            U node=Word(p);
            while (node) {
                U link=Word(node+4);
                Word(node)=Word(node+4)=0;
                node=link;
            }
            Word(p)=0;
            p=0;
        }
        Value(p?Word(p-4+0x198):0);
        auto result=Call(q.Assist()?0x8caf70:0x8d2b30,{0,task});
        Value(result);Value(Word(task+0x24));
        Value(item[0x5c/4]);
        for (auto& u:units) Value(Word(u.Obj()+0x884)==P(item));
        return int(result);
    }
    void Close() {
        Call(0x900960,{0,root},{1});
        platoon.At(0x100)=0;
        for (auto& u:units) Check(!Word(u.Obj()+4));
    }
};
} // namespace support

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=support::Cases<support::Original>(argc,argv);
    porder::Finish();
    return result;
}
