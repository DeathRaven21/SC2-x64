#include "orig32.h"
#include "../treevectors_fixture.h"
#include <algorithm>
#include <cstring>

namespace treevectors {

template<class T> struct Vector {
    U proxy;
    T *first,*last,*limit;
    void Allocate(unsigned cap) {
        first=last=static_cast<T*>(std::malloc(cap*sizeof(T)));
        limit=first+cap;
    }
    void Release() {
        Call(0x496370,{0,0,0,0,P(this)});
        if (first || last || limit) std::abort();
    }
};
struct Split { Header header; Vector<U> indices; };
static_assert(sizeof(Split)==32);

static void Fast(const Data& t) {
    U data[6]{};
    struct { U *start,*end,*capacity,*original; } list{data,data,data+6,data};
    auto add=[&](unsigned pos,unsigned n) {
        Call(0x496880,{P(&list)},{P(list.start+pos),P(t.words),P(t.words+n)});
        Print(U(list.capacity-list.start));
        PrintRange(list.start,list.end);
    };
    add(0,3);
    add(t.pos%4,t.count);
    add(0,13);
    add(1,14);
    Call(0x496280,{0,0,0,0,P(&list)});
    add(0,2);
    Call(0x496280,{0,0,0,0,P(&list)});
    if (list.start!=data || list.end!=data || list.capacity!=data+6) std::abort();
}

static void Words(const Data& t) {
    Vector<U> list{},copy{};
    list.Allocate(t.cap);
    std::memcpy(list.first,t.words,6*sizeof(U));
    list.last+=6;
    Call(0x496d10,{P(t.words+7)},{P(&list),P(list.first+t.pos)});
    Call(0x4984e0,{0,P(&list)},{P(list.first+t.first),P(t.words+8),P(t.words+8+t.count),0});
    if (Call(0x497b00,{},{P(&copy),P(&list)})!=P(&copy)) std::abort();
    Call(0x498450,{0,P(&copy),P(&list)});
    Call(0x498450,{0,P(&copy),P(&copy)});
    if (list.first==copy.first) std::abort();
    PrintRange(copy.first,copy.last);
    U pair[]{t.words[0],t.words[1]};
    Call(0x497ec0,{P(pair),P(pair+1)});
    Call(0x497ec0,{P(pair),P(pair)});
    Print(pair);
    U scratch[8]{};
    auto end=scratch+t.count;
    if (Call(0x498d80,{},{P(t.words),P(t.words+t.count),P(scratch)})!=P(end)) std::abort();
    Print(scratch);
    if (Call(0x498dd0,{P(t.words+1+t.count),0,P(scratch),0,0,P(t.words+1)})!=P(end)) std::abort();
    Print(scratch);
    U n=t.words[0];
    Call(0x498d40,{P(&n)},{P(scratch),P(end)});
    Print(n);
    U* pos=nullptr;
    Call(0x497a80,{P(&pos),P(end)});
    if (Call(0x497a60,{P(&pos)})!=P(end)) std::abort();
    if (!(Call(0x498d30,{P(&pos),0,P(&end)})&255)) std::abort();
    Call(0x498d20);
    list.Release();
    copy.Release();
}

template<class T>
static void Records(const T* rows,const Data& t) {
    Vector<T> list{};
    list.Allocate(t.cap);
    std::memcpy(list.first,rows,sizeof(T)*6);
    list.last+=6;
    if constexpr (sizeof(T)==16) {
        T temp{};
        Call(0x498d00,{P(&temp),P(rows+6)});
        Call(0x497800,{},{P(&list),P(list.first+t.pos),P(&temp)});
        Call(0x4964e0,{0,0,P(rows+7),0,0,P(&list)});
    } else {
        Call(0x4974a0,{},{P(&list),P(list.first+t.pos),P(rows+6)});
        Call(0x4974a0,{},{P(&list),P(list.last),P(rows+7)});
    }
    PrintRange(list.first,list.last);
    list.Release();
}

static void Splits(const Data& t) {
    Vector<Split> list{};
    list.Allocate(t.cap);
    for (U i=0;i<7;++i) {
        U n=(t.first+i)%6;
        U data[6]{};
        std::memcpy(data,t.words+i,n*sizeof(U));
        Split entry{GetHeader(t,i),{0,data,data+n,data+6}};
        if (i<6) {
            Call(0x498770,{0,1},{P(list.last),P(&entry),0,0});
            ++list.last;
        } else {
            Call(0x496fd0,{},{P(&list),P(list.first+t.pos),P(&entry)});
            Split copy{};
            Call(0x498f80,{0,P(&entry)},{P(&copy)});
            Call(0x498ca0,{0,0,0,0,P(&copy)});
            if (copy.indices.first || copy.indices.last || copy.indices.limit) std::abort();
        }
    }
    auto display=[&] {
        for (auto* p=list.first;p!=list.last;++p) {
            Print(p->header);
            PrintRange(p->indices.first,p->indices.last);
        }
    };
    display();
    Split* start=list.first+t.first;
    Split* position=nullptr;
    if (Call(0x496740,{0,0,0,0,0,P(&list)},{P(&position),P(start),
                   P(start+std::min(t.count,7-t.first))})!=P(&position)) std::abort();
    if (position!=start) std::abort();
    display();
    Call(0x496fb0,{0,P(list.last)},{P(list.first)});
    list.Release();
}

void Test(const Data& t) {
    auto v=t.vector;
    if (Call(0x497d70,{0,P(&t.vector)},{P(&v),floats::Bits(t.scale)})!=P(&v)) std::abort();
    Print(v);
    v=t.vector;
    if (Call(0x497de0,{0,P(&v)},{floats::Bits(t.scale)})!=P(&v)) std::abort();
    Print(v);
    Print(Call(0x497f00,{P(&t.scale)},{P(&t.tolerance)}));
    Fast(t);
    Words(t);
    Records(t.small,t);
    Records(t.large,t);
    Splits(t);
}
} // namespace treevectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return treevectors::Run(argc,argv);
}
