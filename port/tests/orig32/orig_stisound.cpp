#include "sti_sound.h"

namespace sounds {
static void CopyChecks(Queue& q,U i) {
    Request tmp[10]{};
    const auto p=P(tmp),last=P(tmp+10);
    const auto a=P(q.begin),b=P(q.end);
    const auto source=P(q.begin+i%10);
    for (U f:{0x620600,0x620660,0x6206b0}) {
        Call(f,{0,p,0,0,p,source});
        Check(Call(0x780c90,{0,0,0,0,p,a})==p);
        tmp->Destroy(f==0x620600 ? 0x621880 : f==0x620660 ? 0x6218b0 : 0x6218e0);
    }
    for (U f:{0x7808e0,0x7809c0,0x7809e0}) {
        if (f==0x7808e0) Call(f,{0,source},{p,10,0,0});
        if (f==0x7809c0) Call(f,{0,0,10},{p,source});
        if (f==0x7809e0) Check(Call(f,{0,0,0,0,10,p},{source})==last);
        for (const auto& item:tmp) Check(item.entity==q.begin[i%10].entity);
        Call(0x621960,{0,0,0,0,0,last},{p});
    }
    constexpr U wrappers[]{0x61cd40,0x61ce60,0x61cf80,0x61d0f0,0x780af0,0x780b10,0x780b40,0x780b70};
    for (U f:wrappers) {
        Check(Call(f,{0,0,p},{a,b})==last);
        for (U j=0;j<10;++j) {
            Check(tmp[j].entity==q.begin[j].entity && tmp[j].name.size==q.begin[j].name.size);
            Check(!std::memcmp(tmp[j].name.c_str(),q.begin[j].name.c_str(),tmp[j].name.size));
            if (tmp[j].name.size>=16) Check(tmp[j].name.heap!=q.begin[j].name.heap);
        }
        Call(0x621980,{0,0,0,0,0,last},{p});
    }
    Check(Call(0x61d220,{},{a,b,p,0,0})==last);
    if (i&1) Call(0x780ce0,{0,0,0,0,0,source},{p,P(tmp+2)});
    else Call(0x780d50,{P(tmp+2),p,0,0,0,source});
    constexpr U backward[]{0x780ba0,0x780c20,0x780c60};
    Check(Call(backward[i%3],{},{p,P(tmp+8),last,0,0,0})==P(tmp+2));
    for (const auto& item:tmp) item.Trace();
    Call(0x621910,{p,0,0,0,0,last},{0});
}

struct Original {
    U pad[0xa68/4]{};
    Queue q{};
    ~Original() { Reset(q); }
    void Reserve(U n) { Call(0x61c430,{0,P(&q)},{n}); }
    void Add(U i,U mode,U index,bool alias) {
        Request request{};
        request.Init(i);
        U n=Call(0x621b40,{P(&q)});
        U src=alias ? P(q.begin+i%n) : P(&request);
        U pos=P(q.begin)+index*0x3c,out=0;
        switch (mode) {
        case 0: Call(0x781160,{P(&q)},{src}); break;
        case 1: Call(0x781200,{src},{P(this)}); break;
        case 2:
            Check(Call(0x7810f0,{0,0,0,0,0,P(&q)},{P(&out),pos,src})==P(&out));
            Check(out==P(q.begin+index));
            break;
        case 3: Call(0x780d60,{},{P(&q),pos,src}); break;
        }
        request.Destroy();
    }
    void Counts() const {
        U a=0,b=0,it=0;
        Call(0x6219b0,{P(&a),P(&q)});
        Call(0x6219e0,{P(&b),P(&q)});
        Check(a==P(q.begin) && b==P(q.end));
        const U n=Call(0x621b40,{P(&q)});
        Check(n==(b-a)/0x3c);
        for (U f:{0x61d6e0,0x61d800}) {
            Call(f==0x61d6e0 ? 0x6219c0 : 0x6219d0,{P(&it),a});
            Check(Call(f,{P(&it)})==a);
            Check(Call(f+0x20,{P(&it),0,P(&b)})==(f==0x61d6e0));
            Call(f+0x10,{P(&it)});
            Check(it==a+0x3c);
        }
        it=a;
        Call(0x7810b0,{P(&it),1});
        Call(0x7810c0,{P(&it),n-1});
        Check(it==b);
        it=0;
        Call(0x7810d0,{P(&it),n},{P(&a)});
        Check(it==b);
        Show(n);
        Show(Call(0x621a70,{0,P(&q)}));
    }
    void Results(U i) {
        for (auto* p=q.begin;p!=q.end;++p) p->Trace();
        CopyChecks(q,i);
    }
};
static_assert(offsetof(Original,q)==0xa68);
} // namespace sounds

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (auto f:{0x621b20,0x621b30}) sounds::Check(Call(f)==0x4444444);
    for (auto f:{0x6219f0,0x621a50}) {
        auto p=Call(f,{0,7});
        sounds::Check(p);
        Call(0x6219a0,{p});
    }
    Call(0x621950);
    Call(0x780c50);
    sounds::Cases<sounds::Original>(argc>1 ? std::atoi(argv[1]) : 256);
}
