#include "base_archive.h"
#include "../baseser_fixture.h"

namespace baseser {
using namespace strategy32;
using items::Byte;
struct Deposit { U rect[4],type; };
struct Original {
    U brain=brain32archive::Create();
    U bp[0x7c/4]{0x13551d0};
    ~Original() { Call(0x637f00,{},{brain}); }
    static void Register() {
        condition32::RegisterTasks();
        strategy::Register();
        bases::Register();
    }
    static void Finish() {
        for (U f:{0x409980,0x409ab0,0x632a40}) Require(!Word(Call(f)+0x24));
        bases::Finish();
        strategy::Finish();
        condition32::FinishTasks();
    }
    void Fill(U p,Case d,bool read) {
        if (read) {
            bases::Count(p,"leftover")=19;
            squad32::Text(p+0x4c,"preexisting long name");
            return;
        }
        Word(p+0x34)=d.Brain()?brain:0;
        Word(p+0x48)=d.Blueprint()?P(bp):0;
        for (U j=0;j<3;++j) if (d.Present(j)) {
            U job=Word(p+0x38+4*j)=bases::NewJob(j==0?2:(j==1?1:3));
            Word(job+0x18)=Word(p+0x34);
            Word(job+0x34)=d.Built()+j;
            squad32::Text(job+0x38,d.Name());
        }
        if (d.Present(3)) Word(p+0x44)=resources::Create();
        squad32::Text(p+0x4c,d.Name());
        Byte(p+0x68)=d.Active();
        Byte(p+0x69)=d.Naval();
        Byte(p+0xb0)=d.Need();
        Word(p+0x90)=d.Built();
        Word(p+0x94)=d.Allied();
        Word(p+0x98)=U(d.Engineers());
        Word(p+0x9c)=U(d.Limit());
        for (U n=0;n<2;++n) *reinterpret_cast<float*>(p+0x6c+4*n)=d.Coordinate(n);
        for (U n=0;n<4;++n) *reinterpret_cast<float*>(p+0xa0+4*n)=d.Coordinate(n+2);
        for (const auto& entry:d.Counts(false)) bases::Count(p,entry.first)=entry.second;
        auto& slots=*reinterpret_cast<Vector<SlotData>*>(p+0xb4);
        slots.Resize(queries,d.Slots());
        for (U n=0;n<d.Slots();++n)
            slots.At(queries,query,n)={int(n)-7,int(d.i)-13,d.Points(n,1)};
        auto& points=*reinterpret_cast<Vector<Deposit>*>(p+0x80);
        points.Resize(bases::deposits,d.Resources());
        for (U n=0;n<d.Resources();++n) {
            auto& deposit=points.At(bases::deposits,bases::deposit,n);
            deposit.type=n%3;
            for (U j=0;j<4;++j) deposit.rect[j]=d.Points(n,j);
        }
    }
    void Check(U p,Case d) {
        Require(Word(p+0x34)==(d.Brain()?brain:0u) && Word(p+0x48)==(d.Blueprint()?P(bp):0u));
        Require(items::Text(p+0x4c)==d.Name());
        Require(Byte(p+0x68)==d.Active() && Byte(p+0x69)==d.Naval() && Byte(p+0xb0)==d.Need());
        Require(Word(p+0x90)==d.Built() && Word(p+0x94)==d.Allied());
        Require(Word(p+0x98)==U(d.Engineers()) && Word(p+0x9c)==U(d.Limit()));
        for (U n=0;n<2;++n) Require(*reinterpret_cast<float*>(p+0x6c+4*n)==d.Coordinate(n));
        for (U n=0;n<4;++n) Require(*reinterpret_cast<float*>(p+0xa0+4*n)==d.Coordinate(n+2));
        Require(Word(p+0x7c)==d.Counts(true).size());
        for (const auto& entry:d.Counts(true)) Require(bases::Count(p,entry.first)==entry.second);
        for (U j=0;j<4;++j) {
            U job=Word(p+0x38+4*j);
            Require(bool(job)==d.Present(j));
            if (!job || j==3) continue;
            U kind=j==0?2:(j==1?1:3);
            U ref[]{job,jobs::types[kind]};
            Require(Word(job)==jobs::vtables[kind] && Call(0x926d20+64*j,{},{P(ref)})==job);
            Require(Word(job+0x18)==Word(p+0x34) && Word(job+0x34)==d.Built()+j && items::Text(job+0x38)==d.Name());
        }
        auto& slots=*reinterpret_cast<Vector<SlotData>*>(p+0xb4);
        slots.CheckSize(queries,d.Slots());
        for (U n=0;n<d.Slots();++n) {
            auto& s=slots.At(queries,query,n);
            Require(s.jumps==int(n)-7 && s.step==int(d.i)-13 && s.index==d.Points(n,1));
        }
        auto& points=*reinterpret_cast<Vector<Deposit>*>(p+0x80);
        points.CheckSize(bases::deposits,d.Resources());
        for (U n=0;n<d.Resources();++n) {
            auto& deposit=points.At(bases::deposits,bases::deposit,n);
            Require(deposit.type==n%3);
            for (U j=0;j<4;++j) Require(deposit.rect[j]==d.Points(n,j));
        }
    }
    template<class A> void Transfer(A& a,U& p,Case d,bool read) {
        cmdlist32::Bind(a,read,brain,brain32archive::type);
        cmdlist32::Bind(a,read,P(bp),bases::blueprint);
        U owner[2]{},type=bases::type;
        switch (d.Mode()) {
        case 0:
            if (read) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Require(Word(info) && Word(info+4)==type);
                Word(info+16)=2;
                p=Word(info);
            } else {
                U ref[]{p,type};
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            }
            break;
        case 1:
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{p,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{p,0});
            break;
        case 2: Call(read?0x9200e0:0x9200f0,{},{P(&a),p,1,0}); break;
        case 3: Call(read?0x924ba0:0x924bb0,{p,P(&a)}); break;
        case 4: Call(read?0x9257f0:0x925800,{p,P(&a)}); break;
        default: Call(read?0x925d60:0x926060,{0,P(&a)},{p}); break;
        }
        if (!d.Extra()) return;
        U addr=Word(p+0x48),slot=0;
        if (read) {
            if ((d.i/7)%2) Call(0x926970,{P(owner),P(&a),0,0,0,P(&slot)});
            else Call(0x926ca0,{P(owner),0,0,0,P(&a),P(&slot)});
            Require(slot==addr);
        } else if ((d.i/7)%3==0) Call(0x926ac0,{P(&addr),P(&a)},{P(owner)});
        else if ((d.i/7)%3==1) Call(0x926cb0,{P(&addr),0,0,0,0,P(&a)},{P(owner)});
        else Call(0x927590,{addr,P(&a)},{P(owner)});
        U extra[3]{};
        for (U j=0;j<3;++j) {
            U kind=j==0?2:(j==1?1:3);
            U& job=extra[j];
            if (read) Call(0x926730+112*j,{P(owner),0,0,0,0,P(&a)},{P(&job)});
            else {
                job=bases::NewJob(kind);
                Call(0x926980+j*48,{P(owner),job},{P(&a)});
            }
            Require(job && Word(job)==jobs::vtables[kind]);
        }
        for (U j=0;j<3;++j) items::Delete(jobs::types[j==0?2:(j==1?1:3)],extra[j]);
    }
    void Write(FILE* f,U i) {
        U p=bases::New();
        Fill(p,{i},false);
        {
            Writer a(f);
            Transfer(a,p,{i},false);
        }
        Case{i}.Alter(f);
        bases::Destroy(p);
    }
    void Read(FILE* f,U i) {
        U p=0;
        if (!Case{i}.Owned()) Fill(p=bases::New(),{i},true);
        {
            Reader a(f);
            Transfer(a,p,{i},true);
        }
        Check(p,{i});
        bases::Destroy(p);
    }
};
} // namespace baseser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<baseser::Original>(argc>1?std::atoi(argv[1]):512,"baseser32.tmp");
}