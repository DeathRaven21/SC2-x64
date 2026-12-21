#include "entity_archive.h"
#include "../projser_fixture.h"

namespace projser {
using namespace bvser32;
struct Original : entityarchive32::World {
    unit32::Entity actors[2];
    U bp[0x280/4]{0x13544b8};
    U shot=Lookup(0x1550d24),receiver=Lookup(0x1545e8c),task=0;
    static void Setup() {
        entityarchive32::RegisterEntity();
        for (U f:{0x78dbe0,0x7896f0,0x78e0e0,0x789720,0x78dc40,0x7898d0}) Call(f);
        for (U f:{0x1068810,0x1068a10,0x1069070,0x1069090,0x10690b0,0x10690d0,0x10690f0,0x1069120,
                  0x1067ab0,0x1067ad0,0x106fe10,0x106fe30,0x106fe70,0x106fe90,0x107c620,
                  0x106f9d0,0x106f9f0,0x106fa30,0x106fa50,0x106fa90,0x106fd20,0x106fd40,
                  0x106fab0,0x106fad0,0x106fb90,0x106fbb0,0x1077db0,0x1077f20,0x1077f40,
                  0x1079560,0x1079580,0x10796f0,0x1079710,0x10795c0,0x10795e0}) Call(f);
        for (U f:{0x78d770,0x78d7f0,0x78de90,0x78d820,0x78d8a0,0x78d8d0,0x78def0,0x78d900,
                  0x78da40,0x78da70,0x78df50,0x78daa0}) Call(f);
        for (U f:{0x1079620,0x1079640,0x1079670,0x10796b0,0xb661b0}) Call(f);
        Check(Call(0x78dbc0)==Lookup(0x1550d24) && Call(0x78e1d0)==Lookup(0x1550ccc));
        Check(Call(0x78e1f0)==Lookup(0x1550cf8) && Call(0x78fe00)==Lookup(0x1550d48));
        U temporary[26]{};
        for (U fn:{0x78e8f0,0x78e930}) {
            Call(0xb5cb00,{0,P(temporary)});
            Call(fn,{0,0,0,0,P(temporary)});
            Check(temporary[0]==0x131f4a4 && !temporary[15] && !temporary[11]);
        }
    }
    Original() {
        Check(!taskcounts32::Count(0x78dfd0));
        U counter=0;
        Check(Call(0x78db80,{},{P(&counter)})==P(&counter) && taskcounts32::Count(0x78dfd0)==1);
        Call(0x78dba0);
        Check(!taskcounts32::Count(0x78dfd0));
        for (U j=0;j<2;++j) Word(actors[j].Obj()+0x190)=100+j;
        Check(Word(shot+12)==1 && Word(shot+0x10)==0x78d7a0 && Word(shot+0x18)==0x78d930);
        U result[2]{};
        Call(Word(receiver+0x48),{},{P(result)});
        task=result[0];
        Check(task && result[1]==receiver && Call(0x78ef00,{},{P(result)})==task+0x18);
    }
    ~Original() { Call(Word(receiver+0x50),{},{task}); }
    void BindActors(U a,bool reading) {
        Bind(a,reading);
        U refs[][2]{{actors[0].Obj(),type},{actors[1].Obj(),type},{task,receiver},{P(bp),Lookup(0x15377c0)}};
        for (auto& ref:refs) {
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void DropShot(U p,bool heap) {
        Word(p+0x190)=Allocate(0x10000000);
        if (heap) Call(0x78e7d0,{},{p});
        else Call(0x789dc0,{},{p});
        Check(!taskcounts32::Count(0x78dfd0) && !Word(task+28) && Word(head)==head);
        for (auto& actor:actors) Check(!Word(actor.Obj()+4));
    }
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    static float& Float(U p) { return *reinterpret_cast<float*>(p); }
    static constexpr U links[]={0x360,0x368,0x3b8};
    void Populate(U p,const Data& d) {
        Word(p+0x190)=d.Id(); Word(p+0x1d8)=1;
        if (d.i%5) Word(p+0x390)=Word(p+0x194)=P(bp);
        if (d.Listen()) Call(0x69a2c0,{p+0x2c8,task+0x18});
        for (U k=0;k<32;++k) Float(p+0x2d0+4*k)=Scalar(d.i+k);
        for (U k=0;k<4;++k) Word(p+0x350+4*k)=d.Integer(k);
        for (U k=0;k<3;++k) if (U n=d.Link(k)) Call(0x664000,{p+links[k],actors[n-1].Obj()});
        spawn32::SetText(p+0x370,d.DamageType().c_str()); Word(p+0x38c)=d.Impact();
        for (U k=0;k<4;++k) Float(p+0x394+4*k)=Scalar(d.i+k+32);
        for (U k=0;k<13;++k) Byte(p+0x3a4+k)=d.Flag(k);
        Word(p+0x3b4)=d.TargetType();
        for (U k=0;k<3;++k) Float(p+0x3c0+4*k)=Scalar(d.i+k+36);
        Word(p+0x3cc)=d.Integer(4);Byte(p+0x3d0)=d.Flag(13);
    }
    void Verify(U p,const Data& d) {
        Check(Word(p)==0x13747f4 && Word(p+0x1a4)==sim && Word(p+0x190)==d.Id());
        Check(Word(p+0x390)==(d.i%5?P(bp):0) && Word(p+0x194)==Word(p+0x390));
        Check(Word(p+0x2c8)==(d.Listen()?task+28:0) && Word(task+28)==(d.Listen()?p+0x2c8:0));
        for (U k=0;k<32;++k) Check(Float(p+0x2d0+4*k)==Scalar(d.i+k));
        for (U k=0;k<4;++k) Check(Word(p+0x350+4*k)==d.Integer(k));
        for (U k=0;k<3;++k) Check(Word(p+links[k])==(d.Link(k)?actors[d.Link(k)-1].Obj()+4:0));
        Check(spawn32::Text(p+0x370)==d.DamageType() && Word(p+0x38c)==d.Impact());
        for (U k=0;k<4;++k) Check(Float(p+0x394+4*k)==Scalar(d.i+k+32));
        for (U k=0;k<13;++k) Check(Byte(p+0x3a4+k)==(d.Flag(k) && (k!=1 || d.Version()>0)));
        Check(Word(p+0x3b4)==d.TargetType());
        for (U k=0;k<3;++k) Check(Float(p+0x3c0+4*k)==Scalar(d.i+k+36));
        Check(Word(p+0x3cc)==d.Integer(4) && Byte(p+0x3d0)==d.Flag(13));
    }
    void Notify(U p,const Data& d) {
        // Only the retry tick setter virtual and miss counter are touched
        // on a direct or intercepted hit. Redirect them to local sentinels.
        U attacker[0xb0/4]{0x1367f84},weapon[0xa0/4]{},blueprint[0x13c/4]{};
        Word(task+0x28)=P(weapon);Word(task+0x2c)=P(attacker);
        Word(P(weapon)+0x48)=P(blueprint);Byte(P(blueprint)+0x13b)=1;
        Word(P(weapon)+0x9c)=7;Word(P(attacker)+0x50)=11;
        Call(0x78db30,{p+0x2c8},{d.i&1?0u:2u});
        Check(Word(P(weapon)+0x9c)==(d.Listen()?0u:7u));
        Check(Word(P(attacker)+0x50)==(d.Listen()?0u:11u));
        Word(task+0x28)=Word(task+0x2c)=0;
        U head=Word(task+28),first[2]{},second[2]{};
        for (U link:{P(first),P(second)}) {
            Call(0x78db50,{link});
            Call(0x69a2c0,{link,task+0x18});
        }
        Call(0x78db10,{0,P(first)});
        Check(Word(task+28)==P(second) && second[1]==head);
        Call(0x78db60,{0,P(second)});
        Check(Word(task+28)==head);
    }
    static void Extras(U a,U p,U i,bool reading) {
        U owner[2]{};
        U recipient=Word(p+0x2c8);
        if (recipient) recipient-=4;
        if (reading) {
            U result=0;
            Call(0x78e850,{P(owner),0,0,0,a,P(&result)});
            Check(result==recipient);
        } else Check(Call(0x78e8c0,{P(owner),recipient},{a})==a);
        U fields[]{p+0x2c8,p+0x390,p+0x38c};
        U load[][3]{{0x78fb30,0x78fb70,0x78fbb0},{0x78fcb0,0x78fd20,0x78fd90}};
        U save[][3]{{0x78fbf0,0x78fc30,0x78fc70},{0x78fce0,0x78fd50,0x78fdc0}};
        for (U j=0;j<3;++j) {
            if (i&1) {
                if (reading) Call(load[1][j],{0,0,0,0,a},{fields[j],P(owner)});
                else Call(save[1][j],{},{a,fields[j],P(owner)});
            } else {
                if (reading) Check(Call(load[0][j],{a},{fields[j],P(owner)})==a);
                else Check(Call(save[0][j],{0,0,0,0,0,a},{fields[j],P(owner)})==a);
            }
        }
    }
    void Save(FILE* f,U i) {
        Data d{i};
        alignas(8) U raw[0x3d8/4]{};
        U p=P(raw);
        Check(Call(0x789b10,{},{p,sim})==p);
        Populate(p,d);
        {
            Writer w(f);
            U a=P(&w),owner[2]{},ref[]{p,shot};
            BindActors(a,false);
            U dynamic[2]{};
            if (i&1) Call(0x78e800,{p,0,0,0,P(dynamic)});
            else Call(0x78ed30,{},{P(dynamic),p});
            Check(dynamic[0]==p && dynamic[1]==shot);
            if (i%3==1) Call(0xb66e90,{0,0,0,0,0,a},{P(ref),2,P(owner)});
            else {
                U result[2]{};
                Call(0x78d850,{0,0,0,0,0,a},{p,P(result)});
                Check(result[0]==1);
                Call(0xb67050,{P(ref),0,0,0,0,a});
                Call(i&1?0x78eef0:0x78e840,{U(d.Version()),p,0,0,0,a});
            }
            if (i%3!=1) Extras(a,p,i,false);
        }
        DropShot(p,false);
    }
    void Load(FILE* f,U i) {
        Data d{i};
        U p=0;
        {
            Reader r(f);
            U a=P(&r),owner[2]{};
            BindActors(a,true);
            if (i%3==1) {
                U info=Call(0xb66610,{},{a,P(owner)});
                p=Word(info);
                Check(p && Word(info+4)==shot);
                Word(info+16)=2;
            } else {
                U result[6]{};
                Call(0x78e7f0,{P(result),0,0,0,a});
                Check(result[0] && result[1]==shot && result[4]==1);
                p=result[0];
                Call(0xb668c0,{0,0,0,0,0,a},{P(result)});
                Call(i&1?0x78eee0:0x78e830,{U(d.Version()),p},{a});
            }
            if (i%3!=1) Extras(a,p,i,true);
            Verify(p,d);
            Notify(p,d);
        }
        DropShot(p,true);
    }
};
} // namespace projser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    projser::Original::Setup();
    int rc=entityser::Run<projser::Original>(argc>1?std::atoi(argv[1]):512);
    for (projser::U f:{0x10ada20,0x10ad9f0,0x10ad9c0}) Call(f);
    scripttask32::Finish();
    return rc;
}
