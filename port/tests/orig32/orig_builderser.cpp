#include "unit_types.h"
#include "command_list.h"
#include "unit_runtime.h"
#include "script_task.h"
#include "../builderser_fixture.h"

namespace builderser {
using namespace bvser32;
inline unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
static U base,type,driver,repair;
U New(U t) {
    U ref[2]{};
    Call(Word(t+0x48),{},{P(ref)});
    Check(ref[0] && ref[1]==t);
    U alias[2]{};
    Call(t==driver?0x65d690:0x65d6c0,{ref[0],0,0,0,P(alias)});
    Check(alias[0]==ref[0] && alias[1]==t);
    return ref[0];
}
void Construct(U t) {
    U ref[2]{},buffer[10]{};
    Call(Word(t+0x50),{},{New(t)});
    Call(Word(t+0x54),{},{P(ref),P(buffer)});
    Check(ref[0]==P(buffer) && ref[1]==t);
    Call(Word(t+0x5c),{},{P(buffer)});
}
struct Original {
    unit32::Unit owner;
    cmdlist32::Command cmd;
    U bp[0x900/4]{0x135aef0},arms[count]{},u=owner.Obj(),c=cmd.Addr();
    Original() {
        Word(c+0xf8)=Word(c+0xfc)=c+0xf8;
        Word(c+0x100)=Word(c+0x104)=Word(c+0x10c)=c+0x110;
        Word(c+0x108)=c+0x120;
    }
    static void Storage() {
        U words[4]{},v=P(words),weak[2]{},head=P(weak);
        for (U release:{0x65a090,0x65ac80}) {
            Check(Call(0x65ac30,{0,0,0,0,5,v})&255);
            U begin=words[1];
            Check(words[3]==begin+40);
            std::memset(reinterpret_cast<void*>(begin),0,40);
            words[2]=begin+40;
            Word(head)=begin;
            Word(begin)=head;
            Call(0x65d370,{0,0,0,0,begin+16},{begin,begin+16});
            Check(Word(head)==begin+16 && Word(begin+20)==begin);
            Call(0x65a050,{0,begin});
            Word(begin)=0;
            Check(!Word(begin+20));
            Call(release,{0,0,0,0,v});
            Check(!Word(head) && !words[1]);
        }
        for (U variant:{0u,1u}) {
            words[1]=Call(variant?0x65d640:0x65c010,{0,8});
            U start=words[1],value=7,result{};
            words[3]=start+32;
            words[2]=Call(variant?0x65b3a0:0x65b200,{0,0,P(&value),0,5,start});
            Check(words[2]==start+20);
            value=9;
            Call(variant?0x65d610:0x65d500,{start+20,start+28,0,0,0,start+8});
            Call(variant?0x65d5f0:0x65d4e0,{start+8,start+16},{P(&value)});
            words[2]=start+28;
            Check(Word(start+8)==9 && Word(start+12)==9 && Word(start+24)==7);
            Call(variant?0x65c050:0x65bd20,{},{v,P(&result),start+4,start+12});
            Check(words[2]==start+20 && Word(start+4)==9 && Word(start+8)==7);
            Call(variant?0x65a6f0:0x65a600,{0,0,0,0,v});
            Check(!words[1]);
        }
    }
    static void Init() {
        taskcounts32::Prepare();Redirect();
        for (U f:{0x409980,0x409ab0,0x65b5e0,0x65b6d0,0x4fbff0,0x4ff250}) Call(f);
        Call(0xb5ec70);unit32::Register();Call(0x1069950);Call(0x1069ef0);
        for (U f:{0x406610,0x4067d0,0x406860,0x406ca0,0x4079c0,0x407fc0,0x408320,
                  0x4083b0,0x408860,0x408a30,0x409050,0x408bb0,0x40a1e0,
                  0x10985e0,0x10657f0,0x1065810,0x1065850,0x1065870,0x10658a0,0x10658e0,0x1065920,
                  0x1065940,0x1065970,0x10659b0,0x1065c60,0x1065e00,0x1065e20,0x1065e60,0x1065e90,
                  0x1065ed0,0x1066240,0x1066260,0x10662a0,0x10662b0,0x10663a0,0x10663c0,0x1066400,
                  0x1066420,0x1066460}) Call(f);
        unit32::RegisterUnits(false,false,false);
        for (U f:{0x51c3f0,0x51c5f0,0x1067040,0x1067060,0x10670a0,0x1067310,
                  0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,
                  0x106da80,0x106d900,0x106d920,0x106d940,0x106d980,0x106d9c0,0x106d9e0,0x106da20,
                  0x106da40,0xb661b0}) Call(f);
        base=bptest::Describe(0x15423f0,4);
        type=bptest::Describe(0x1542410,0x70);
        Construct(driver=bptest::Describe(0x1542434,0x20));
        Construct(repair=bptest::Describe(0x1542458,0x28));
        Check(Call(0x65b7f0)==driver);
        U slot{},store[3]{};
        Call(0x657600,{0,P(&slot)});
        Check(slot==0x1364d1c && Call(0x657610,{0,P(&slot)},{0})==P(&slot));
        Call(0x65a190,{0,0,0,0,P(store)});
        Call(0x6583b0,{P(store)});
        Check(!store[1]);
        Call(0x65d070,{},{0});
        Storage();
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x65b5e0) && !taskcounts32::Count(0x65b6d0));
        for (U t:{repair,driver,type,base}) bptest::ReleaseType(t);
        for (U f:{0x10a58d0,0x10a5870,0x10a5840,0x10a57e0,0x10a57b0,0x10a5780,0x10a5720,0x10a56c0}) Call(f);
        scripttask32::Finish();
    }
    static U Make(bool direct) {
        U result[6]{0,0,0,0,0,1};
        if (direct) Call(0x6585c0,{0,0,0,0,P(result)});
        else Call(0x6585b0,{},{0,0,0,P(result)});
        Check(result[4]==1 && result[1]==type && result[5]==1);
        U alias[2]{};
        Call(0x65d0a0,{result[0],0,0,0,P(alias)});
        Check(alias[0]==result[0] && alias[1]==type);
        return result[0];
    }
    template<class Archive> void Bind(Archive& a,bool reading,const Sample& s,U b) {
        cmdlist32::Bind(a,reading,u,Lookup(0x1541984));
        cmdlist32::Bind(a,reading,c,Lookup(0x1541ee4));
        cmdlist32::Bind(a,reading,P(bp),Lookup(0x1539c60));
        for (U i=0;i<s.Arms();++i) {
            arms[i]=0;
            if (s.Bit(10+i)) {
                U ref[2]{};
                Call(0x70e3d0,{},{P(ref)});
                cmdlist32::Bind(a,reading,arms[i]=ref[0],ref[1]);
            }
        }
        if (s.Mode()) cmdlist32::Bind(a,reading,b,type);
    }
    void Aliases(Writer& a,U b,const Sample& s) {
        // Use the standalone pointer operators. A repair task has a single
        // owner, so this one must be distinct from the vector's entries.
        U empty[2]{},t=s.Bit(30)?New(repair):0,arm=s.Arms()?arms[0]:0;
        if (t) { Word(t+0x20)=b;Word(t+0x1c)=0; }
        for (U f:{0x65d2b0,0x65dee0,0x65e8e0,0x65e8e0}) {
            U record[8]{};
            record[7]=b;
            Call(f,{0,0,0,0,0,P(&a)},{P(record)});
        }
        Call(0x65ec50,{P(&u),P(empty)},{P(&a)});
        Call(0x65ee50,{P(&u),P(empty),0,0,0,P(&a)});
        Call(0x65f130,{P(empty),u},{P(&a)});
        Call(0x65d0f0,{P(empty),t},{P(&a)});
        Call(0x65d120,{P(empty),arm},{P(&a)});
        if (t) Call(Word(repair+0x50),{},{t});
    }
    void Aliases(Reader& a,U b,const Sample& s) {
        U empty[2]{},p{};
        for (U f:{0x65d280,0x65deb0,0x65e8b0}) {
            U record[8]{};
            Call(f,{0,P(record),0,0,P(&a)});
            Check(record[7]==b);
        }
        Call(0x65ed40,{P(empty),P(&a),0,0,0,P(&p)});
        Check(p==b);
        for (int i=0;i<3;++i) {
            p=0;
            Call(0x65eb80,{P(empty),P(&a),0,0,0,P(&p)});
            Check(p==u);
        }
        Call(0x65d150,{P(empty),0,0,0,0,P(&a)},{P(&p)});
        Check(bool(p)==s.Bit(30));
        if (p) {
            Check(Word(p+0x20)==b);
            Call(Word(repair+0x50),{},{p});
        }
        Call(0x65d1c0,{P(empty),0,0,0,P(&a),P(&p)});
        Check(p==(s.Arms()?arms[0]:0));
    }
    void Save(FILE* file,const Sample& s) {
        Writer a(file);
        U b=Make(s.Mode()==3);
        Bind(a,false,s,b);
        if (s.Bit(0)) Word(b+4)=u;
        Byte(b+8)=s.Bit(1);Byte(b+9)=s.Bit(2);
        float pos[]{s.Coord(0),s.Coord(1),s.Coord(2)};
        std::memcpy(reinterpret_cast<void*>(b+12),pos,sizeof pos);
        if (s.Site()) {
            U cell=3|(7<<16);
            Call(0x658000,{0,b},{P(&cell),P(bp)});
        }
        if (s.Command()) Call(0x657d40,{0,b},{c,~0u});
        Byte(b+10)=0;
        for (U i=0;i<s.Arms();++i) Call(0x65a790,{0,0,b+0x48,0,0,P(arms+i)});
        for (U i=0;i<s.Repairs();++i) {
            U t=0;
            if (s.Bit(15+i)) {
                t=New(repair);
                Word(t+0x1c)=s.Bit(i)?u:0;
                Word(t+0x20)=s.Bit(5+i)?b:0;
                Byte(t+0x24)=s.Bit(25+i);
                if (s.Bit(20+i)) {
                    U thread=Call(0x408e30,{0,0,0,0,t,b+0x24},{0});
                    if (s.Bit(i+1)) Call(0x4087f0,{thread});
                }
            }
            Call(0x65a6a0,{0,0,b+0x38,0,0,P(&t)});
        }
        if (s.Driver()) {
            U task=New(driver);
            Word(task+0x1c)=b;
            U thread=Call(0x408e30,{0,0,0,0,task,b+0x24},{1});
            Call(0x4075c0,{b+0x58,thread});
        }
        if (!s.Mode()) {
            U ref[]{b,type},empty[2]{};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(empty)});
        } else if (s.Mode()==1) a.Write(type,reinterpret_cast<void*>(b));
        else if (s.Mode()==2) Call(0x658650,{},{P(&a),b,0,0});
        else Call(0x65e6e0,{P(&a)},{b});
        Aliases(a,b,s);
        Call(0x65d070,{},{b});
        Check(!Word(c+4) && Word(c+0x104)==Word(c+0x100));
    }
    void Load(FILE* file,const Sample& s) {
        Reader a(file);
        U b=s.Mode()?Make(false):0;
        Bind(a,true,s,b);
        if (s.Command()) {
            Word(c+0x104)=c+0x114;
            Word(c+0x110)=u+8;
        }
        if (!s.Mode()) {
            U empty[2]{};
            auto info=Call(0xb66610,{},{P(&a),P(empty)});
            Check(info && Word(info+4)==type);
            Word(info+0x10)=2;
            b=Word(info);
        } else {
            Byte(b+10)=0;
            if (s.Mode()==3) {
                U empty{};
                for (U i=0;i<count+2;++i) {
                    Call(0x65a6a0,{0,0,b+0x38,0,0,P(&empty)});
                    Call(0x65a790,{0,0,b+0x48,0,0,P(&empty)});
                }
            }
            if (s.Mode()==1) a.Read(type,reinterpret_cast<void*>(b));
            else if (s.Mode()==2) Call(0x658640,{},{P(&a),b,0,0});
            else Call(0x65e560,{P(&a)},{b});
        }
        Aliases(a,b,s);
        Show(Word(b+4)==u); Show(Byte(b+8)); Show(Byte(b+9)); Show(Byte(b+10));
        float pos[]{s.Coord(0),s.Coord(1),s.Coord(2)};
        Check(Byte(b+10) && !std::memcmp(reinterpret_cast<void*>(b+12),pos,sizeof pos));
        Show(Word(b+0x20));Show((Word(b+0x68)-Word(b+0x64))/8);
        if (s.Site()) {
            U node=Word(Word(b+0x1c));
            Check(Word(node+12)==30007 && Word(node+16)==P(bp));
        }
        if (s.Command()) Check(Word(Word(b+0x64))==c+4);
        Show((Word(b+0x40)-Word(b+0x3c))/4); Show((Word(b+0x50)-Word(b+0x4c))/4);
        for (U i=0;i<s.Arms();++i) {
            U arm=Word(Word(b+0x4c)+4*i);
            Check(arm==arms[i]);
            Show(bool(arm));
        }
        for (U p=Word(b+0x3c);p!=Word(b+0x40);p+=4) {
            U t=Word(p);
            Show(bool(t));
            if (!t) continue;
            Show(Word(t+0x1c)==u);Show(Word(t+0x20)==b);Show(Byte(t+0x24));
            U thread=Word(t+12);
            Show(bool(thread));
            if (thread) {
                Check(Word(thread+12)==b+0x24 && Word(thread+16)==t && !Byte(t+20));
                Show(Byte(thread+24));
            }
        }
        U head=Word(b+0x58);
        Show(bool(head));
        if (head) {
            U task=Word(head+8);
            Check(Word(head+4)==b+0x24 && Byte(task+20) && Word(task+0x1c)==b);
        }
        Call(0x65d070,{},{b});
        Check(!Word(c+4) && Word(c+0x104)==Word(c+0x100));
    }
};
} // namespace builderser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return builderser::Run<builderser::Original>(argc,argv,"builderser32.tmp");
}
