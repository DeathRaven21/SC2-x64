#include "bvser.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../meshreset_fixture.h"
#include <cstring>

namespace reset {
inline U& Word(U p) { return *reinterpret_cast<U*>(p); }
struct Model {
    U actor[16]{},mesh[16]{},refs[4]{},lod[4][16]{},streams[4][64]{};
    void Attach(U* head) {
        U link=P(actor+2);
        if (actor[2]) Call(0x9e1580,{link});
        actor[2]=head[0]; actor[3]=P(head);
        head[0]=link;
        Word(actor[2]+4)=link;
    }
    void Load(U i) {
        actor[8]=P(mesh);
        mesh[0x30/4]=P(refs);
        mesh[0x34/4]=P(refs+Levels(i));
        for (U j=0;j<Levels(i);++j) {
            refs[j]=P(lod[j]);
            lod[j][0x34/4]=P(streams[j]);
            streams[j][7]=streams[j][8]=Capacity(i,j);
            streams[j][0x4c/4]=P(actor);
        }
    }
};
struct Original {
    static void Setup() {
        bvser32::Redirect();
        vector32::Cleanup(0x9e5530,{0x9e56fa,0x9e57d8},97);
        vector32::Cleanup(0x9e5d80,{0x9e5ece,0x9e5eda});
        vector32::LengthError(0x9e5850);
        vector32::LengthError(0x9e5fb0);
        U record[10]{};
        Call(0x9d9a10,{0,P(record)});
        Check(record[0]==0x1394bcc && Word(record[0])==0x9d9aa0);
        Check(Call(0x9d9aa0,{0,P(record)},{0})==P(record));
        record[0]=0;
        Call(0x9e2190,{P(record)});
        Check(record[0]==0x1394bcc);
    }
    static void Finish() {
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        for (U f:{0x9e5850u,0x9e5fb0u}) {
            vector32::captured=false;
            Call(f);
            Check(vector32::captured);
        }
    }
    static constexpr U address=0x19349e8;
    U* renderer=reinterpret_cast<U*>(address);
    U* head=renderer+0x80/4;
    Model models[4]{};
    Original() {
        Word(0x193560c)=0;
        Check(Call(0x9e2b20)==address && Call(0x9e2b20)==address);
        Check(renderer[0]==0x1394bc4 && !renderer[3] && renderer[2]);
        Check(head[0]==P(head) && head[1]==P(head));
        for (U i=0;i<Owners();++i) models[i].Attach(head);
        Reload();
    }
    ~Original() {
        if (trial&1) Call(0x10baa30);
        else Check(Call(0x9e1530,{0,address},{0})==address);
        for (U i=0;i<Owners();++i) Call(0x9e1580,{P(models[i].actor+2)});
    }
    void Reload() { for (U i=0;i<Owners();++i) models[i].Load(i); }
    void Fill(U index) {
        U e=address+0x9c+index*16,g=e+0x30;
        for (U i=0;i<Entries(index);++i) {
            U pos=Position(i,index),out=0;
            U record[]{0x1394bcc,i&1,0,103*i,i+3,0,0,71*i,i,0};
            U span[]{3*i,3*i+2};
            U item=Alias(i)?Word(e+4)+40*(i/2):P(record);
            U range=Alias(i)?Word(g+4)+8*(i/2):P(span);
            if (pos==i && (trial&1)) {
                Call(0x9e3ef0,{e,item});
                Call(0x9e4390,{0,0,range,0,0,g});
            } else {
                Check(Call(0x9e4950,{0,0,0,0,0,e},{P(&out),Word(e+4)+40*pos,item})==P(&out));
                Check(out==Word(e+4)+40*pos);
                Call(0x9e5d80,{0,g},{Word(g+4)+8*pos,range});
            }
            ++renderer[0x90/4+index];
        }
        U first=Word(e+4)+40*(Entries(index)/4),last=Word(e+4)+40*(Entries(index)/2),out=0;
        Check(Call(0x9e49c0,{0,0,0,0,0,e},{P(&out),first,last})==P(&out) && out==first);
        U cursor=0,end=0;
        Call(0x9e3eb0,{P(&cursor),e});
        Call(0x9e3ec0,{P(&end),e});
        Check(cursor==Word(e+4) && end==Word(e+8) && !Call(0x9e3ed0,{e}));
        while (Call(0x9e4440,{P(&cursor),0,P(&end)})) {
            U p=Call(0x9e4420,{P(&cursor)});
            Check(Word(p)==0x1394bcc);
            Entry(Word(p+32),Word(p+12),Word(p+16),Word(p+28),Word(p+4)&255);
            Call(0x9e4430,{P(&cursor)});
            Check(cursor==p+40);
        }
        Call(0x9e4360,{P(&cursor),g});
        Call(0x9e4370,{P(&end),g});
        Check(cursor==Word(g+4) && end==Word(g+8) && !Call(0x9e4380,{0,g}));
        for (U p=cursor;p!=end;p+=8) Span(Word(p),Word(p+4));
        if (index==2 && trial%5==3) {
            Call(0x9e3f70,{e});
            Call(0x9e43f0,{0,0,0,0,g});
            Check(Call(0x9e3ed0,{e}) && Call(0x9e4380,{0,g}));
        }
    }
    void Snapshot() {
        std::printf(" %d",head[1]==P(head));
        for (U i=0;i<Owners();++i)
            for (U j=0;j<Levels(i);++j) {
                auto p=models[i].lod[j][0x34/4];
                std::printf(" %d:%u",bool(p),p?Word(p+32):0);
            }
        for (U i=0;i<3;++i) {
            U e=address+0x9c+i*16,g=e+0x30;
            Pass(renderer[0x90/4+i],(Word(e+8)-Word(e+4))/40,(Word(e+12)-Word(e+4))/40,
                 (Word(g+8)-Word(g+4))/8,(Word(g+12)-Word(g+4))/8);
        }
    }
    void ResetOne() {
        Call(0x9e13e0,{P(models[0].actor)});
        if (Owners()>1) Call(0x9e13d0,{P(models[1].actor)});
    }
    void Reattach() { models[trial%Owners()].Attach(head); }
    void Reset(U mode) {
        Call(mode==1?0x9e28d0:mode==2?0x9e2a60:0x9e2980,{},{address});
    }
};
} // namespace reset

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return reset::Run<reset::Original>(argc,argv);
}
