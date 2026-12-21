#pragma once
#include "buildcheck_fixture.h"
#include <memory>
#include <string>
#include <vector>
namespace aineartest {
using U=std::uint32_t;
using B=std::uint8_t;
using buildcheck::Board;
constexpr U count=5;
constexpr const char* init=R"lua(
brain={}
other={}
created={}
setmetatable(brain,{__index=moho.aibrain_methods})
function brain:OnUnitCapLimitReached() self.refused=true end
function sample(x,z)
    brain.refused=false
    local u=brain:CreateUnitNearSpot("unit",x,z)
    assert(u==nil or u==created)
    result=u and "created" or (brain.refused and "cap" or "nil")
end
)lua";
struct Input : Board {
    float start[2];
    gpg::Vector3 from,targets[count];
    B map[2][16*16]{};
    std::vector<B> stamp;
    bool motion,ignore;
    std::string sample;
    explicit Input(U i) : Board(i) {
        start[0]=5.25f+float(i%11)*.5f;
        start[1]=7.5f+float(i%3);
        from={float(Next()%16),2,float(Next()%16)};
        for (auto& pos:targets) pos={float(Next()%16)+.3f,float(Next()%15),float(Next()%16)+.25f};
        targets[1]={start[0],13,start[1]};
        targets[2]={8,8,8};
        motion=!(i%5);
        ignore=i%7;
        mobile=!(i%4);
        for (auto& layer:map) for (auto& c:layer) c=B(Next()%(i%2 ? 250:80));
        if (i%3==1) {
            stamp.resize(100);
            for (auto& c:stamp) c=Next()%3 ? B(Next()):0;
        }
        if (i%6) {
            primary={2,2,15,0,0,-50,50};
            active=false;
            layers=15;
            variation=10;
            restriction=1;
            blockX=-1;
            std::fill_n(skirt,4,0.f);
            std::fill_n(heights,17*17,256);
        }
        if (i%13==0) sample="sample(nil,'9')";
        else sample="sample("+std::to_string(1+i%14)+".25,"+std::to_string(2+i*5%12)+".5)";
    }
    U Hash() const {
        U h=0;
        for (auto& layer:map) for (auto b:layer) h=(h^b)*16777619u;
        return h;
    }
};
struct Output {
    U cost=0,reserved=0;
    float pose[7]{};
    void Save(const Input& q,U n,const void* p) {
        cost=q.Hash();
        reserved=n;
        std::memcpy(pose,p,sizeof pose);
    }
    void Show(U i,const std::string& result,bool dirty) {
        std::printf("%u %s %u %x %d ",i,result.c_str(),reserved,cost,dirty);
        for (float f:pose) placement::Word(placement::Bits(f));
    }
};
template<class D> int Cases(U n) {
    auto d=std::make_unique<D>();
    for (U i=0;i<n;++i) {
        Input q(i);
        U old=q.Hash();
        d->Step(i,q);
        if (q.Hash()!=old) std::abort();
        std::puts("");
    }
    return 0;
}
} // namespace aineartest
