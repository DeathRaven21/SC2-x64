#include "unit_runtime.h"
#include "script_task.h"
#include "spatial_entities.h"
#include "../reconsync_fixture.h"

namespace reconsync {
using bvser32::Word;
inline unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
struct DB {
    struct Node { Node *left,*parent,*right; U key=0,value=0; unsigned char color=1,nil=0; };
    U unused=0;
    Node* head=&sentinel;
    U count=n;
    Node sentinel{},nodes[n]{};
    DB() {
        sentinel.nil=1;
        sentinel.parent=sentinel.left=nodes;
        sentinel.right=nodes+n-1;
        for (U i=0;i<n;++i) {
            auto& x=nodes[i];
            x.left=&sentinel; x.right=i+1<n ? &x+1:&sentinel; x.parent=i?&x-1:&sentinel;
            x.key=ids[i];
        }
    }
};
struct Records {
    U orn[4][13]{},uv[4][7]{},anim[4][6]{};
    void Init(U e) {
        for (auto addr:{e+0xf8,e+0x108,e+0x138}) {
            bool fast=addr==e+0x108;
            U start=fast?addr:addr+4;
            U stride=fast?28:addr==e+0xf8?52:24;
            Word(start)=Word(start+4)=fast?P(uv):addr==e+0xf8?P(orn):P(anim);
            Word(start+8)=Word(start)+stride*4;
            if (fast) Word(start+12)=Word(start);
        }
    }
};
struct Original {
    script32::State vm;
    DB db;
    U raw[0xB00/4]{},sim=P(raw),head=sim+0xae8;
    unit32::Unit u;
    U blip[n][0x780/4]{};
    Records records[n+1];
    U token[3]{0,1,1};
    Original() {
        Check(!vm.Run(setup));
        Word(sim+0x9cc)=P(&db);
        Word(head)=Word(head+4)=head;
        records[n].Init(u.Entity());
        for (U i=0;i<n;++i) {
            auto b=db.nodes[i].value=P(blip[i]);
            Call(0x4fb060,{},{b});
            unit32::SetupEntity(b);
            Word(b)=0x136715c;
            Byte(b+0x37a)=1; // default from 0x68ce80, separate from the attached bit
            if (i>0 && i<4) scripttask32::Attach(vm,b,i==2?"current":i==1?"other1":"other3");
            Word(b+0x190)=ids[i];Word(b+0x1a4)=sim;
            Word(b+0x98)=Word(b+0xd0)=Word(b+0x1ac)=Word(b+0x1cc)=floats::Bits(1);
            float offset[]{float(i),float(2*i),-float(i)};
            std::memcpy(&Word(b+0x2d8),offset,12);
            records[i].Init(b);
        }
    }
    ~Original() { for (auto& b:blip) Call(0x4fb400,{},{P(b)}); }
    void Step(const Data& v) {
        auto e=u.Entity();
        std::memcpy(&Word(e+0x98),v.now,28);
        std::memcpy(&Word(e+0x1ac),v.pending,28);
        Word(e+0xd0)=floats::Bits(v.scale); Word(e+0x1cc)=floats::Bits(v.next);
        Word(e+0x14c)=v.layer;Word(e+0x88)=v.flags;Word(e+0x180)=~v.flags;
        Byte(e+0x184)=v.flags&1;
        Byte(e+0x1a1)=bool(v.flags&2);Word(e+0x1ec)=v.flags&4 ? u.Obj()+4:0;
        Word(u.Obj()+0x758)=v.flags&8;
        for (U i=0;i<3;++i) Byte(u.Obj()+0x690+0xb4+i)=(v.flags>>(4+i))&1;
        if (Word(e+0x154)) --token[1];
        Word(e+0x150)=Word(e+0x154)=(v.flags&128)?P(token):0;
        if (Word(e+0x154)) ++token[1];
        auto& a=records[n];
        Word(e+0x100)=P(a.orn)+52*v.count;
        Word(e+0x10c)=P(a.uv)+28*v.count;
        Word(e+0x140)=P(a.anim)+24*v.count;
        for (U j=0;j<v.count;++j) {
            a.orn[j][8]=v.flags+j;
            a.anim[j][2]=v.flags-j;
            a.uv[j][6]=v.flags^j;
        }
        for (U i=0;i<n;++i) Word(P(blip[i])+0x2cc)=v.flags>>(8+i)&1 ? 0:u.Obj()+4;
        Call(0x680950,{sim});
        for (U i=0;i<n;++i) {
            U b=P(blip[i]);
            for (U offset:{0x98,0x1ac}) {
                U pose[7];std::memcpy(pose,&Word(b+offset),28);
                floats::Print(pose);floats::Print(Word(b+(offset==0x98?0xd0:0x1cc)));
            }
            WordOut(Word(b+0x14c));WordOut(Word(b+0x88));WordOut(Word(b+0x180));
            WordOut(Byte(b+0x184));WordOut(Byte(b+0x372));WordOut(Byte(b+0x37a));
            for (U j=0;j<3;++j) WordOut(Byte(b+0x754+j));
            WordOut(bool(Word(b+0x150)));
            U cnt=(Word(b+0x100)-Word(b+0xfc))/52;
            Check((Word(b+0x10c)-Word(b+0x108))==28*cnt && (Word(b+0x140)-Word(b+0x13c))==24*cnt);
            WordOut(cnt);
            for (U j=0;j<cnt;++j) WordOut(records[i].orn[j][8]);
            for (U j=0;j<cnt;++j) WordOut(records[i].uv[j][6]);
            for (U j=0;j<cnt;++j) WordOut(records[i].anim[j][2]);
        }
        WordOut(token[1]);
        while (Word(head+4)!=head) {
            U p=Word(head+4);
            WordOut(Word(p-0x60+0x190));
            Word(head+4)=Word(p+4); Word(Word(p+4))=head;
            Word(p)=Word(p+4)=p;
        }
    }
    void Results() {
        auto L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
    }
};
} // namespace reconsync
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    spatial32::Prepare();
    for (unsigned f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0}) Call(f);
    int result=reconsync::Run<reconsync::Original>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    return result;
}
