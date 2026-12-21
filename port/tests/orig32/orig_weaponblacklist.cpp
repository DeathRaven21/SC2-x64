#include "command_list.h"
#include "vector_unwind.h"
#include "unit_runtime.h"
#include "taskcounts.h"
#include "unit_weapon.h"
#include "../weaponblacklist_fixture.h"

namespace wbtest {
using namespace bvser32;
struct Original {
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),v=w+0x170;
    unit32::Entity plain[slots-1];
    unit32::Unit unit;
    U item,list,idx;
    Original() {
        Redirect();
        taskcounts32::Prepare();
        unit32::RegisterUnits();
        for (U f:{0x107c560,0x107c580,0x107c9c0,0xb661b0,
                  0x7dc930,0x7e63d0,0x7dc960,0x7dc900,0xb661b0}) Call(f);
        item=bptest::Describe(0x1557008,12);
        list=bptest::Describe(0x15570f8,16);
        Check(Call(0x7eb3d0)==list);
        idx=Call(0x7e6580,{0,list});
        Check(idx==list+0x64 && Word(item+20)==0x7dc8e0 && Word(item+28)==0x7dc8d0);
        Check(Word(list+20)==0x7e70f0 && Word(list+28)==0x7e6f20);
        Call(0x7e5fc0,{v});
        vector32::Cleanup(0x7e92b0,{0x7e9344});
    }
    ~Original() {
        Call(0x7e5fd0,{0,0,0,0,v});
        for (U i=0;i<slots;++i) Check(!Word(Target(i)+4));
        for (U t:{item,list}) bptest::ReleaseType(t);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(item);
        Call(0x7dc880,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4);
        for (U f:{0x10af010,0x10aefb0,0x10aee30,0x10aedd0}) Call(f);
    }
    U Target(U n) {
        if (n==slots) return 0;
        return n<slots-1?plain[n].Obj():unit.Entity();
    }
    void Move(U n,U bits) { Word(Target(n)+0xc4)=bits; }
    void Expire(U n) {
        auto& head=Word(Target(n)+4);
        while (head) {
            U p=head;
            head=Word(p+4);
            Word(p)=Word(p+4)=0;
        }
    }
    U Begin() const { return Word(v+4); }
    U Count() const { return (Word(v+8)-Begin())/12; }
    void Clear(U k) {
        if (k%2) Call(0x7e1110,{w});
        else Call(0x7e6120,{v});
    }
    void Reserve(U n) { Call(0x7e75d0,{0,v},{n}); }
    void Add(U n) { Call(0x7e0f10,{0,0,0,0,Target(n),w}); }
    void Tick() { Call(0x7e1050,{},{w}); }
    void Resize(U n) {
        auto old=Count();
        Call(0x7e65b0,{0,idx},{v,n});
        // The x86 resize helper initializes the weak pointer only.
        for (U i=old;i<n;++i) Word(Begin()+12*i+8)=0;
    }
    void Insert(U at,U n,U src) { Call(0x7e77b0,{},{v,Begin()+12*at,n,Begin()+12*src}); }
    void Erase(U n) {
        U out=0;
        Call(0x7e60d0,{0,0,0,0,0,v},{P(&out),Begin()+12*n});
        Check(out==Begin()+12*n);
    }
    void Copies(U k) {
        U temp[4]{},other=P(temp);
        Check(Call(0x7e92b0,{},{other,v})==other);
        auto trace=[&] {
            Emit((temp[3]-temp[1])/12);
            Emit((temp[2]-temp[1])/12);
            for (U p=temp[1];p!=temp[2];p+=12) Emit(Word(p+8));
            for (U i=0;i<slots;++i) {
                std::putchar('/');
                for (U p=Word(Target(i)+4);p;p=Word(p+4)) {
                    if (p>=Begin() && p<Word(v+8)) Emit((p-Begin())/12);
                    else {
                        Check(p>=temp[1] && p<temp[2]);
                        Emit(100+(p-temp[1])/12);
                    }
                }
            }
        };
        trace();
        if (Count()) {
            U n=Count()/2;
            Call(0x7e65b0,{0,idx},{other,n});
            Check(Call(0x7e9360,{other},{v})==other);
            trace();
            Check(Call(0x7e9360,{other},{other})==other);
            Call(0x7e6c00,{0,0,0,0,other});
            Check(!temp[1] && !temp[2] && !temp[3]);
            Check(Call(0x7e9360,{other},{v})==other);
            trace();
            for (U i=0;i<Count();++i) {
                U ref[2]{},p=Begin()+12*i;
                Check(Call(0x7e89a0,{p,0,0,0,P(ref)})==P(ref) && ref[0]==p && ref[1]==item);
            }
        }
        constexpr U swaps[]={0x7e8a30,0x7e8ac0,0x7e8de0,0x7e8e30};
        if (Count()) Call(0x7e65b0,{0,idx},{other,k%Count()});
        U f=swaps[k%4];
        Call(f,{other,0,other});
        Call(f,{other,0,v});trace();
        Call(f,{v,0,other});trace();
        Call(0x7e6c00,{0,0,0,0,other});
        Check(!temp[1] && !temp[2] && !temp[3]);
    }
    void Trace() {
        Check(Call(0x7e6590,{0,idx},{v})==Count());
        bptest::Lexical(list,v);
        Emit((Word(v+12)-Begin())/12);
        for (U i=0;i<=slots;++i) Emit(Call(0x7e1020,{0,w,0,0,Target(i)})&255);
        for (U i=0;i<Count();++i) {
            U ref[2]{};
            Call(0x7e65e0,{0,idx},{P(ref),v,i});
            Check(ref[0]==Begin()+12*i && ref[1]==item);
            U j=0;
            while (j<=slots && Target(j)!=(Word(ref[0])?Word(ref[0])-4:0)) ++j;
            Check(j<=slots);Emit(j);Emit(Word(ref[0]+8));
        }
        for (U i=0;i<slots;++i) {
            std::putchar('/');
            for (U p=Word(Target(i)+4);p;p=Word(p+4)) {
                Check(p>=Begin() && p<Word(v+8));
                Emit((p-Begin())/12);
            }
        }
    }
    template<class A> void Bind(A& a,bool reading) {
        for (auto& e:plain) cmdlist32::Bind(a,reading,e.Obj(),Lookup(0x1543018));
        cmdlist32::Bind(a,reading,unit.Obj(),Lookup(0x1541984));
    }
    void Encode(FILE* f,U k) {
        Writer a(f);
        Bind(a,false);
        if (k%3) a.Write(list,reinterpret_cast<void*>(v));
        else Call(0x7eb370,{},{P(&a),v,0});
        if (k%2) Call(0x7e8220,{0,0,0,0,0,P(&a)},{Begin()});
        else if (k%3) a.Write(item,reinterpret_cast<void*>(Begin()));
        else Call(0x7e8f90,{},{P(&a),Begin(),0});
    }
    void Decode(FILE* f,U k) {
        Reader a(f);
        Bind(a,true);
        if (k%3) a.Read(list,reinterpret_cast<void*>(v));
        else Call(0x7eb340,{0,0,0,0,P(&a)},{v,0});
        U copy[3]{};
        Call(0x7e0ff0,{P(copy)});
        if (k%2) Call(0x7e81c0,{P(copy),P(&a)});
        else if (k%3) a.Read(item,copy);
        else Call(0x7e8f60,{0,0,0,0,P(&a)},{P(copy),0});
        Check(copy[0]==Word(Begin()) && copy[2]==Word(Begin()+8));
        Call(0x7e1000,{0,P(copy)});
    }
};
} // namespace wbtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return actorser::Cases<wbtest::Cases<wbtest::Original>>(argc,argv,"weaponblacklist32.tmp");
}
