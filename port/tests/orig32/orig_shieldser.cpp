#include "entity_archive.h"
#include "../shieldser_fixture.h"

namespace shieldser {
using namespace bvser32;
struct Panel {
    float rotation[4];
    U mesh,id,tick;
    bool active;
};
static_assert(sizeof(Panel)==32);
struct Original : entityarchive32::World {
    unit32::Entity actors[6];
    U shield=Lookup(0x155d0d4),set=Lookup(0x15501a4),panels=Lookup(0x155f14c);
    static void Setup() {
        entityarchive32::RegisterEntity();
        for (U f:{0x1078a80,0x1078aa0,0x1078ae0,0x1078b00,0x1078b40,0x1078b60,0x1078ba0,
                  0x107c0f0,0x107c110,0x107c150,0x107c170,0x107db10}) Call(f);
        for (U f:{0x8a93c0,0x8a93f0,0x8a93c0,0x8a9420,0x8a9450,0x8a94d0,0x8ab790,0x8a9500,
                  0x8a9580,0x8a95b0,0x8ab7f0,0x8a95e0,0x8a9720,0x8a9750,0x8ab850,0x8a9780}) Call(f);
        Check(Call(0x8ac440)==0x1577dec && Word(0x1577dec)==0x1384260);
        for (U f:{0x1080f40,0x1080f60,0x1080f80,0x1080fc0,0x1080ff0,0x1081030,0x1081120,0xb661b0}) Call(f);
        for (U f:{0x8ab390,0x8ac0f0,0x8ac810,0x8ac820,0x8ac870,0x8ac880}) Call(f);
        U slots[26]{},temporary[26]{};
        Call(0x8ab520,{P(slots)});Call(0x8ab540,{P(slots)});
        Check(!std::memcmp(slots+18,reinterpret_cast<void*>(Lookup(0x155f130)+0x48),24));
        Call(0xb5cb00,{0,P(temporary)});
        Call(0x8ac460,{0,0,0,0,P(temporary)});
        Check(temporary[0]==0x131f4a4 && !temporary[15] && !temporary[11]);
    }
    Original() {
        Word(sim+0xac0)=Call(0x8679b0);
        for (U j=0;j<6;++j) Word(actors[j].Obj()+0x190)=100+j;
        Check(Word(shield+12)==1 && Call(0x8ad0d0)==panels && Call(0x8ad0f0)==panels);
        Check(Word(shield+0x10)==0x8a9480 && Word(shield+0x18)==0x8a9610);
    }
    ~Original() { Call(0x867770,{sim+0xabc}); }
    void BindActors(U a,bool reading) {
        Bind(a,reading);
        for (auto& actor:actors) {
            U ref[]{actor.Obj(),type};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void DropShield(U p,bool heap) {
        Word(p+0x190)=Allocate(0x40000000);
        if (heap) Call(0x8ac180,{},{p});
        else Call(0x8a89e0,{},{p});
        Check(!taskcounts32::Count(0x8ab8e0) && !Word(sim+0xac4) && Word(head)==head);
        for (auto& actor:actors) Check(!Word(actor.Obj()+4));
    }
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    static float& Float(U p) { return *reinterpret_cast<float*>(p); }
    static void Resize(U type,U p,U count) {
        U idx=Call(Slot(type,6),{0,type});
        Call(Slot(idx,2),{0,idx},{p,count});
    }
    static Panel& Get(U p,U j) { return reinterpret_cast<Panel*>(Word(p+0x320))[j]; }
    void Populate(U p,const Data& d) {
        Word(p+0x190)=d.Id(); Word(p+0x1d8)=3;
        Resize(set,p+0x2d8,d.Members());
        for (U j=0;j<d.Members();++j) Word(Word(p+0x2d8)+4*j)=actors[j].Obj();
        if (d.Owner()) Call(0x664000,{p+0x2f8,actors[d.Owner()-1].Obj()});
        Float(p+0x300)=Scalar(d.i);
        Float(p+0x304)=Scalar(d.i+1);
        Word(p+0x308)=d.Tick(); Word(p+0x30c)=d.Shape();
        for (U j=0;j<3;++j) Float(p+0x310+4*j)=Scalar(d.i+2+j);
        spawn32::SetText(p+0x350,d.Texture().c_str());
        Byte(p+0x36c)=d.Active();Byte(p+0x36d)=d.HasPanels();Byte(p+0x36e)=d.Restore();
        Resize(panels,p+0x320,d.Panels());
        for (U j=0;j<d.Panels();++j) {
            Panel& q=Get(p,j);
            for (U k=0;k<4;++k) q.rotation[k]=Scalar(d.i+4*j+k);
            q.mesh=0;q.id=d.Ordinal(j);q.tick=~q.id;q.active=bool(j&1);
        }
    }
    void Verify(U p,const Data& d) {
        Check(Word(p)==0x138416c && Word(p+0x1a4)==sim && Word(p+0x190)==d.Id());
        Check(Word(p+0x2f8)==(d.Owner()?actors[d.Owner()-1].Obj()+4:0));
        Check(Word(p+0x2dc)-Word(p+0x2d8)==4*d.Members());
        Check(Call(0x8ab3e0,{P(&scratch),p+0x2d0})==P(&scratch) && scratch==Word(p+0x2dc));
        for (U j=0;j<6;++j) {
            U pos=0,obj=actors[j].Obj();
            U first=Word(p+0x2d8),end=Word(p+0x2dc);
            Check(Call(0x8ab3f0,{p+0x2d0,0,0,0,0,P(&pos)},{obj})==P(&pos));
            Check(pos==(j<d.Members()?first+4*j:end));
            Check(Call(0x8ac2d0,{0,first},{end,P(&obj),0})==pos);
            if (pos!=end) Check(Call(0x8ace70,{pos})==obj);
        }
        Check(Float(p+0x300)==Scalar(d.i) && Float(p+0x304)==Scalar(d.i+1));
        Check(Word(p+0x308)==d.Tick() && Word(p+0x30c)==d.Shape());
        for (U j=0;j<3;++j) Check(Float(p+0x310+4*j)==Scalar(d.i+2+j));
        Check(spawn32::Text(p+0x350)==d.Texture());
        Check(Byte(p+0x36c)==d.Active() && Byte(p+0x36d)==d.HasPanels());
        Check(Byte(p+0x36e)==(d.Version()>0 && d.Restore()));
        Check(Word(p+0x324)-Word(p+0x320)==32*d.Panels());
        for (U j=0;j<d.Panels();++j) {
            Panel& q=Get(p,j);
            for (U k=0;k<4;++k) Check(q.rotation[k]==Scalar(d.i+4*j+k));
            Check(q.id==d.Ordinal(j) && q.tick==~q.id && q.active==bool(j&1));
        }
    }
    static void Extras(U a,U p,U i,bool reading) {
        U owner[2]{};
        U fields[]{p+0x30c,p+0x320,Word(p+0x320)};
        U load[][3]{{0x8acec0,0x8acf00,0x8ac380},{0x8acff0,0x8ad060,0x8ac510}};
        U save[][3]{{0x8acf40,0x8acf80,0x8ac3c0},{0x8ad020,0x8ad090,0x8ac540}};
        for (U j=0;j<(Data{i}.Panels()?3u:2u);++j) {
            if (i&1) {
                if (reading) Call(load[1][j],{0,0,0,0,a},{fields[j],P(owner)});
                else Call(save[1][j],{},{a,fields[j],P(owner)});
            } else {
                if (reading) Check(Call(load[0][j],{a},{fields[j],P(owner)})==a);
                else Check(Call(save[0][j],{0,0,0,0,0,a},{fields[j],P(owner)})==a);
            }
        }
    }
    U scratch=0;
    void Save(FILE* f,U i) {
        Data d{i};
        alignas(8) U raw[0x370/4]{};
        U p=P(raw);
        Check(Call(0x8a84b0,{},{p,sim})==p);
        Populate(p,d);
        {
            Writer w(f);
            U a=P(&w),owner[2]{},ref[]{p,shield};
            BindActors(a,false);
            U dynamic[2]{};
            Call(0x88a0e0,{},{P(dynamic),p});
            Check(dynamic[0]==p && dynamic[1]==shield);
            if (i%3==1) Call(0xb66e90,{0,0,0,0,0,a},{P(ref),2,P(owner)});
            else {
                U result[2]{};
                Call(0x8a9530,{0,0,0,0,0,a},{p,P(result)});
                Check(result[0]==1);
                Call(0xb67050,{P(ref),0,0,0,0,a});
                Call(i&1?0x8ac610:0x8ac1c0,{U(d.Version()),p,0,0,0,a});
            }
            if (i%3!=1) Extras(a,p,i,false);
        }
        DropShield(p,false);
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
                Check(p && Word(info+4)==shield);
                Word(info+16)=2;
            } else {
                U result[6]{};
                Call(0x8ac1a0,{P(result),0,0,0,a});
                Check(result[0] && result[1]==shield && result[4]==1);
                p=result[0];
                Call(0xb668c0,{0,0,0,0,0,a},{P(result)});
                Call(i&1?0x8ac600:0x8ac1b0,{U(d.Version()),p},{a});
            }
            if (i%3!=1) Extras(a,p,i,true);
            Verify(p,d);
        }
        DropShield(p,true);
    }
};
} // namespace shieldser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    shieldser::Original::Setup();
    int rc=entityser::Run<shieldser::Original>(argc>1?std::atoi(argv[1]):512);
    for (shieldser::U f:{0x10b2e90,0x10b2e60,0x10b2e30}) Call(f);
    scripttask32::Finish();
    return rc;
}
