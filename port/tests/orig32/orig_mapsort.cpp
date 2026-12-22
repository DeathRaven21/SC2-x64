#include "statvalues.h"
#include "bvser.h"
#include "vector_unwind.h"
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
        if (pos==v[2] && (i&1)) Call(0xac3a10,{P(v),m});
        else {
            U it=0;
            Check(Call(0xac3dd0,{0,0,0,0,0,P(v)},{P(&it),pos,m})==P(&it));
            Check(it==v[1]+at*0x114);
        }
        Check(Word(v[1]+at*0x114+0xe0)==i);
        std::printf(" %u",(v[3]-v[1])/0x114);
        Call(0xac36a0,{0,0,0,0,m});
    }
    void StartsAndChoices(U n,U count) {
        U xy[4]{},picks[4]{};
        for (U i=0;i<count;++i) {
            U at=n%4==0?i:n%4==1?0:(71u*n+i*23u)%(i+1);
            U map=v[1]+i*0x114;
            double point[]{double(Word(map+0xe0)),double(-int(i))};
            Call(0xac4180,{},{P(xy),xy[1]+at*16,P(point)});
            Call(0xac48c0,{0,P(picks)},{picks[1]+at*4,P(&map)});
            Check(xy[2]-xy[1]==16*(i+1) && picks[2]-picks[1]==4*(i+1));
            std::printf("/%u,%u",(xy[3]-xy[1])/16,(picks[3]-picks[1])/4);
        }
        for (U i=0;i<count;++i) {
            auto* p=reinterpret_cast<const double*>(xy[1]+16*i);
            std::printf(" %d,%d,%d",int(p[0]),int(p[1]),int(Word(Word(picks[1]+4*i)+0xe0)));
        }
        Call(0xac3ac0,{0,0,0,0,P(picks)});
        Call(0xac3d00,{0,0,0,0,P(xy)});
        Check(!picks[1] && !picks[2] && !picks[3] && !xy[1] && !xy[2] && !xy[3]);
        if (count) {
            U src=v[2]-0x114,copy[69]{},dst=P(copy);
            Call(n%2?0xac5930:0xac6040,{0,0,0,0,0,src},{dst});
            auto title=[](U at) { return reinterpret_cast<Text*>(at)[4].c_str(); };
            Check(std::string(title(dst))==title(src) && Word(dst+0xe8)==Word(src+0xe8));
            if (Word(src+0xe8)) {
                Check(Word(dst+0x100)!=Word(src+0x100));
                Check(Word(dst+0xf0)!=Word(src+0xf0));
            }
            Check(Call(0xac60c0,{dst})==dst);
        }
    }
    void PopEqualHeap(U) { Call(0xac6b10,{},{v[1],v[2],0}); }
    void Shift(U) {
        U out=0;
        Check(Call(0xac6900,{0,0,0,0,P(&out)},{v[1],v[2]-0x114,v[2]})==P(&out));
        Check(out==v[1]+0x114);
    }
    static void Limits() {
        vector32::Cleanup(0xac4180,{0xac42ca,0xac42d6});
        vector32::Cleanup(0xac4480,{0xac4631,0xac4724});
        vector32::Cleanup(0xac48c0,{0xac4a0e,0xac4a1a});
        vector32::LengthError(0xac4380);
        vector32::LengthError(0xac47c0);
        // This specialization omits the aligned frame prologue.
        Check(std::string(reinterpret_cast<const char*>(vector32::Read(0xac4aeb)))=="vector<T> too long");
        Check(vector32::Read(0xac4b24)==vector32::Read(0xac47c0+90));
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
