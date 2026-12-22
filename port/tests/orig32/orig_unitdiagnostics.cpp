#include "anipose.h"
#include "debug_draw.h"
#include "../unitdiagnostics_fixture.h"

namespace diagnostics {
using pose32::Word;
struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x106af80);
        Call(0x106af60);
        Call(0x1098220);
        Call(0x1097ec0);
    }
    static void Render(const Sample& s,scm32::Resource& source) {
        pose32::Pose first(source,s.scale);
        Call(0x5ee810,{P(s.root)},{first.p});
        pose32::Pose last(first),pose(first),empty;
        U manager[80]{},model[128]{},mesh[16]{},lod[16]{},level=P(lod),batch[64]{};
        U entries[30]{};
        U groups[]={P(entries),P(entries+10),P(entries+10),P(entries+30)};
        for (U i=0;i<Count();++i) {
            entries[10*i+2]=level;
            entries[10*i+9]=P(model);
        }
        manager[0xa0/4]=P(entries);
        manager[0xa4/4]=P(entries+10*Count());
        manager[0xd0/4]=P(groups);
        manager[0xd4/4]=P(groups+(Count()>1?4:2));
        lod[0x24/4]=source.mesh;
        lod[0x28/4]=P(source.handle.control);
        lod[0x34/4]=P(batch);
        batch[0xc/4]=(Word(source.mesh+0xa4)-Word(source.mesh+0xa0))/4;
        batch[0x44/4]=source.mesh;
        mesh[0x30/4]=P(&level);
        mesh[0x34/4]=P(&level)+4;
        model[0x20/4]=P(mesh);
        model[0xc4/4]=~0u;
        model[0xc8/4]=0x100|(U(Animated())<<24);
        model[0xcc/4]=Frozen();
        model[0xd0/4]=first.p;
        model[0xd8/4]=last.p;
        model[0xe0/4]=Animated()?pose.p:(trial%2?empty.p:0);
        std::memcpy(model+0x38/4,s.scale3,12);
        std::memcpy(model+0x64/4,s.root,28);
        std::memcpy(model+0x80/4,s.root,28);
        Word(0x18ca55c)=Bits(s.fraction);
        Word(0x18ca560)=s.tick;
        Word(0x15268d0)=Names();
        Call(0x9e0e30,{0,0,0,0,0,P(model)});
        debugdraw::Queue q{};
        auto draw=[&](U callback) {
            Call(callback,{P(manager)},{P(&q)});
            Lines(q.lines.begin,unsigned(q.lines.end-q.lines.begin));
            for (auto* label=q.labels.begin;label!=q.labels.end;++label)
                Label(&label->origin,label->text.c_str(),label->height,label->color);
            Call(0x457e00,{0,0,0,0,P(&q)});
        };
        draw(0x9e23b0);
        draw(0x9e2220);
        draw(0x9e22b0);
        draw(0x9e2330);
        U controls[4][28]{},interps[4][7]{},users[4][6]{};
        struct Anim { stats32::Text name; U unused[4]; U data; };
        static_assert(offsetof(Anim,data)==0x2c);
        Anim animations[4]{};
        U counts[2]{},info[4][4]{};
        for (U i=0;i<4 && Animated();++i) {
            scatest::Generate(i+trial);
            info[i][3]=scatest::Word(scatest::file.data()+12);
            stats32::Init(animations[i].name,Name(i));
            animations[i].data=P(info[i]);
            auto* c=controls[i];
            c[0]=Bits(Weight(i));
            c[0x1c/4]=P(&animations[i]);
            c[0x2c/4]=Bits(Time(i));
            c[0x64/4]=U(Id(i));
            if (i<trial%5) interps[counts[0]++][4]=P(c);
            if (i>=trial%3) users[counts[1]++][3]=P(c);
        }
        U saved[8]{};
        std::memcpy(saved,pose.data+0x60/4,32);
        Word(pose.p+0x64)=P(interps);
        Word(pose.p+0x68)=P(interps+counts[0]);
        Word(pose.p+0x74)=P(users);
        Word(pose.p+0x78)=P(users+counts[1]);
        draw(0x9e24a0);
        draw(0x9e2330);
        std::memcpy(pose.data+0x60/4,saved,32);
        for (U i=0;i<4 && Animated();++i) stats32::Take(animations[i].name);
        Call(0x880620,{0,0,0,0,P(&q.labels)});
        Call(0x8805e0,{0,0,0,0,P(&q.lines)});
    }
    static void Test(const Sample& s) {
        scm32::Resource source;
        Check(source.Load("actor.scm"));
        Render(s,source);
        source.Drop();
    }
};
} // namespace diagnostics

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return meshmotion::Run<diagnostics::Original>(argc,argv);
}
