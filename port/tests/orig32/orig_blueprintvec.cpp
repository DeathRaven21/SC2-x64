#include "sti_unit_constant.h"
#include "blueprint_types.h"
#include "../blueprintvec_fixture.h"

namespace blueprintvec {
using bvser32::Word;
struct Vector {
    U proxy=0,first=0,last=0,end=0;
    U Addr() { return P(this); }
    U Count() const { return (last-first)/4; }
    Vector() { Check(Call(0x90c8e0,{Addr()})==Addr()); }
    Vector(Vector& src) { Check(Call(0x90c8f0,{},{Addr(),src.Addr()})==Addr()); }
    ~Vector() {
        Call(0x90c9b0,{0,0,0,0,Addr()});
        Check(!first && !last && !end);
    }
};
struct Original : unit32::Setup {
    unit32::AttributesSetup attrs{*this};
    U type,index,ptr;
    Original() {
        // Inspect the x86 size gate without invoking a CRT throw in the offline loader.
        Check(Word(0x90e988)==0x3fffffffu);
        Check(std::string(reinterpret_cast<const char*>(0x133ac44))=="vector<T> too long");
        Call(0x1083b70);
        Call(0xb661b0);
        type=bptest::Describe(0x1563250,16);
        Check(type==0x193b548 && Word(type+28)==0x90d7b0 && Word(type+20)==0x90d900);
        bptest::ReleaseType(type);
        index=Call(bvser32::Slot(type,6),{0,type});
        ptr=Call(0x607820);
        Check(index==type+100);
    }
    ~Original() {
        Call(0x10b6350);
        Call(0x10b6440);
        Check(Word(type)==0x131f4a4);
    }
    U Unit() { return P(attrs.object); }
    void Resize(Vector& v,U count) {
        Call(bvser32::Slot(index,2),{0,index},{v.Addr(),count});
        Check(Call(bvser32::Slot(index,1),{0,index},{v.Addr()})==count);
    }
    U& At(Vector& v,U j) {
        U ref[2]{};
        if (j%3==0) Call(bvser32::Slot(index,0),{0,index},{P(ref),v.Addr(),j});
        else if (j%3==1) Call(0x90f870,{v.first+4*j,0,0,0,P(ref)});
        else Call(0x910610,{},{P(ref),v.first+4*j});
        Check(ref[0]==v.first+4*j && ref[1]==ptr);
        return Word(ref[0]);
    }
    void Trace(Vector& v) {
        std::putchar('[');
        for (U j=0;j<v.Count();++j) {
            U value=At(v,j);
            Check(value==0 || value==Unit());
            Slot(value!=0);
        }
        std::putchar(']');
    }
    void Exercise(Vector& src,Trial d) {
        Vector copied(src),assigned;
        Trace(copied);
        if (d.i%3==1) Call(0x90e960,{0,assigned.Addr()},{d.Count()+3});
        Resize(assigned,d.Existing());
        Check(Call(0x910450,{},{assigned.Addr(),src.Addr()})==assigned.Addr());
        Check(Call(0x910450,{},{assigned.Addr(),assigned.Addr()})==assigned.Addr());
        Trace(assigned);
        Call(0x90e960,{0,copied.Addr()},{d.Count()+8});
        Call(0x90e960,{0,copied.Addr()},{1});
        U value=Unit(),n=d.Count();
        if (n) {
            U tmp[24]{};
            Check(Call(0x90d6a0,{0,0,P(&value),0,n,P(tmp)})==P(tmp+n));
            for (U j=0;j<n;++j) Check(tmp[j]==Unit());
            value=0;
            Call(0x90fba0,{P(tmp),P(tmp+n/2)},{P(&value)});
            for (U j=(n+1)/2;j<n;j+=2) tmp[j]=0;
            Check(Call(0x90fb70,{P(tmp+n),0,copied.first,0,0,P(tmp)})==copied.last);
            Trace(copied);
            Check(Call(0x90fbc0,{copied.last-4,copied.last,0,0,0,copied.first})==copied.first+4);
            Trace(copied);
            U it=0;
            Call(0x90f500,{},{copied.Addr(),P(&it),copied.first+4*(n/3),copied.first+4*(n/2)});
            Check(it==copied.first+4*(n/3));
        }
        Trace(copied);
        Resize(copied,n/2);
        if (d.i%4==0) Call(0x90f980,{assigned.Addr(),0,copied.Addr()});
        else if (d.i%4==1) Call(0x90fe70,{assigned.Addr(),0,copied.Addr()});
        else Call(d.i%4==2 ? 0x90f900:0x90fec0,{0,assigned.Addr(),copied.Addr()});
        Trace(assigned);
        Call(0x910580,{},{copied.Addr()});
        Check(!copied.Count());
        Call(0x90d670,{0,0,0,0,copied.Addr()});
        Check(!copied.first && !copied.last && !copied.end);
    }
    void Save(FILE* f,U n) {
        bvser32::Writer a(f);
        attrs.Bind(a);
        for (U i=0;i<n;++i) {
            Trial d{anires::sequence=i};
            Vector v;
            Resize(v,d.Count());
            for (U j=0;j<v.Count();++j) {
                Check(!At(v,j));
                if (d.Present(j)) At(v,j)=Unit();
            }
            Exercise(v,d);
            if (i%2==0) a.Write(type,&v);
            else Call(0x90d900,{},{P(&a),v.Addr(),1,0});
            U extra=d.Extra() ? Unit():0;
            Call(i%2 ? 0x90f910:0x910ba0,{i%2 ? P(&extra):extra,P(&a)},{0});
        }
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        attrs.Bind(a);
        Vector v;
        for (U i=0;i<n;++i) {
            Trial d{anires::sequence=i};
            if (i%2==0) a.Read(type,&v);
            else Call(0x90d7b0,{},{P(&a),v.Addr(),1,0});
            Check(v.Count()==d.Count());
            bptest::Lexical(type,v.Addr());
            Trace(v);
            U owner[2]{},extra=~0u;
            if (i%2) Call(0x90f8f0,{P(owner),P(&a),0,0,0,P(&extra)});
            else Call(0x910b40,{P(owner),0,0,0,P(&a),P(&extra)});
            Check(extra==(d.Extra() ? Unit():0));
            Slot(extra!=0);
        }
        std::printf("lookups %u\n",attrs.catalog.finds);
    }
};
} // namespace blueprintvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<blueprintvec::Original>(argc>1 ? std::atoi(argv[1]):512,"blueprintvec32.tmp");
}
