#include "statvalues.h"
#include "bvser.h"
#include "../mapsort_fixture.h"

namespace mapsort {
using bvser32::Word;
using stats32::Text;
struct Original {
    U v[4]{};
    ~Original() {
        Call(0xac39c0,{P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    void Add(U at,U i,const std::string& name,U num) {
        U data[69]{},m=P(data);
        Call(0xac14d0,{},{m});
        stats32::Init(reinterpret_cast<Text*>(data)[4],name.c_str());
        Word(m+0xe0)=i;
        Word(m+0xe8)=num;
        Word(m+0x10c)=i%4;
        Word(m+0x110)=(i&1)|((i&2)<<7);
        for (U j=0;j<num;++j) {
            Text army{};
            stats32::Init(army,("ARMY_"+std::to_string(j)).c_str());
            Call(0x414940,{m+0xec},{P(&army)});
            Call(0x4034a0,{0,P(&army)});
            double point[]{double(i*10+j),double(int(i)-int(j))};
            Call(0xac3950,{0,0,P(point),0,0,m+0xfc});
        }
        U pos=v[1]+at*0x114;
        if (pos==v[2]) Call(0xac3a10,{P(v),m});
        else {
            U it=0;
            Check(Call(0xac3dd0,{0,0,0,0,0,P(v)},{P(&it),pos,m})==P(&it));
            Check(it==v[1]+at*0x114);
        }
        Check(Word(v[1]+at*0x114+0xe0)==i);
        std::printf(" %u",(v[3]-v[1])/0x114);
        Call(0xac36a0,{0,0,0,0,m});
    }
    void Sort(int budget) { Call(0xac53f0,{},{v[1],v[2],U(budget),0}); }
    void Show() {
        for (U m=v[1];m!=v[2];m+=0x114) {
            auto* fields=reinterpret_cast<Text*>(m);
            auto* armies=reinterpret_cast<Text*>(Word(m+0xf0));
            auto* points=reinterpret_cast<double*>(Word(m+0x100));
            U num=Word(m+0xe8);
            Check((Word(m+0xf4)-Word(m+0xf0))/28==num && (Word(m+0x104)-Word(m+0x100))/16==num);
            Row(Word(m+0xe0),fields[4].c_str(),Word(m+0x10c),Word(m+0x110)&255,Word(m+0x110)>>8&255,num);
            for (U j=0;j<num;++j) Point(armies[j].c_str(),int(points[2*j]),int(points[2*j+1]));
        }
        std::putchar(';');
    }
    void Erase(U first,U end) {
        U it=0,pos=v[1]+first*0x114;
        Check(Call(0xac3e40,{},{P(v),P(&it),pos,v[1]+end*0x114})==P(&it));
        Check(it==pos);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    return mapsort::Run<mapsort::Original>(argc,argv);
}
