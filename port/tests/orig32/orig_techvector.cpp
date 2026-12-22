#include "army_research.h"
#include "statvalues.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../techvector_fixture.h"

namespace techvector {
using bvser32::Word;
struct Original {
    struct Vector { U proxy=0,first=0,last=0,limit=0; } v,changes;
    U source[3]{};
    U Size() const { return (v.last-v.first)/12; }
    U Capacity() const { return (v.limit-v.first)/12; }
    U At(U i) const { return v.first+12*i; }
    explicit Original(U seed) {
        U h=source[1]=Call(0x885270);
        *reinterpret_cast<unsigned char*>(h+0x31)=1;
        Word(h)=Word(h+4)=Word(h+8)=h;
        for (U i=0;i<seed%7;++i) {
            struct Item { U key; stats32::Text name; U flags; };
            Item item{seed*0xaba73u+((i*7)%11),{},~i};
            stats32::Init(item.name,Name(seed,i).c_str());
            U result[2]{};
            Call(0x8114b0,{P(source)},{P(result),P(&item)});
            Check(result[1]&255);
            stats32::Take(item.name);
        }
        U copies[2][3]{};
        Call(0x88ae70,{0,P(source)},{P(copies)});
        Call(0x88d3b0,{0,P(source)},{P(copies+1)});
        for (auto& map:copies) {
            Check(map[1]!=source[1] && map[2]==source[2]);
            if (map[2]) {
                U next=0;
                Call(0x8721f0,{},{P(map),P(&next),Word(map[1])});
            }
        }
        Check(copies[0][1]!=copies[1][1]);
        Call(0x886800,{P(source),P(copies+2)},{P(copies)});
        Check(copies[0][2]==source[2] && copies[1][2]==source[2]);
        if (source[2]) {
            U next=0;
            Call(0x8721f0,{},{P(copies),P(&next),Word(copies[0][1])});
        }
        U head=copies[0][1],count=copies[0][2];
        Call(0x88eb70,{0,P(copies),P(copies+1)});
        Check(copies[1][1]==head && copies[1][2]==count && copies[0][2]==source[2]);
        Call(0x88cbc0,{0,P(copies),P(copies+1)});
        Check(copies[0][1]==head && copies[0][2]==count && copies[1][2]==source[2]);
        Call(0x88eb70,{0,P(copies),P(copies)});
        Check(copies[0][1]==head && copies[0][2]==count);
        Check(Call(0x8867a0,{},{P(copies),P(copies+1),P(copies+1)})==P(copies+2));
        Check(Call(0x88af50,{P(copies+1)},{P(copies)})==P(copies+1));
        Check(Call(0x88af50,{P(copies)},{P(copies)})==P(copies));
        for (auto& map:copies) {
            if (seed) {
                Show(map[2]);
                armyresearch32::Walk(P(map),[](U key,U p) {
                    DumpItem(key,reinterpret_cast<stats32::Text*>(p)->c_str(),Word(p+28));
                });
            }
            Call(0x872760,{P(map)});
        }
    }
    ~Original() {
        Call(0x872870,{0,0,0,0,P(&v)});
        Call(0x871fe0,{0,0,0,0,P(&changes)});
        Check(!v.first && !v.last && !v.limit && !changes.first && !changes.last && !changes.limit);
        Call(0x872760,{P(source)});
    }
    U First(U i) const {
        U h=Word(At(i)+4);
        return Word(h)==h?0:Word(h);
    }
    void Resize(U n) {
        if (n%2) {
            U arg[3]{};
            Check(Call(0x884f20,{},{P(arg),P(source)})==P(arg));
            Call(0x881770,{0,n,P(&v)},{arg[0],arg[1],arg[2]});
        } else Call(0x87f710,{},{P(&v),n});
        Call(0x87f770,{},{P(&changes),n});
        Check(Size()==n && changes.last==changes.first+12*n);
        for (U p=changes.first;p!=changes.last;p+=12) Check(!Word(p+8));
        Show((changes.limit-changes.first)/12);
    }
    void Erase(U first,U last) {
        U next=0,old=Size();
        Check(Call(0x882fb0,{0,0,0,0,0,P(&v)},{P(&next),At(first),At(last)})==P(&next));
        Check(next==At(first) && Size()==old-(last-first));
    }
    void Insert(U index,U count,U src) {
        Call(0x883010,{},{P(&v),At(index),count,src==~0u?P(source):At(src)});
    }
    void Remove(U i,U seed) {
        U map=At(i),size=Word(map+8),h=Word(map+4);
        if (!size) return;
        U it=Word(h),next=0;
        for (U j=0;j<seed%size;++j) Call(0x872500,{0,0,P(&it)});
        Show(Word(it+12));
        Check(Call(0x8721f0,{},{map,P(&next),it})==P(&next));
        Show(next==h?~0u:Word(next+12));
    }
    void Dump(U i) const {
        Show(Word(At(i)+8));
        armyresearch32::Walk(At(i),[](U key,U p) {
            DumpItem(key,reinterpret_cast<stats32::Text*>(p)->c_str(),Word(p+28));
        });
    }
};
} // namespace techvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    vector32::Cleanup(0x883010,{0x8831df,0x8832ba});
    vector32::Cleanup(0x884f20,{0x884f8f});
    vector32::Cleanup(0x88a3b0,{0x88a408});
    vector32::Cleanup(0x88cac0,{0x88cb60});
    int result=researchvec::Run<techvector::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x891ac0);
    techvector::Check(vector32::captured);
    return result;
}
