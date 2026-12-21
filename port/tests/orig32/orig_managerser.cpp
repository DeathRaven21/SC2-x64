#include "manager_archive.h"
#include "../managerser_fixture.h"

namespace managerser {
using namespace strategy32;
using items::Byte;
struct Original {
    condition32::Catalog spec;
    U brain=brain32archive::Create();
    ~Original() { Call(0x637f00,{},{brain}); }
    static void Register() {
        condition32::RegisterTasks();
        jobs::Register();
        static constexpr U init[]{0x94dc60,0x94e630,0x94f3b0,0x94f6c0};
        static constexpr U fini[]{0x94dc20,0x94e5f0,0x94f370,0x94f680};
        static constexpr U construct[]{0,0x94dd60,0x94e750,0x94f4b0};
        for (U j=0;j<4;++j) {
            U type=jobs::types[j],t[26]{};
            bptest::Describe(jobs::desc[j],jobs::sizes[j]);
            Call(0xb5cb00,{0,P(t)});
            t[0]=Word(type);
            Call(init[j],{P(t)});
            if (j) {
                Call(0x94fb00+(j-1)*128,{P(t)});
                Call(0x950030+(j-1)*32,{P(t)});
                Call(0x950040+(j-1)*32,{P(t)});
            }
            for (U n:{0,2,3,5}) Require(t[18+n]==Word(type+0x48+n*4));
            Call(fini[j],{0,0,0,0,P(t)});
            bptest::ReleaseType(type);
            if (!j) continue;
            alignas(8) U data[34]{},ref[2]{};
            Call(Word(type+0x54),{},{P(ref),P(data)});
            Require(ref[0]==P(data) && ref[1]==type && data[0]==jobs::vtables[j]);
            Call(Word(type+0x5c),{},{P(data)});
            Call(construct[j],{0,0,0,0,P(data)});
            Require(data[0]==jobs::vtables[j] && data[12]==50 && !data[13] && !data[6]);
            if (j==3) Call(0x94d3c0,{P(data)});
            else Call(Word(type+0x5c),{},{P(data)});
        }
    }
    static void Finish() {
        for (U f:{0x409980,0x409ab0,0x632a40}) Require(!Word(Call(f)+0x24));
        jobs::Finish();
        condition32::FinishTasks();
    }
    unit32::Unit units[5];
    U Setup(Case d,bool read) {
        if (read && d.Owned()) return 0;
        U type=jobs::types[d.Kind()],p=items::New(type);
        Require(Word(p)==jobs::vtables[d.Kind()]);
        if (read) {
            if (d.Prefix()) jobs::Append(p,items::New(items::roles[0]));
            squad32::Text(p+0x38,"overwritten long manager name");
            return p;
        }
        Word(p+0x18)=d.Brain()?brain:0;
        Byte(p+0x2c)=d.Enabled();
        Byte(p+0x2d)=d.Sort();
        Byte(p+0x2e)=d.Extra();
        Word(p+0x30)=d.Period();
        Word(p+0x34)=d.Next();
        squad32::Text(p+0x38,d.Base());
        for (U n=0;n<d.Count();++n) {
            U item=0;
            if (!d.IsNull(n)) {
                item=items::New(items::roles[d.Kind()-1]);
                items::Fill(item,d.Plan(n),brain,P(spec.bp));
            }
            jobs::Append(p,item);
        }
        if (d.Kind()==3) {
            for (U n=0;n<4;++n) *reinterpret_cast<float*>(p+0x54+4*n)=d.Form(n);
        } else {
            if (d.Kind()==1) Word(p+0x80)=U(d.Engineers());
            U count=d.Units();
            if (count>4) {
                Word(p+0x60)=Call(0xefe00e,{},{4*count});
                Word(p+0x68)=Word(p+0x60)+4*count;
            }
            Word(p+0x64)=Word(p+0x60)+4*count;
            for (U n=0;n<count;++n) Word(Word(p+0x60)+4*n)=units[n%5].Entity();
        }
        return p;
    }
    void CheckManager(U p,Case d) {
        Require(Word(p)==jobs::vtables[d.Kind()] && Word(p+0x18)==(d.Brain()?brain:0u));
        Require(Byte(p+0x2c)==d.Enabled() && Byte(p+0x2d)==d.Sort() && Byte(p+0x2e)==d.Extra());
        Require(Word(p+0x30)==d.Period() && Word(p+0x34)==d.Next() && items::Text(p+0x38)==d.Base());
        Require(jobs::Count(p)==d.Count()+d.Prefix());
        for (U n=0;n<d.Count();++n) {
            U item=jobs::At(p,n+d.Prefix());
            if (d.IsNull(n)) Require(!item);
            else {
                items::CheckRole(item,d.Kind()-1);
                items::CheckItem(item,d.Plan(n),brain,P(spec.bp));
            }
        }
        if (d.BaseOnly()) return;
        if (d.Kind()==3) {
            for (U n=0;n<4;++n) Require(*reinterpret_cast<float*>(p+0x54+n*4)==d.Form(n));
        } else {
            if (d.Kind()==1) Require(Word(p+0x80)==U(d.Engineers()));
            Require(Word(p+0x64)-Word(p+0x60)==d.Units()*4);
            for (U n=0;n<d.Units();++n) Require(Word(Word(p+0x60)+4*n)==units[n%5].Entity());
        }
    }
    template<class A> void Transfer(A& a,U& p,Case d,bool read) {
        spec.Bind(a,read);
        cmdlist32::Bind(a,read,brain,brain32archive::type);
        for (auto& u:units) cmdlist32::Bind(a,read,u.Obj(),Lookup(0x1541984));
        U owner[2]{},kind=d.Kind(),type=jobs::types[kind];
        if (d.Owned()) {
            List<U> refs;
            auto aliases=[&] {
                if (read) Call(0xb66560,{items::links,0,0,0,P(&a)},{refs.Addr(),0});
                else {
                    refs.Resize(items::links,d.Count());
                    for (U n=0;n<d.Count();++n) refs.At(items::links,items::ptr,n)=jobs::At(p,n);
                    Call(0xb66df0,{P(&a),0,0,0,items::links},{refs.Addr(),0});
                }
            };
            if (!d.Mode()) aliases();
            if (read) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Require(Word(info) && Word(info+4)==type);
                Word(info+16)=2;
                p=Word(info);
            } else {
                U ref[]{p,type};
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            }
            if (d.Mode()) aliases();
            refs.CheckSize(items::links,d.Count());
            for (U n=0;n<d.Count();++n) Require(refs.At(items::links,items::ptr,n)==jobs::At(p,n));
            refs.Resize(items::links,0);
            return;
        }
        U mode=d.Mode();
        if (d.BaseOnly()) {
            kind=0; type=jobs::types[0];
            mode=2+(d.i/24)%5;
        }
        if (mode==2) {
            if (!kind) {
                if (read) Call(0x952980,{P(&a)},{p,P(owner)});
                else Call(0x9529c0,{0,0,0,0,0,P(&a)},{p,P(owner)});
            } else if (read) Call(0xb66560,{type,0,0,0,P(&a)},{p,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{p,0});
        } else if (mode==3) {
            Call(read?jobs::load[kind]:jobs::save[kind],{},{P(&a),p,1,0});
        } else if (mode==6) {
            if (!kind) Call(read?0x951f10:0x952050,{P(&a)},{p});
            else if (kind==2) {
                if (read) Call(0x9522a0,{P(&a)},{p});
                else Call(0x952320,{},{p,P(&a)});
            } else if (read) Call(kind==1?0x952170:0x9523b0,{P(&a),p});
            else Call(kind==1?0x952200:0x952440,{0,0,0,0,0,P(&a)},{p});
        } else {
            static constexpr U rows[]{0x951080,0x951100,0x951180,0x951200};
            U fn=(mode==4?rows[kind]:0x9518e0+32*kind)+16*!read;
            if (!(kind&1) && (read || !kind)) Call(fn,{p},{P(&a)});
            else if (read || kind==2) Call(fn,{P(&a),p});
            else Call(fn,{p,0,0,0,0,P(&a)});
        }
    }
    void Write(FILE* f,U i) {
        Case d{i};
        U p=Setup(d,false);
        {
            Writer a(f);
            Transfer(a,p,d,false);
        }
        jobs::Clear(p);
        items::Delete(jobs::types[d.Kind()],p);
    }
    void Read(FILE* f,U i) {
        Case d{i};
        U p=Setup(d,true);
        {
            Reader a(f);
            Transfer(a,p,d,true);
        }
        CheckManager(p,d);
        jobs::Clear(p);
        items::Delete(jobs::types[d.Kind()],p);
    }
};
} // namespace managerser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<managerser::Original>(argc>1?std::atoi(argv[1]):512,"managerser32.tmp");
}