#include "sti_unit_info.h"

namespace unitinfo {
using namespace unit32;
struct Original : Setup {
    Original() {
        Weapon v{};
        v.Init();
        Check(!v.layer && v.f0==0 && v.f1==10000 && v.f2==0);
        Weapon copy{},dst{};
        Word(P(&v.f0))=0x7f812345;
        Check(Call(0x61bf20,{0,P(&v),P(&copy)},{P(&v+1)})==P(&copy+1));
        Check(Word(P(&copy.f0))==0x7fc12345);
        dst.Init();
        Check(Call(0x61be30,{P(&dst),P(&v)},{P(&v+1)})==P(&dst+1));
        Check(Word(P(&dst.f0))==0x7fc12345);
        Check(Call(0x61be80,{P(&copy),P(&dst)},{P(&copy+1)})==P(&dst+1));
        Call(0x61be60);
        Call(0x61be70);
        dst.Drop();
        copy.Drop();
        v.Drop();
        Ability info{};
        Call(0x61bc70,{P(&info)});
        Check(info.vt==0x1361d10 && !info.task && !info.name.size);
        Fill(info,5);
        Call(0x61bc40,{0,0,0,0,P(&info)});
        Check(!info.name.size && info.name.capacity==15);
        U ref[2]{};
        Check(Call(0x6172c0,{},{P(ref)})==P(ref) && ref[1]==types[1]);
        auto* p=reinterpret_cast<Ability*>(ref[0]);
        Check(!p->task && !p->name.size && !p->enabled);
        Check(p->activation==-1 && p->cooldown==-1 && !p->state);
        Check(Slot(P(p),6)==0x5400e0);
        Call(0x6173d0,{},{ref[0]});
        Call(0x6173d0,{},{0});
    }
    void Copies(U* ref,U i) {
        U out[2]{};
        Check(Call(0x6192b0,{P(ref)})==ref[0]);
        Check(Call(0x617330,{},{P(out),P(ref)})==P(out) && out[1]==types[1]);
        Verify(*reinterpret_cast<Ability*>(out[0]),i);
        Call(0x6173d0,{},{out[0]});
        Ability copy{};
        Check(Call(0x617470,{},{P(out),P(&copy),P(ref)})==P(out));
        Check(out[0]==P(&copy) && out[1]==types[1]);
        Verify(copy,i);
        copy.Drop();
        Check(Call(0x617470,{},{P(out),0,P(ref)})==P(out));
        Check(!out[0] && out[1]==types[1]);
    }
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        Bind(a);
        Weapon w{},assigned{};
        Ability b{};
        Upgrade u{};
        w.Init();
        assigned.Init();
        b.Init();
        for (U i=0;i<n;++i) {
            Fill(w,i);
            Fill(b,i);
            Fill(u,i);
            Weapon copy{};
            Call(0x61c160,{0,0,0,0,0,P(&w)},{P(&copy)});
            Call(0x61bd70,{0,0,0,0,0,P(&assigned)},{P(&copy)});
            copy.Drop();
            Verify(assigned,i);
            U ptr[]{P(&assigned),P(&b),P(&u)};
            for (U j=0;j<3;++j) {
                U p=ptr[j],t=types[j],out=P(&a),ref[2]{};
                Check(Call(0x619090+j*48,{p,0,0,0,P(ref)})==P(ref));
                Check(ref[0]==p && ref[1]==t && Call(0x619120,{P(ref)})==p);
                if (j==1) Copies(ref,i);
                switch (i%6) {
                case 0: a.Write(t,reinterpret_cast<void*>(p)); break;
                case 1: Call(Word(t+20),{},{out,p,1,0}); break;
                case 2: Check(Call(0x619170+128*j,{0,0,0,0,0,out},{p,0})==out); break;
                case 3: Call(0x6195b0+112*j,{},{out,p,0}); break;
                default:
                    if (!j) Call(0x617690,{0,0,0,0,0,out},{p});
                    else if (j==1) Call(i%6==4 ? 0x617890:0x619860,{p},{out});
                    else Call(0x6178c0,{p,0,0,0,out});
                    break;
                }
            }
        }
        assigned.Drop();
        w.Drop();
        b.Drop();
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Bind(a);
        Weapon w{};
        Ability b{};
        Upgrade u{};
        w.Init();
        b.Init();
        for (U i=0;i<n;++i) {
            U ptr[]{P(&w),P(&b),P(&u)};
            for (U j=0;j<3;++j) {
                U p=ptr[j],t=types[j],in=P(&a);
                switch (i%6) {
                case 0: a.Read(t,reinterpret_cast<void*>(p)); break;
                case 1: Call(Word(t+28),{},{in,p,1,0}); break;
                case 2: Check(Call(0x619130+128*j,{in},{p,0})==in); break;
                case 3: Call(0x619580+112*j,{0,0,0,0,in},{p,0}); break;
                default:
                    if (!j) Call(0x617510,{0,0,0,0,0,in},{p});
                    else if (j==1) Call(i%6==4 ? 0x617880:0x619850,{in,p});
                    else Call(0x6178a0,{p,0,0,0,in});
                    break;
                }
            }
            Verify(w,i);
            Verify(b,i);
            Verify(u,i);
        }
        w.Drop();
        b.Drop();
    }
};
} // namespace unitinfo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<unitinfo::Original>(argc>1 ? std::atoi(argv[1]) : 256,"stiunitinfo32.tmp");
}
