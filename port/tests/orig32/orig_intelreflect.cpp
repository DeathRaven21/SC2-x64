#include "bvser.h"
#include "statvalues.h"
#include "../intelreflect_fixture.h"

namespace intelreflect {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
static U mapType,gridType,infoType,vectorType,indices;
static void Describe(U type,int n) {
    auto name=reinterpret_cast<const char*>(Call(Slot(type,3),{0,type}));
    std::printf("%s %d %d %d%d%d%d%d\n",name,int(Word(type+8))==n,Word(type+12),
        !!Word(type+16),!!Word(type+20),!!Word(type+24),!!Word(type+28),!!Word(type+80));
}
struct Session {
    U heights[3]{},map[1]{},grid[9]{},records[4]{};
    U g=P(grid),v=P(records);
    U terrain[2]{P(map),mapType},ref[2]{g,gridType};
    Session(int w,int h,int step) {
        heights[1]=w+1;
        heights[2]=h+1;
        map[0]=P(heights);
        Call(0x53b890,{},{g,P(map),U(step)});
        Vector3 p{1,2,3};
        Call(0x53b7d0,{6,g},{P(&p)});
        Call(0x53b810,{P(&p)},{g,6,floats::Bits(.3f)});
        Check(grid[5]!=grid[6]);
        U check[2]{};
        Call(0x53cb10,{g,0,0,0,P(check)});
        Check(check[0]==g && check[1]==gridType);
        Call(0x53d9c0,{P(map),0,0,0,P(check)});
        Check(check[0]==P(map) && check[1]==mapType && Call(0x53d980,{},{P(check)})==P(map));
    }
    ~Session() {
        Call(0x53cdf0,{0,0,0,0,g});
        Call(0x53c0c0,{0,0,0,0,v});
    }
    static void Setup() {
        bvser32::Redirect();
        for (U fn:{0xb5e800,0x51c3f0,0x51c5f0,
                   0x53b1d0,0x53b200,0x53bda0,0x53b230,
                   0x53b390,0x53b3e0,0x53be00,0x53b410,
                   0x53b4b0,0x53b4e0,0x53be60,0x53b510,
                   0x53b620,0x53b650,0x53bec0,0x53b680,
                   0x1067900,0x1067920,0x1067960,0x1067980,0x10679b0,0x10679f0,
                   0x1067a30,0x106c080}) Call(fn);
        mapType=Call(0x53dcf0);
        infoType=Call(0x53c360);
        gridType=Call(0x53c380);
        vectorType=Lookup(0x1533a50);
        indices=Call(Slot(vectorType,6),{0,vectorType});
        Check(mapType==Lookup(0x1533ab4) && mapType==Call(0x53da60));
        Check(gridType==Lookup(0x1533a30) && infoType==Lookup(0x1533a08));
        Check(indices==vectorType+0x64 && !Call(Slot(vectorType,7),{0,vectorType}));
        for (int phase=0;phase<2;++phase) {
            if (phase) Call(0xb661b0);
            Describe(infoType,20);
            Describe(gridType,36);
            Describe(vectorType,16);
            Describe(mapType,0x1578);
        }
        for (U fn:{0x53b0f0,0x53b150,0x53b2e0,0x53b340,0x53cd70,0x53cfb0,0x626d80,0x626de0}) {
            U t[26]{};
            Call(0xb5cb00,{0,P(t)});
            Call(fn,{0,P(t),0,0,P(t)},{0});
            Check(t[0]==0x131f4a4);
        }
        for (U fn:{0x53b190,0x53b380,0x626e20}) Call(fn);
        Check(Call(0x53c510)==0x0ccccccc && Call(0x53c970)==0x0ccccccc);
        U storage=Call(0x53c8a0,{0,4});
        Check(storage && (Call(0x53d760)&255));
        Record rec{{1,2,3},4,5};
        for (U fn:{0x53c910,0x53d870,0x53d890,0x53da20}) {
            Call(fn,{storage,P(&rec)});
            Check(!std::memcmp(reinterpret_cast<const void*>(storage),&rec,sizeof rec));
        }
        U first=0,last=0,copy=0;
        Call(0x53bfa0,{P(&first)},{storage});
        Call(0x53c8e0,{P(&last),storage});
        Call(0x53c980,{P(&last),1});
        Call(0x53c990,{P(&last),3});
        Check(Call(0x53c8f0,{P(&last),0,P(&first)})==4);
        Call(0x53c8c0,{P(&copy),4},{P(&first)});
        Check(copy==last && Call(0x53dab0,{P(&copy)})==last);
        for (U i=0;Call(0x53c350,{P(&first),0,P(&last)})&255;++i) {
            Check(i<4 && Call(0x53c330,{P(&first)})==storage+20*i);
            Call(0x53c340,{P(&first)});
        }
        Call(0x53d770,{P(&last),P(&first)});
        Call(0x53c890,{storage});
    }
    static void Finish() {
        for (U fn:{0x10a4770,0x109cfa0,0x109cf70,0x109cf40,0x109cf10,0x109cee0,0x109ce80,0x109ce50,0x109cdf0})
            Call(fn);
    }
    void Resize(U n) { Call(Slot(indices,2),{0,indices},{v,n}); }
    void Set(U i,Record r) {
        U entry[2]{},other[2]{};
        Call(Slot(indices,0),{0,indices},{P(entry),v,i});
        Call(0x53cb90,{entry[0],0,0,0,P(other)});
        Check(entry[0]==records[1]+20*i && entry[1]==infoType && entry[0]==other[0] && other[1]==infoType);
        *reinterpret_cast<Record*>(entry[0])=r;
    }
    void Reserve(U n) { Call(0x53c3a0,{0,v},{n}); }
    void Insert(U i,U n,Record fill) {
        Call(0x53c530,{0,n},{v,records[1]+20*i,P(&fill)});
    }
    void CheckVector() {
        U n=Call(Slot(indices,1),{0,indices},{v});
        Check(n==(records[2]-records[1])/20);
        U value[]{v,vectorType};
        stats32::Text text{};
        Call(Slot(vectorType,4),{0,vectorType},{P(&text),P(value)});
        Lexical(stats32::Take(text),n);
        Print(n);
        for (U i=0;i<n;++i) Print(*reinterpret_cast<Record*>(records[1]+20*i));
    }
    void Mutate() {
        U copy[4]{},tmp[4]{},next=0;
        Check(Call(0x53d010,{},{P(copy),v})==P(copy));
        Call(0x53d0c0,{P(tmp)},{P(copy)});
        if (copy[1]!=copy[2]) {
            Call(0x53bb70,{0,0,0,0,P(copy),P(&next)},{copy[1]});
            Check(next==copy[1]);
            if (copy[1]!=copy[2]) {
                Call(0x53c930,{0,0,0,0,P(&next),P(copy)},{copy[1],copy[1]+20});
                Check(next==copy[1]);
            }
            Call(0x53d0c0,{P(copy)},{P(tmp)});
            Call(0x53bb70,{0,0,0,0,P(tmp),P(&next)},{tmp[1]});
            Call(0x53d0c0,{P(copy)},{P(tmp)});
        }
        Call(0x53cc30,{0,v,P(copy)});
        U first=0,last=0;
        Call(0x53d230,{P(&first),v});
        Call(0x53d240,{P(&last),v});
        Check(first==records[1] && last==records[2]);
        Call(0x53d250,{0,0,0,0,P(copy)});
        Check(copy[1]==copy[2]);
        Call(0x53c0c0,{0,0,0,0,P(copy)});
        Call(0x53c0c0,{0,0,0,0,P(tmp)});
    }
    void Save(FILE* f,Record fill,U mode) {
        bvser32::Writer a(f);
        U w=P(&a),target=mode&1?P(map):0;
        Call(0xb67050,{P(terrain),0,0,0,0,w});
        Check(Call(0x53ca80,{P(&target),w},{0})==w);
        Check(Call(0x53d7e0,{target,w},{0})==w);
        Call(0x53cf10,{P(&target),0,0,0,0,w},{0});
        if (mode==0) {
            for (int i=0;i<2;++i) Call(0xb66e90,{0,0,0,0,0,w},{P(ref),1,0});
        } else {
            U result[]{0,1};
            if (mode==1) Call(Word(gridType+16),{},{w,g,0,0,P(result)});
            else Call(mode==2?0x53b440:0x53ca70,{P(result),0,0,0,g},{w});
            Check(result[0]==1 && result[1]==1);
            Call(Word(gridType+20),{},{w,g,0,0});
        }
        Call(0x53cc40,{0,0,0,0,0,w},{P(&fill),0});
        Call(0x53cf70,{},{w,P(&fill),0});
        a.Write(vectorType,records);
    }
    void Load(FILE* f,U mode) {
        bvser32::Reader a(f);
        U reader=P(&a);
        Call(0xb668c0,{0,0,0,0,0,reader},{P(terrain)});
        for (U fn:{0x53cb00,0x53cf00,0x53d780}) {
            U value=1;
            Call(fn,{0,reader,0,0,reader,P(&value)});
            Check(value==(mode&1?P(map):0));
        }
        U object=0;
        if (mode==0) {
            U ptr=Call(0xb66610,{},{reader,0});
            object=Word(ptr);
            Check(Word(ptr+4)==gridType && Word(ptr+16)==1);
            Check(Word(Call(0xb66610,{},{reader,0}))==object);
        } else {
            U result[]{0,0,0,0,0,1};
            Call(Word(gridType+24),{},{reader,0,0,P(result)});
            object=result[0];
            Check(result[1]==gridType && result[4]==1 && result[5]==1);
            Call(Word(gridType+28),{},{reader,object,0,0});
        }
        Check(object && Word(object)==P(map) && Word(object+32)==grid[8]);
        Check(Word(object+8)==grid[2] && Word(object+12)==grid[3]);
        Check(!Word(object+20) && !Word(object+24));
        for (U i=0;i<grid[2]*grid[3];++i) Check(!reinterpret_cast<char*>(Word(object+4))[i]);
        if (mode==1) Call(0x53cdb0,{0,0,0,0,object});
        else if (mode) Call(Word(gridType+80),{},{object});
        for (U fn:{0x53cbf0,0x53cf40}) {
            Record info{};
            Call(fn,{reader,0,0,0,reader},{P(&info),0});
            Print(info);
        }
        Resize(3);
        a.Read(vectorType,records);
        CheckVector();
    }
};
} // namespace intelreflect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return intelreflect::Run<intelreflect::Session>(argc,argv,"intelreflect32.tmp");
}
