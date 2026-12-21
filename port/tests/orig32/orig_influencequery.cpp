#include "influence_map.h"
#include "bvser.h"
#include "../influencequery_fixture.h"

namespace influence32 {
struct Original : Map {
    U heights[3]{},terrain[6]{},sim[0xb70/4]{};
    U army[0x320/4]{0x137c9bc},armies[6]{};

    Original(int w,int h,int count) {
        heights[1]=w+1;heights[2]=h+1;
        terrain[0]=P(heights);
        Restrict({0,0,w,h});
        army[0x268/4]=P(sim);
        sim[0x8d0/4]=P(terrain);
        sim[0x938/4]=P(armies);
        sim[0x93c/4]=P(armies+count);
        sim[0x940/4]=P(armies+6);
        Call(0xb7f3f0,{P(sim)+0x58});
        for (U i:{0x100,0x120}) Call(0x402ec0,{0,P(army)+i});
        Init(P(sim),P(army));
    }
    ~Original() {
        Reset();
        for (U i:{0x100,0x120}) Call(0x402df0,{0,P(army)+i});
    }
    void Restrict(Area a) {
        terrain[2]=a.x0;terrain[3]=a.z0;
        terrain[4]=a.x1;terrain[5]=a.z1;
    }
    void Start(Point p) { army[0x1ec/4]=Bits(p.x);army[0x1f0/4]=Bits(p.z); }
    void Add(U id,int relation) {
        U result[3]{};
        Call(0x404650,{0,0,0,0,id,P(result)},{P(army)+0xe0+32*relation});
    }
    S Alliance(const Point& p,int ring,bool limit,int type,int relation) {
        return S(Call(0x82e140,{Value()},{P(&p),U(ring),limit,U(type),U(relation)}));
    }
    S Between(const Point& p,const Point& q,bool limit,int type,int a) {
        return S(Call(0x82e240,{},{Value(),P(&p),P(&q),limit,U(type),U(a)}));
    }
    Sample Highest(int kind,const Point& p,float radius,int ring,bool limit,int t,int a) {
        Sample sample{{},0,t};
        U pos=P(&sample.position),v=P(&sample.value),result=0;
        if (kind==0) result=Call(0x82e3a0,{Value()},{pos,v,U(ring),limit,U(t),U(a)});
        if (kind==1) result=Call(0x82e5d0,{0,Value()},{pos,v,U(ring),limit,U(t),U(a)});
        if (kind==2) result=Call(0x82e970,{Value()},{pos,v,U(ring),P(&p),Bits(radius),limit,U(t),U(a)});
        if (kind==3) result=Call(0x82ec00,{0,Value()},{pos,v,P(&p),Bits(radius)});
        Require(result==pos);
        return sample;
    }
    void Around(const Point& p,int ring,bool limit,int t,int a,bool append) {
        U out[4]{};
        auto trace=[&]{
            U digest[4]{};
            Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
            for (auto v:digest) Show(v);
            Show((out[2]-out[1])/20);
            for (U at=out[1];at<out[2];at+=20) ShowSample(*reinterpret_cast<Sample*>(at));
        };
        Call(0x82efc0,{},{Value(),P(out),P(&p),U(ring),limit,U(t),U(a)});
        trace();
        if (!append) out[2]=out[1];
        Call(0x82f2a0,{},{Value(),P(out),P(&p),U(ring),U(t)});
        trace();
        if (out[1]) Call(0xbbc8a0,{},{out[1]});
    }
    static void Insert(const std::vector<Sample>& input) {
        U data[4]{};
        data[1]=data[2]=Call(0x64f6d0,{0,U(input.size())});
        data[3]=data[1]+20*input.size();
        for (U i=0;i<input.size();++i) {
            U dest=0;
            U offset=(i&1) ? 0:data[2]-data[1];
            Require(Call(0x832970,{0,0,0,0,0,P(data)},{P(&dest),data[1]+offset,P(&input[i])})==P(&dest));
            Require(dest==data[1]+offset && data[2]-data[1]==20*(i+1));
        }
        U dest=0;
        Call(0x832970,{0,0,0,0,0,P(data)},{P(&dest),data[1]+20,data[1]});
        Require(dest==data[1]+20 && data[2]-data[1]==20*(input.size()+1));
        for (U p=data[1];p<data[2];p+=20) ShowSample(*reinterpret_cast<Sample*>(p));
        Call(0xbbc8a0,{},{data[1]});
    }
    static void Sort(std::vector<Sample>& values,int budget) {
        for (std::size_t i=1;i<values.size();++i)
            Require(bool(Call(0x82c570,{P(&values[i-1]),0,P(&values[i])})&255)==
                    (values[i-1].value>values[i].value));
        Call(0x837c90,{},{P(values.data()),P(values.data()+values.size()),U(budget),0});
    }
};
} // namespace influence32

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x107e6d0);
    Call(0x107e6b0);
    return influence::Queries<influence32::Original>(argc>1?std::atoi(argv[1]):1024);
}
