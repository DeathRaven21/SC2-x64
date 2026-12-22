#include "position_archive.h"
#include "../aiglobal_fixture.h"

namespace aiglobal {
using namespace bvser32;
using platoon32archive::Byte;
using cmdlist32::Bind;
static U global,positions,position,expansions,weakPlatoons,weakUnits,weakPlatoon,ptrs,groupPtr,armyPtr;
struct Point { float x,y,z; };
struct Original {
    squad32::References refs;
    squad32::Platoon groups[4];
    U armies[2][0x320/4]{{0x137c9bc},{0x137c9bc}};
    static void Register() {
        position32archive::Register();
        squad32::CheckHelper(0x18e95dc,0x93f320,0x93f330,0x93f350,0x93fb80,0x93f380,0x93f3b0);
        squad32::CheckHelper(0x18e9654,0x93f560,0x93f570,0x93f580,0x940660,0x93f5b0,0x93f5e0);
        for (U f:{0x107ffc0,0x1084af0,0x1084b10,0x1084b50,0x1084b70,0x1084bb0,
                  0x1084bd0,0x1084bf0,0x1084c10,0x1084c30,0xb661b0}) Call(f);
        global=bptest::Describe(0x155d140,0xb0);
        position=bptest::Describe(0x1565d7c,0x24);
        positions=bptest::Describe(0x1565df8,16);
        weakPlatoon=bptest::Describe(0x1565da8,8);
        weakPlatoons=bptest::Describe(0x1565e68,16);
        weakUnits=bptest::Describe(0x1565ee0,16);
        expansions=bptest::Describe(0x155d1a8,16);
        ptrs=bptest::Describe(0x1565f50,16);
        groupPtr=bptest::Describe(0x1565dd8,4);
        armyPtr=bptest::Describe(0x155d16c,4);
        Require(Call(0x93e000)==global && Word(global+28)==0x93f560 && Word(global+20)==0x93f570);
        Require(Call(0x947400)==positions && Call(0x947420)==expansions);
        Require(Call(0x947440)==weakPlatoons && Call(0x947460)==weakUnits);
        Require(Call(0x941620)==groupPtr && Call(0x882670)==armyPtr);
        bptest::Constructors(global);
    }
    static void Finish() {
        for (U t:{ptrs,weakUnits,weakPlatoons,weakPlatoon,positions,position,global,expansions,armyPtr,groupPtr})
            bptest::ReleaseType(t);
        for (U f:{0x10b7a20,0x10b7a80,0x10b7ae0,0x10b7b40,0x10b7ba0,0x10b7870,
                  0x10b7810,0x10b77e0,0x10b7780,0x10b78a0,0x10b78d0,0x10b7900,0x10b7930,0x10b7960,
                  0x10b79f0,0x10b7990,0x10b1f00,0x10b2020,0x10b1f90,0x10b21d0}) Call(f);
        position32archive::Finish();
    }
    static void Null(U t) {
        U slot[2]{},ref[]{P(slot),t};
        reftest::Text lexical;
        Call(Slot(t,4),{0,t},{P(&lexical),P(ref)});
        Require(!std::strcmp(reftest::Data(lexical),"NULL"));
    }
    static void Pointer(U t,U target,U type) {
        U idx=Call(Slot(t,7),{0,t});
        Require(idx && idx==Call(Slot(t,6),{0,t}));
        Null(t);
        U value=0,tracked[]{target,type,0,0,2},ref[]{P(&value),t},copy[2]{};
        Require(!Call(Slot(idx,1),{0,idx},{P(&value)}));
        Call(Slot(idx,3),{0,idx},{P(&value),P(tracked)});
        Require(value==target && Call(Slot(idx,1),{0,idx},{P(&value)})==1);
        Call(Slot(idx,0),{0,idx},{P(copy),P(&value),0});
        Require(copy[0]==target && copy[1]==type);
        U room=0;
        Call(Word(t+0x54),{},{P(copy),P(&room)});
        Require(copy[0]==P(&room) && copy[1]==t);
        Call(Word(t+0x58),{},{P(copy),P(&room),P(ref)});
        Require(copy[0]==P(&room) && room==value);
        Call(Word(t+0x4c),{},{P(copy),P(ref)});
        Require(copy[1]==t && Word(copy[0])==value);
        Call(Word(t+0x50),{},{copy[0]});
        Call(Word(t+0x48),{},{P(copy)});
        Require(copy[0] && copy[1]==t);
        Call(Word(t+0x50),{},{copy[0]});
    }
    template<class F> static void Items(U p,U list,U item,U n,bool read,F visit,bool lexical=true) {
        U index=Call(Slot(list,6),{0,list});
        if (!read) {
            Call(Slot(index,2),{0,index},{p,n+2});
            Call(Slot(index,2),{0,index},{p,n});
            if (lexical) bptest::Lexical(list,p);
        }
        Require(Call(Slot(index,1),{0,index},{p})==n);
        for (U i=0;i<n;++i) {
            U ref[2]{};
            Call(Slot(index,0),{0,index},{P(ref),p,i});
            Require(ref[0]==Word(p+4)+Word(item+8)*i && ref[1]==item);
            U wrapper=list==positions?0x943ac0:list==weakPlatoons?0x943b00:
                      list==weakUnits?0x943b30:list==ptrs?0x943b60:0;
            if (wrapper) {
                U copy[2]{};
                Require(Call(wrapper,{ref[0],0,0,0,P(copy)})==P(copy));
                Require(copy[0]==ref[0] && copy[1]==ref[1]);
            }
            visit(ref[0],i);
        }
    }
    void Fields(U p,U extra,Sample d,bool read) {
        auto slot=[&](U off,U expected) {
            if (read) Require(Word(p+off)==expected);
            else Word(p+off)=expected;
        };
        auto flag=[&](U off,bool expected) {
            if (read) Require(Byte(p+off)==expected);
            else Byte(p+off)=expected;
        };
        slot(8,d.Flag(8)?P(&refs.sim):0);
        flag(0xc,d.Flag(0));
        slot(0x38,d.Number(0));
        slot(0x3c,d.Number(1));
        slot(0x50,d.Number(2));
        slot(0x84,d.Number(3));
        slot(0xa4,d.Number(4));
        for (U n=0;n<4;++n) flag(0xa8+n,d.Flag(n+1));
        if (read) Require(Word(p+0x1c)-Word(p+0x18)==4*d.Waiting());
        for (U i=0;i<d.Waiting();++i) {
            auto e=refs.units[i].Entity();
            if (read) Require(Word(Word(p+0x18)+i*4)==e);
            else {
                Word(Word(p+0x1c))=e;
                Word(p+0x1c)+=4;
            }
        }
        auto points=[&](U at,U n,U start) {
            Items(at,position32archive::vectorType,position32archive::pointType,n,read,
                [&](U q,U j){ d.Point(*reinterpret_cast<Point*>(q),start+j,read); },false);
        };
        Items(p+0x54,positions,position,d.Count(1),read,[&](U at,U j) {
            d.Point(*reinterpret_cast<Point*>(at),j,read);
            slot(at+0x1c-p,d.Number(j+3));
            slot(at+0x20-p,d.Number(j+8));
            points(at+12,d.Count(j+2),j*7);
        });
        points(p+0x64,d.Count(0),6);
        Items(p+0x74,expansions,armyPtr,d.Count(3),read,[&](U at,U j) {
            slot(at-p,d.Army(j)<2?P(armies[d.Army(j)]):0);
        });
        Items(p+0x94,weakPlatoons,weakPlatoon,d.Count(4),read,[&](U at,U j) {
            U g=d.Index(j)<4?groups[d.Index(j)].p:0;
            if (read) Require(Word(at)==(g?g+4:0));
            else Call(0x93f990,{at,g});
            U index=Call(Slot(weakPlatoon,7),{0,weakPlatoon});
            Require(index==Call(Slot(weakPlatoon,6),{0,weakPlatoon}));
            Require(Call(Slot(index,1),{0,index},{at})==U(bool(g)));
            U ref[2]{};
            Call(Slot(index,0),{0,index},{P(ref),at,0});
            Require(ref[0]==g && ref[1]==platoon32archive::group);
        });
        Items(p+0x40,weakUnits,Lookup(0x153fe38),d.Count(5),read,[&](U at,U j) {
            U k=d.Index(j+1),o=k<4?refs.units[k].Obj():0;
            if (read) Require(Word(at)==(o?o+4:0));
            else Call(0x65a020,{at,o});
        });
        Items(extra,ptrs,groupPtr,d.Count(6),read,[&](U at,U j){
            slot(at-p,d.Index(j)<4?groups[d.Index(j)].p:0);
        });
    }
    template<class A> void Transfer(A& a,Sample d,bool read) {
        refs.Bind(P(&a),read);
        if (!d.k) {
            Pointer(groupPtr,groups[1].p,platoon32archive::group);
            Pointer(armyPtr,P(armies[0]),platoon32archive::armyType);
            for (U obj:{P(armies[0]),0u}) {
                U out[2]{},direct[2]{};
                Call(0x63cd30,{},{P(direct),obj});
                Require(Call(0x886af0,{obj,0,0,0,P(out)})==P(out));
                Require(out[0]==obj && out[0]==direct[0] && out[1]==direct[1]);
            }
            Null(weakPlatoon);
        }
        for (auto& g:groups) Bind(a,read,g.p,platoon32archive::group);
        for (auto& b:armies) Bind(a,read,P(b),platoon32archive::armyType);
        U p=0,ref[2]{},extra[4]{},owner[2]{};
        if (!read || d.Mode()) {
            Call(0x942870,{},{P(ref)});
            p=ref[0];
            Require(p && ref[1]==global && Word(p)==0x138ad94);
            if (!read) Fields(p,P(extra),d,false);
            Call(0x93f990,{p+0x88,groups[3].p});
            Word(p+0x90)=read?33:88;
        }
        switch (d.Mode()) {
        case 0:
            if (!(d.k%8)) {
                if (read) {
                    Require(Call(0x88fc40,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a) && p);
                    U empty=p;
                    Require(Call(0x88fc40,{P(owner),0,0,0,0,P(&a)},{P(&empty)})==P(&a) && !empty);
                } else {
                    Require(Call(0x890b40,{},{P(ref)})==p);
                    Require(Call(0x88fcb0,{P(owner),p},{P(&a)})==P(&a));
                    Require(Call(0x88fcb0,{P(owner),0},{P(&a)})==P(&a));
                }
            } else if (read) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Require(Word(info) && Word(info+4)==global);
                Word(info+16)=2;
                p=Word(info);
            } else Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            break;
        case 1:
            if (read) Call(0xb66560,{global,0,0,0,P(&a)},{p,0});
            else Call(0xb66df0,{P(&a),0,0,0,global},{p,0});
            break;
        case 2: Call(read?0x93f560:0x93f570,{},{P(&a),p,1,0}); break;
        case 3: Call(read?0x9462e0:0x9464d0,{P(&a)},{p}); break;
        }
        if (read) {
            Call(0xb66560,{ptrs,0,0,0,P(&a)},{P(extra),0});
            if (d.Mode()) Require(Word(p+0x90)==33 && Word(p+0x88)==groups[3].p+4);
            else Require(!Word(p+0x88));
            Fields(p,P(extra),d,true);
        } else Call(0xb66df0,{P(&a),0,0,0,ptrs},{P(extra),0});
        U i=0;
        for (U off:{0x54,0x74,0x94,0x40}) {
            if (d.k%2) {
                U fn=(read?0x946c50:0x946d50)+0x40*i;
                Require(Call(fn,{P(&a),0,0,0,0,P(&a)},{p+off,P(owner)})==P(&a));
            } else if (read) Call(0x947240+0x70*i,{0,0,0,0,P(&a)},{p+off,P(owner)});
            else Call(0x947270+0x70*i,{},{P(&a),p+off,P(owner)});
            ++i;
        }
        if (read) Fields(p,P(extra),d,true);
        U item[9]{};
        auto& center=*reinterpret_cast<Point*>(item);
        if (!read) d.Point(center,74,false);
        if (d.k%2) Call(read?0x93f320:0x93f330,{},{P(&a),P(item),0,0});
        else if (read) Call(0x943900,{P(item),P(&a)});
        else Call(0x9439a0,{0,0,0,0,0,P(&a)},{P(item)});
        if (read) d.Point(center,74,true);
        Call(0x9428f0,{},{p});
        if (extra[1]) Call(0xbbc8a0,{},{extra[1]});
        for (auto& u:refs.units) Require(!Word(u.Obj()+4));
        for (auto& g:groups) Require(!Word(g.p+4));
    }
    void Write(FILE* file,U k) { Writer a(file); Transfer(a,{k},false); }
    void Read(FILE* file,U k) { Reader a(file); Transfer(a,{k},true); }
};
} // namespace aiglobal

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<aiglobal::Original>(argc>1?std::atoi(argv[1]):512,"aiglobal32.tmp");
}