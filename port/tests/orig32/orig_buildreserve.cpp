#include "command_list.h"
#include "taskcounts.h"
#include "unit_runtime.h"
#include "../buildreserve_fixture.h"

namespace reserves {
using namespace bvser32;
static U map,info,unit,command,cell;
struct Original {
    unit32::Unit units[slots];
    cmdlist32::Command commands[slots];
    U cells[3]{};
    bool liveU[slots]{},liveC[slots]{};
    Original() {
        Call(0x6357b0,{0,0,0,0,P(cells)});
        for (U i=0;i<slots;++i) {
            Call(0x795830,{P(units+i)});
            Word(P(units+i))=0x13759e4;
            Call(0x4fb060,{},{P(commands+i)});
            Word(P(commands+i))=0x137b770;
            liveU[i]=liveC[i]=true;
        }
    }
    ~Original() {
        Call(0x635780,{P(cells)});
        Check(!cells[2] && Word(cells[1])==cells[1]);
        Call(0xbbc8a0,{},{cells[1]});
        for (U i=0;i<slots;++i) {
            Check(!Word(P(units+i)+4) && !commands[i].head);
            if (liveU[i]) Call(0x795840,{0,P(units+i)});
            if (liveC[i]) Call(0x4fb400,{},{P(commands+i)});
        }
    }
    static void Init() {
        cmdlist32::RegisterList();
        taskcounts32::Prepare();
        unit32::RegisterUnits(false);
        for (U f:{0xb5d550,0x1066ec0,0x1066ee0,0x106ca30,0x106ca50,0x639230}) Call(f);
        Call(0xb661b0);
        cell=Lookup(0x1532b90);
        unit=Lookup(0x1541984);
        command=Lookup(0x1541ee4);
        info=bptest::Describe(0x153fa88,16);
        map=bptest::Describe(0x153fc50,12);
    }
    static void Finish() {
        bptest::ReleaseType(map);
        bptest::ReleaseType(info);
        Call(0x10a4eb0);
        Call(0x10a4e50);
    }
    struct Pair {
        int x,y;
        U u[2]{},c[2]{};
        Pair(Original& src,Item v) : x(v.x),y(v.y) {
            Call(0x6307b0,{P(u),v.u<slots?P(src.units+v.u):0});
            Call(0x630a40,{P(c),v.c<slots?P(src.commands+v.c):0});
        }
        ~Pair() {
            Call(0x630a90,{0,P(c)});
            Call(0x630800,{0,P(u)});
        }
    };
    void Insert(Item v) {
        Pair pair(*this,v);
        U copy[4]{},result[2]{};
        Call(0x62f900,{P(copy),P(pair.u)});
        Check(copy[0]==pair.u[0] && copy[2]==pair.c[0]);
        if (copy[0]) Check(copy[1]==P(pair.u));
        if (copy[2]) Check(copy[3]==P(pair.c));
        U src[]{copy[0]?copy[0]-4:0,unit};
        U other[]{copy[2]?copy[2]-4:0,command};
        auto found=Call(0x64fe60,{},{P(src)});
        Check(found==src[0] && !Call(0x64fe60,{},{P(other)}));
        Show(found!=0);
        Call(0x6355d0,{},{P(cells),P(result),P(&pair)});
        Call(0x630a90,{0,P(copy+2)});
        Call(0x630800,{0,P(copy)});
        Show(result[1]&255);
    }
    void Trace() {
        bptest::Lexical(map,P(cells));
        std::vector<U> us,cs;
        for (U p=Word(cells[1]);p!=cells[1];Call(0x636980,{0,0,P(&p)})) {
            Show(Word(p+12));Show(Word(p+16));
            auto u=Word(p+20),c=Word(p+28);
            Show(u?(u-4-P(units))/sizeof(units[0]):slots);
            Show(c?(c-4-P(commands))/sizeof(commands[0]):slots);
            us.push_back(p+20);
            cs.push_back(p+28);
            Check(cs.size()<=cells[2]);
        }
        Check(us.size()==cells[2]);
        auto next=[](U p){ return Word(p+4); };
        for (auto& u:units) Chain(Word(u.Obj()+4),us,next);
        for (auto& c:commands) Chain(c.head,cs,next);
    }
    template<class A> void Bind(A& a,bool reading) {
        for (auto& u:units) cmdlist32::Bind(a,reading,u.Obj(),unit);
        for (auto& c:commands) cmdlist32::Bind(a,reading,P(&c),command);
    }
    void Save(FILE* f,const std::vector<Item>* input) {
        Writer w(f);
        Bind(w,false);
        if (!input) return w.Write(map,cells);
        Call(Slot(P(&w),8),{0,P(&w)},{U(input->size())});
        for (auto& v:*input) {
            Pair pair(*this,v);
            w.Write(cell,&pair);
            w.Write(info,pair.u);
        }
    }
    void Load(FILE* f,bool raw) {
        Reader r(f);
        Bind(r,true);
        if (raw) Call(Word(map+0x1c),{},{P(&r),P(cells),1,0});
        else r.Read(map,cells);
    }
    void Erase(U seed) {
        U start=(seed*19)%(cells[2]+1),count=(seed*7)%(cells[2]-start+1);
        U a=Word(cells[1]);
        for (U i=0;i<start;++i) Call(0x636980,{0,0,P(&a)});
        U b=a,out=0;
        for (U i=0;i<count;++i) Call(0x636980,{0,0,P(&b)});
        Call(0x6356c0,{0,0,0,0,P(cells),P(&out)},{a,b});
        Check(out==b);
    }
    void Expire(U u,U c) {
        Call(0x795840,{0,P(units+u)});
        Call(0x4fb400,{},{P(commands+c)});
        liveU[u]=liveC[c]=false;
    }
};
} // namespace reserves
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return reserves::Cases<reserves::Original>(argc>1?std::atoi(argv[1]):256,"buildreserve32.tmp");
}
