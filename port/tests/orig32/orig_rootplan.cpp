#include "root_plan.h"

namespace rootplan {
using namespace rootplan32;

struct Original {
    Context context;
    squad32::Platoon platoon;
    U sim=0x1381b24;

    static void Register() {
        rootplan32::Register();
        bptest::Describe(0x15629ec,4);
        bptest::Describe(0x15607d4,0x40);
        bptest::Describe(0x155abf4,0x44);
        Require(Call(0x901450)==result && Call(0x84bba0)==plan);
        for (U i=0;i<4;++i) {
            U addr[]{0x18e8240,0x18e8254,0x18e82cc,0x18e8344};
            U types[]{result,base,plan,plan};
            Require(Call(0x9011c0+96*i,{0,addr[i]})==types[i]);
        }
        U counter=Call(0x901310)+0x24;
        Require(!Word(counter) && Call(0x901150,{},{0xf01})==0xf01 && Word(counter)==1);
        Call(0x901170);
        Require(!Word(counter));
        U p=Create(0x901570),ref[2]{};
        Require(Word(counter)==1);
        Call(0x901580,{p,0,0,0,P(ref)});
        Require(ref[0]==p && ref[1]==plan && Call(0x84b980,{},{P(ref)})==p);
        Call(0x9019c0,{p+60,0,0,0,P(ref)});
        Require(ref[0]==p+60 && ref[1]==result && Call(0x901e70,{},{P(ref)})==p+60);
        Call(0x901550,{},{p});
        Require(!Word(counter));
    }
    static void Finish() { rootplan32::Finish(); }

    void Transfer(U p,U a,const Sample& d,bool read) {
        U owner[2]{};
        bool alias=d.i&128;
        switch (d.Mode()) {
        case 0:
            if (read) Call(0xb66560,{plan,0,0,0,a},{p,0});
            else Call(0xb66df0,{a,0,0,0,plan},{p,0});
            break;
        case 1:
            if (d.i&256) Call(read?0x9010a0:0x9010b0,{},{a,p,0,0});
            else if (read) Call(alias?0x9015f0:0x9015b0,{p},{a});
            else Call(alias?0x901600:0x9015c0,{a,p});
            break;
        case 2: case 3:
            if (read) {
                U out=0;
                Require(Call(0x84b690,{P(owner),0,0,0,0,a},{P(&out)})==a);
                Require(out && Word(out)==0x13879e0);
                Word(platoon.p+0x100)=out;
            } else Require(Call(0x84b700,{P(owner),p},{a})==a);
            break;
        case 4: case 5:
            if (d.i&256) Call(read?0x900840:0x900850,{},{a,p,0,0});
            else if (read) Call(alias?0x9015d0:0x9014d0,{p},{a});
            else Call(alias?0x9015e0:0x9014e0,{p},{a});
            if (d.Mode()==4) {
                if (read) Call(0x901ab0,{a},{p+64,P(owner)});
                else Call(0x901af0,{0,0,0,0,0,a},{p+64,P(owner)});
            } else if (read) Call(0x901bd0,{0,0,0,0,a},{p+64,P(owner)});
            else Call(0x901c00,{},{a,p+64,P(owner)});
        }
    }
    template<class A> void BindAll(A& a,bool read,Stage& stage) {
        context.BindContext(a,read,stage);
        Bind(a,read,P(&sim),Lookup(0x153feb4));
        Bind(a,read,platoon.p,Lookup(0x154199c));
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        Stage stage;
        U p=Create(),owner[2]{};
        context.Fill(p,stage,platoon.p,P(&sim),d);
        Writer a(file);
        BindAll(a,false,stage);
        if (d.Mode()!=2 && d.Mode()!=3) Bind(a,false,p,plan);
        if (d.Mode()!=3) Transfer(p,P(&a),d,false);
        a.Write(stageType,&stage);
        if (d.Mode()==3) Transfer(p,P(&a),d,false);
        if (i&1) Call(0x901a40,{0,0,0,0,0,P(&a)},{p+60,P(owner)});
        else Call(0x901b60,{},{P(&a),p+60,P(owner)});
        if (i%3==0) Call(0x901a80,{p+40,P(owner)},{P(&a)});
        else if (i%3==1) Call(0x901bb0,{p+40,P(owner),0,0,0,P(&a)});
        else Call(0x901e40,{P(owner),Word(p+40)},{P(&a)});
        stage.Destroy();
        Call(0x901550,{},{p});
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        Stage stage;
        U p=0,owner[2]{};
        Reader a(file);
        BindAll(a,true,stage);
        if (d.Mode()!=2 && d.Mode()!=3) {
            p=Word(platoon.p+0x100)=Create();
            Bind(a,true,p,plan);
        }
        if (d.Mode()!=3) Transfer(p,P(&a),d,true);
        a.Read(stageType,&stage);
        if (d.Mode()==3) Transfer(p,P(&a),d,true);
        p=Word(platoon.p+0x100);
        U copy=0,parent=0;
        if (i&1) Call(0x9019f0,{P(&a)},{P(&copy),P(owner)});
        else Call(0x901b30,{0,0,0,0,P(&a)},{P(&copy),P(owner)});
        if (i%3==0) Call(0x901a30,{P(owner),P(&a),0,0,0,P(&parent)});
        else Call(0x901ba0,{P(owner),0,0,0,P(&a),P(&parent)});
        Require(copy==d.Result() && parent==Word(p+40));
        context.Verify(p,stage,platoon.p,P(&sim),d);
        stage.Destroy();
    }
};
} // namespace rootplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<rootplan::Original>(argc>1 ? std::atoi(argv[1]):512,"rootplan32.tmp");
}
