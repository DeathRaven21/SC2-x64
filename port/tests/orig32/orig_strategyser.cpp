#include "strategy_manager.h"
#include "../strategyser_fixture.h"

namespace strategyser {
using namespace strategy32;
using namespace strategy32::strategy;
using rootplan32::Stage;
using triggers::Byte;
struct Original {
    U brain=brain32archive::Create();
    U bp[0xc8/4]{0x13551e4};
    ~Original() { Call(0x637f00,{},{brain}); }
    static void CheckType(U p) {
        bptest::CheckObject(p,manager);
        U ref[2]{};
        Call(0x96c420,{p,0,0,0,P(ref)});
        Require(ref[0]==p && ref[1]==manager && Call(0x63c430,{},{P(ref)})==p);
        Require(Slot(p+0x34,0)==0x976ac0 && Slot(p+0x34,1)==0x9607f0);
    }
    static void Register() {
        condition32::RegisterTasks();
        strategy::Register();
        bptest::Describe(0x153faf0,0xfc);
        Require(Call(0x974870)==intels);
        Require(Call(0x6309e0)==manager && Call(0x95e490)==manager);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(manager);
        Call(0x967a40,{0,0,0,0,P(temp)});
        Require(temp[3]==2);
        Call(0x967a00,{0,0,0,0,P(temp)});
        bptest::ReleaseType(manager);
        for (U f:{0x967af0,0x96c410}) {
            U p=New(f);
            CheckType(p);
            Hints(p);
            Drop(p);
        }
    }
    static void Finish() {
        for (U f:{0x409980,0x409ab0,0x632a40}) Require(!Word(Call(f)+0x24));
        strategy::Finish();
        condition32::FinishTasks();
    }
    static U& Base(U p,const std::string& s) {
        stats32::Text text{};
        stats32::Init(text,"");
        squad32::Text(P(&text),s);
        U result=Call(0x972590,{0,P(&text)},{p+0x54});
        stats32::Take(text);
        return Word(result);
    }
    static void Hints(U p) {
        U nodes[10]{Word(p+0x58)},size=0;
        for (auto h:inserts) {
            struct Entry { stats32::Text key; U base; } value{};
            stats32::Init(value.key,"");
            squad32::Text(P(&value.key),h.Name());
            U result=0;
            Require(Call(0x9727d0,{p+0x54,0,0,0,P(&result)},{nodes[h.before],P(&value)})==P(&result));
            stats32::Take(value.key);
            Require(result && result!=nodes[0] && P(&Base(p,h.Name()))==result+0x28);
            if (nodes[h.key]) Require(nodes[h.key]==result);
            else { nodes[h.key]=result; ++size; }
            Require(Word(p+0x5c)==size);
            U current=nodes[0];
            for (U j=9;j>0;--j) if (nodes[j]) {
                Call(0x9248b0,{0,0,P(&current)});
                Require(current==nodes[j]);
            }
        }
    }
    static U& At(U p,U offset) { return Word(p+offset); }
    static Point& Position(U p) { return *reinterpret_cast<Point*>(p); }
    static Vector<Intel>& Scouts(U p) { return *reinterpret_cast<Vector<Intel>*>(p+0x90); }
    static Vector<Eval>& Targets(U p) { return *reinterpret_cast<Vector<Eval>*>(p+0xc4); }
    void Fill(U p,Stage& stage,Plan d) {
        At(p,0x4c)=brain;
        Word(Call(0x408e30,{0,0,0,0,p+0x34,P(&stage)},{0})+20)=U(d.Delay());
        At(p,0x50)=d.HasPlan()?P(bp):0;
        for (U j=0;j<d.NumBases();++j) Base(p,d.Name(j))=0;
        if (d.Events()) {
            U e=At(p,0x60)=triggers::Create(0x936600,triggers::manager);
            At(e,0x18)=brain;
            At(e,0x54)=205+d.i;
            for (U offset:{0x1c,0x20,0x50,0x58}) At(e,offset)=0;
            Word(Call(0x408e30,{0,0,0,0,e,P(&stage)},{0})+20)=U(d.Delay()+2);
        }
        auto& points=*reinterpret_cast<Vector<U>*>(p+0x64);
        points.Resize(links,d.NumPoints());
        for (U j=0;j<d.NumPoints();++j) {
            auto* record=strategy32::Create();
            record->pos=d.Position<Point>(j);
            record->occupied=d.Flag(j);
            points.At(links,ptr,j)=P(record);
        }
        if (d.Cells()) At(p,0x7c)=resources::Create();
        auto* file=std::tmpfile();
        Require(file);
        d.Maps().Fill(file);
        {
            Reader a(file);
            Call(0x9227a0,{},{P(&a),p+0xe0,1,0});
            Call(0x969a40,{},{P(&a),p+0x80,1,0});
        }
        std::fclose(file);
        // Pass the original by-value, small string "unit" to AddInstance.
        Call(0x961ad0,{0,0,0,0,0,p},{0,0x74696e75,0,0,0,4,15});
        At(p,0x8c)=d.Expansions();
        Scouts(p).Resize(intels,d.Points().IntelCount());
        for (U j=0;j<d.Points().IntelCount();++j) d.Points().FillIntel(Scouts(p).At(intels,intel,j),j);
        At(p,0xa0)=U(d.Countdown(1));
        At(p,0xa4)=U(d.Countdown(2));
        At(p,0xa8)=U(d.Countdown(3));
        if (d.Team()) {
            auto* team=teams::Create();
            At(p,0x74)=P(team);
            team->leader=d.i+12;
            team->target=d.i+10;
        }
        At(p,0xb0)=d.Flag(2);
        Byte(p+0xb4)=d.Flag(3);
        At(p,0xac)=U(d.Countdown(4));
        Position(p+0xb8)=d.Position<Point>(17);
        Targets(p).Resize(evals,d.Points().Count());
        for (U j=0;j<d.Points().Count();++j) d.Points().Fill(Targets(p).At(evals,eval,j),j);
        Position(p+0xd4)=d.Position<Point>(19);
        Byte(p+0xec)=d.Flag(4);
        At(p,0xf0)=U(d.Countdown(5));
        At(p,0xf4)=U(d.Countdown(6));
        Byte(p+0xf8)=d.Flag(5);
    }
    template<class Map> void CheckMap(U address,const Map& expected,U next) {
        Require(Word(address+8)==expected.size());
        U node=Word(Word(address+4));
        for (auto& x:expected) {
            auto& key=*reinterpret_cast<reftest::Text*>(node+12);
            Require(std::string(reftest::Data(key),key.size)==x.first);
            Require(*reinterpret_cast<const typename Map::mapped_type*>(node+40)==x.second);
            Call(next,{0,0,P(&node)});
        }
        Require(node==Word(address+4));
    }
    void Verify(U p,Stage& stage,Plan d,U* alias) {
        CheckType(p);
        auto check=[&](U actor,int delay) {
            U t=Word(actor+12);
            Require(t && Word(t+16)==actor && !Byte(actor+20) && Word(t+12)==P(&stage) && Word(t+20)==U(delay));
        };
        Require(At(p,0x4c)==brain && At(p,0x50)==(d.HasPlan()?P(bp):0));
        check(p+0x34,d.Delay());
        Require(At(p,0x5c)==d.NumBases()+U(!d.Owned()));
        for (U j=0;j<d.NumBases();++j) Require(!Base(p,d.Name(j)));
        U e=At(p,0x60);
        Require(bool(e)==d.Events());
        if (e) {
            Require(At(e,0x18)==brain && At(e,0x54)==205+d.i);
            check(e,d.Delay()+2);
        }
        auto& points=*reinterpret_cast<Vector<U>*>(p+0x64);
        points.CheckSize(links,d.NumPoints());
        for (U j=0;j<d.NumPoints();++j) {
            auto* record=reinterpret_cast<Defense*>(points.At(links,ptr,j));
            d.CheckPos(record->pos,j);
            Require((record->occupied&255)==U(d.Flag(j)));
        }
        Require(bool(At(p,0x7c))==d.Cells() && At(p,0x8c)==d.Expansions());
        CheckMap(p+0x80,d.Maps().Seed<strategymaps::Flags>(nullptr,true),0x93a7c0);
        Scouts(p).CheckSize(intels,d.Points().IntelCount());
        for (U j=0;j<d.Points().IntelCount();++j) d.Points().CheckIntel(Scouts(p).At(intels,intel,j),j);
        Require(At(p,0xa0)==U(d.Countdown(1)) && At(p,0xa4)==U(d.Version()?d.Countdown(2):101));
        Require(At(p,0xa8)==U(d.Version()?d.Countdown(3):102));
        Require(bool(alias[0])==d.Team() && At(p,0x74)==(d.Version()?alias[0]:0));
        if (alias[0]) {
            Require(Word(alias[0]+16)==d.i+12 && Word(alias[0]+20)==d.i+10);
            if (d.Version()) Require(At(p,0x78)==alias[1]);
        }
        Require(At(p,0xb0)==U(d.Version()>1?d.Flag(2):true));
        Require(Byte(p+0xb4)==(d.Version()>1?d.Flag(3):false));
        Require(At(p,0xac)==U(d.Countdown(4)));
        d.CheckPos(Position(p+0xb8),17);
        Targets(p).CheckSize(evals,d.Points().Count());
        for (U j=0;j<d.Points().Count();++j) d.Points().Check(Targets(p).At(evals,eval,j),j);
        d.CheckPos(Position(p+0xd4),19);
        auto expected=d.Maps().Seed<strategymaps::Counts>(nullptr,false);
        expected.emplace("unit",1);
        CheckMap(p+0xe0,expected,0x9243c0);
        Call(0x961b50,{0,0,0,0,0,p},{0,0x74696e75,0,0,0,4,15});
        expected.at("unit")=0;
        CheckMap(p+0xe0,expected,0x9243c0);
        Require(Byte(p+0xec)==d.Flag(4) && At(p,0xf0)==U(d.Countdown(5)));
        Require(At(p,0xf4)==U(d.Countdown(6)) && Byte(p+0xf8)==d.Flag(5));
    }
    template<class A> void Transfer(A& a,U& p,Stage& stage,Plan d,bool read) {
        cmdlist32::Bind(a,read,P(&stage),rootplan32::stageType);
        cmdlist32::Bind(a,read,brain,brain32archive::type);
        cmdlist32::Bind(a,read,P(bp),archetype);
        if (!d.Owned()) cmdlist32::Bind(a,read,p,manager);
        auto field=[&](U type,U slot) {
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{slot,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{slot,0});
        };
        if (d.StageFirst()) field(rootplan32::stageType,P(&stage));
        if (d.Owned()) {
            U owner[2]{};
            if (read) Call(0x63bb80,{P(owner),0,0,0,0,P(&a)},{P(&p)});
            else Call(0x63be80,{P(owner),p},{P(&a)});
        } else if (d.Mode()<4) field(manager,p);
        else if (d.Mode()<6) Call(read?0x967b80:0x967ba0,{},{P(&a),p,d.Version(),0});
        else if (d.Mode()<8) Call(read?0x96c450:0x96c460,{d.Version(),P(&a)},{p});
        else Call(read?0x971070:0x9719c0,{},{p,P(&a),d.Version()});
        if (!d.StageFirst()) field(rootplan32::stageType,P(&stage));
    }
    void Write(FILE* f,U i) {
        Plan d{i};
        U p=New();
        Stage stage;
        Fill(p,stage,d);
        {
            Writer a(f);
            Transfer(a,p,stage,d,false);
            U owner[2]{};
            U e=0;
            if (i&1) {
                e=triggers::Create(0x936600,triggers::manager);
                for (U offset:{0x1c,0x20,0x50,0x58}) At(e,offset)=0;
                At(e,0x18)=brain;
                At(e,0x54)=107+i;
            }
            Defense* record=(i&2)?strategy32::Create():nullptr;
            if (record) { record->pos=d.Position<Point>(22); record->occupied=0; }
            Call(0x9741d0,{P(owner),0},{P(&a)});
            Call(0x974230,{P(owner),e},{P(&a)});
            Call(0x974260,{P(owner),P(record)},{P(&a)});
            if (i%3==0) Call(0x974200,{p+0x50,P(&a)},{P(owner)});
            else if (i%3==1) Call(0x974630,{p+0x50,0,0,0,0,P(&a)},{P(owner)});
            else Call(0x975ab0,{At(p,0x50),P(&a)},{P(owner)});
            if (record) Delete(record);
            if (e) triggers::Destroy(e);
            Intel scout{};
            d.Points().FillIntel(scout,21);
            if (i&1) Require(Call(0x975c60,{p+0x74,P(owner)},{P(&a)})==P(&a));
            else Call(0x974750,{p+0x74,P(owner),0,0,0,P(&a)});
            Call(0x96d140,{},{P(&a),P(&scout),P(owner)});
            if (i&1) {
                Regs w{};
                w.edi=P(&a);
                Call(0x974340,w,{p+0xb0,P(owner)});
                Call(0x9742d0,w,{p+0x90,P(owner)});
                Call(0x974380,w,{p+0xc4,P(owner)});
            } else {
                Call(0x9747a0,{},{P(&a),p+0xb0,P(owner)});
                Call(0x974700,{},{P(&a),p+0x90,P(owner)});
                Call(0x974810,{},{P(&a),p+0xc4,P(owner)});
            }
        }
        auto* team=reinterpret_cast<teams::Team*>(At(p,0x74));
        stage.Destroy();
        Drop(p);
        if (team) teams::Delete(team);
    }
    void Read(FILE* f,U i) {
        Plan d{i};
        Stage stage;
        U p=0,alias[2]{};
        if (!d.Owned()) {
            p=New();
            Base(p,"keep")=0;
            At(p,0xa4)=101;
            At(p,0xa8)=102;
            At(p,0xb0)=1;
            Byte(p+0xb4)=0;
        }
        {
            Reader a(f);
            Transfer(a,p,stage,d,true);
            U owner[2]{},target=0;
            U base=1,e=0,point=0,plan=0;
            Regs owned{}; owned.eax=P(owner); owned.edi=P(&a);
            Call(0x973f60,owned,{P(&base)});
            Call(0x973fe0,owned,{P(&e)});
            Call(0x974050,owned,{P(&point)});
            Call(i%3==0?0x973fd0:(i%3==1?0x974620:0x975a50),{P(owner),P(&a),0,0,P(&a),P(&plan)});
            Require(!base && bool(e)==bool(i&1) && bool(point)==bool(i&2));
            Require(plan==At(p,0x50));
            if (e) {
                Require(At(e,0x54)==107+i && At(e,0x18)==brain);
                triggers::Destroy(e);
            }
            if (point) {
                d.CheckPos(reinterpret_cast<Defense*>(point)->pos,22);
                Delete(reinterpret_cast<Defense*>(point));
            }
            Intel scout{};
            List<Intel> reports;
            List<Eval> attacks;
            Call(0x974740,{P(owner),P(alias)},{P(&a)});
            Call(0x96d110,{0,0,0,0,P(&a)},{P(&scout),P(owner)});
            if (i&1) {
                Call(0x974150,{P(&a)},{P(&target),P(owner)});
                Call(0x974100,{P(&a)},{reports.Addr(),P(owner)});
                Call(0x974190,{P(&a)},{attacks.Addr(),P(owner)});
            } else {
                Regs r{};
                r.esi=P(&a);
                Call(0x974770,r,{P(&target),P(owner)});
                Call(0x9746d0,r,{reports.Addr(),P(owner)});
                Call(0x9747e0,r,{attacks.Addr(),P(owner)});
            }
            d.Points().CheckIntel(scout,21);
            Require(target==U(d.Flag(2)));
            reports.CheckSize(intels,d.Points().IntelCount());
            attacks.CheckSize(evals,d.Points().Count());
            for (U j=0;j<d.Points().IntelCount();++j) d.Points().CheckIntel(reports.At(intels,intel,j),j);
            for (U j=0;j<d.Points().Count();++j) d.Points().Check(attacks.At(evals,eval,j),j);
        }
        Verify(p,stage,d,alias);
        U thread=At(p,0x40),event=At(p,0x60),eventThread=event?Word(event+12):0;
        Drop(p);
        Require(!Word(thread+16) && (!eventThread || !Word(eventThread+16)));
        U temporary[2]{};
        U ptr=alias[0],control=alias[1];
        Call(0x975d00,{P(alias),P(temporary)});
        Require(!alias[0] && !alias[1] && Call(0x975cf0,{P(temporary)})==ptr && temporary[1]==control);
        Call(0x975d00,{P(temporary),P(temporary)});
        Call(0x975d00,{P(temporary),P(alias)});
        Require(Call(0x975cf0,{P(alias)})==ptr && alias[1]==control);
        if (alias[0]) Require(Word(alias[0]+16)==i+12);
        Call(0x975c90,{P(alias)});
    }
};
} // namespace strategyser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<strategyser::Original>(argc>1 ? std::atoi(argv[1]):512,"strategyser32.tmp");
}
