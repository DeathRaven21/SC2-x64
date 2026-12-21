#include "sti_unit_constant.h"
#include "blueprint_types.h"
#include "../armystatarchive_fixture.h"

namespace armyarchive {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;

struct Stats {
    U data[11]{};
    explicit Stats(U brain=0) { Check(Call(0x80ae40,{},{P(data),brain})==P(data)); }
    ~Stats() { Call(0x818ae0,{},{P(data)}); }
    Stats(const Stats&)=delete;
};
struct Tree {
    U data[4]{};
    Tree() { Check(Call(0x811880,{0,0,0,0,P(data)})==P(data)); }
    ~Tree() { Call(0x80aed0,{0,0,0,0,P(data)}); }
    Tree(const Tree&)=delete;
};
struct Original : unit32::Setup {
    unit32::AttributesSetup attrs{*this};
    // Only the RTTI identity is used. Archive pointer slots are pre-bound.
    U owner[0xf8/4]{0x1362c30};
    U stats,base,trigger,condition,seq,byBlueprint,cache,list,shared,item,ptr;

    Original() {
        stats32::PrepareValues(true);
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        for (U fn:{0xb5ec70,0x1066240,0x106ca90,0x41bfa0,0x41d380,0x41c270,0x41d3e0,0x41c4e0,0x41d060,
                   0x107dea0,0x107dec0,0x107df00,0x107df20,0x107df60,0x107df80,0x107dfc0,0x107dfe0,
                   0x107e040,0x107e060,0x107e090,0x107e0d0,0x107e110,0x107e130,0x107e150,
                   0x107e170,0x107e190,0x107e1b0,0xb661b0}) Call(fn);
        condition=bptest::Describe(0x1559e40,56);
        seq=bptest::Describe(0x1559ed4,16);
        trigger=bptest::Describe(0x1559e60,160);
        shared=bptest::Describe(0x1559ea0,8);
        item=bptest::Describe(0x1541930,180);
        byBlueprint=bptest::Describe(0x1559f08,12);
        base=bptest::Describe(0x1558b54,16);
        cache=bptest::Describe(0x1559f98,12);
        ptr=bptest::Describe(0x1559e7c,4);
        list=bptest::Describe(0x155a0c8,12);
        stats=bptest::Describe(0x1558e84,44);
        Check(Word(stats+16)==0x8253a0 && Word(stats+24)==0x825570 && Word(base+24)==0x827960);
        Check(Call(0x82c500)==byBlueprint && Call(0x82c520)==cache && Call(0x82c540)==list);
        Check(Call(0x82bc90)==seq && Call(0x82bcb0)==seq && Call(0x82a770)==base);
        for (U dtor:{0x821c60,0x821ea0,0x8222b0,0x825320,0x82a360,0x82a3a0,0x82a3e0,
                     0x82a420,0x82a460,0x82a4a0}) {
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});
            Call(dtor,{0,0,0,0,P(tmp)});
            Check(tmp[0]==0x131f4a4);
        }
        U slots[26]{};
        auto checkSlots=[&](U t) {
            for (U off:{0x48,0x50,0x54,0x5c}) Check(slots[off/4]==Word(t+off));
        };
        for (U t:{trigger,item}) {
            Call(t==trigger?0x825e00:0x8262b0,{P(slots)});
            checkSlots(t);
            std::memset(slots,0,sizeof slots);
            Call(t==trigger?0x827290:0x827450,{P(slots)});
            Call(t==trigger?0x8272a0:0x827460,{P(slots)});
            checkSlots(t);
        }
        Call(0x829760,{P(slots)});
        Call(0x829770,{P(slots)});
        for (U off:{0x48,0x4c,0x54,0x58}) Check(slots[off/4]==Word(ptr+off));
        Lifetimes(trigger);
        Lifetimes(item);
        Pointer();
        Resize();
    }
    ~Original() {
        for (auto t:{stats,base,trigger,condition,seq,byBlueprint,cache,list,shared,item,ptr})
            bptest::ReleaseType(t);
        // The serializer helpers unlink idempotently after registration.
        for (U fn:{0x821d00,0x821d30,0x821f40,0x821f70,0x822350,0x822380,0x8253f0,0x825420,
                   0x825510,0x825540,0x825670,0x8256a0}) Call(fn);
        for (U fn:{0x10b0210,0x10b0240,0x10b0270,0x10b02a0,0x10b02d0,0x10b0300,0x10b0330,
                   0x10b0390,0x10b03c0,0x10b0420,0x10b0480,0x10b04e0,0x10b0540,0x10b05a0,
                   0x10b01e0,0x10b01b0,0x10b0180,0x10b0120,0x10b00c0,0x10b0060,
                   0x10b0030,0x10affd0,0x10affa0,0x10aff40,0x10a4ee0}) Call(fn);
    }
    void Lifetimes(U t) {
        U ref[2]{},storage[45]{};
        auto print=[&]{std::printf("(%s)",reinterpret_cast<stats32::Text*>(ref[0]+(t==item?0x74:0))->c_str());};
        Check(Call(Word(t+0x54),{},{P(ref),0})==P(ref) && !ref[0] && ref[1]==t);
        Check(Call(Word(t+0x54),{},{P(ref),P(storage)})==P(ref) && ref[0]==P(storage) && ref[1]==t);
        print();
        Call(Word(t+0x5c),{},{ref[0]});
        Check(Call(Word(t+0x48),{},{P(ref)})==P(ref) && ref[0] && ref[1]==t);
        print();
        std::puts("");
        Call(Word(t+0x50),{},{ref[0]});
        Call(Word(t+0x50),{},{0});
    }
    void Pointer() {
        U sample[45]{};
        Check(Call(0x63d980,{},{P(sample),P("Item")})==P(sample));
        U obj[40]{};
        Check(Call(0x821d60,{0,0,0,0,P(obj)})==P(obj));
        for (U valid:{0,1}) {
            U p=valid?P(sample):0,ref[2]{},temp[2]{},child[2]{};
            Check(Call(0x82b530,{},{P(ref),P(&p)})==P(ref));
            Check(ref[0]==P(&p) && ref[1]==ptr && Call(0x82b6b0,{},{P(ref)})==P(&p));
            Check(Call(0x82a320,{P(&p),0,0,0,P(temp)})==P(temp) && temp[0]==ref[0] && temp[1]==ptr);
            auto inspect=[&](U t,U slot,U type,U target) {
                U idx=Call(Slot(t,7),{0,t});
                Check(idx==t+100 && Call(Slot(t,6),{0,t})==idx);
                Check(Call(Slot(idx,1),{0,idx},{slot})==valid);
                Check(Call(Slot(idx,0),{0,idx},{P(child),slot,t==ptr?0u:17u})==P(child));
                Check(child[0]==target && child[1]==type);
                U object[]{slot,t};
                reftest::Text text;
                Call(Slot(t,4),{0,t},{P(&text),P(object)});
                ShowPointer({reftest::Data(text),text.size},bptest::Name(type),reinterpret_cast<void*>(target));
            };
            inspect(ptr,P(&p),item,p);
            U source[]{p,item,0,0,1},dest=~0u;
            Call(Slot(ptr+100,3),{0,ptr+100},{P(&dest),P(source)});
            Check(dest==p);
            Check(Call(0x829790,{},{P(temp)})==P(temp) && temp[0] && temp[1]==ptr);
            Call(0x829750,{},{temp[0]});
            Check(Call(0x8297d0,{},{P(temp),P(ref)})==P(temp) && Word(temp[0])==p && temp[1]==ptr);
            Call(0x829750,{},{temp[0]});
            dest=P(sample);
            Check(Call(0x829860,{},{P(temp),P(&dest)})==P(temp) && temp[0]==P(&dest) && dest==P(sample));
            Check(Call(0x829890,{},{P(temp),P(&dest),P(ref)})==P(temp) && dest==p);
            Check(Call(0x829890,{},{P(temp),0,P(ref)})==P(temp) && !temp[0] && temp[1]==ptr);
            U sp[]{valid?P(obj):0,0};
            inspect(shared,P(sp),trigger,sp[0]);
        }
        Call(0x828fc0,{P(obj)},{0});
        Call(0x63da00,{0,P(sample)},{0});
    }
    void Resize() {
        U obj[40]{};
        Check(Call(0x821d60,{0,0,0,0,P(obj)})==P(obj));
        auto* v=obj+8;
        for (U n:{1,2,7,1,9,3,2,0}) {
            Call(0x825c00,{0,seq+100},{P(v),n});
            Check(Call(0x825be0,{0,seq+100},{P(v)})==n && Call(0x825d30,{P(v)})==n);
            bptest::Lexical(seq,P(v));
            for (U j=0;j<n;++j) {
                U r[2]{};
                Check(Call(0x825c90,{0,seq+100},{P(r),P(v),j})==P(r));
                Check(r[0]==v[0]+56*j && r[1]==condition);
                Check(!Word(r[0]) && !Word(r[0]+4) && !Word(r[0]+0x30));
                auto& c=*reinterpret_cast<category32::Category*>(r[0]+8);
                c.Add(7);
                c.Add(171);
            }
            Show((v[2]-v[0])/56);
        }
        std::puts("");
        alignas(8) U other[32]{};
        Check(Call(0x825ce0,{P(other)})==P(other) && other[0]==P(other+4));
        Call(0x825c00,{0,seq+100},{P(other),3});
        for (U k=0;k<3;++k) {
            U c=Call(0x825df0,{k,0,P(other)}),ref[2]{};
            Check(c==other[0]+56*k && Call(0x829f10,{c,0,0,0,P(ref)})==P(ref));
            Check(ref[0]==c && ref[1]==condition);
            auto& cat=*reinterpret_cast<category32::Category*>(c+8);
            cat.Add(k);
            cat.Add(k+171);
            Word(c+48)=floats::Bits(float(k+1));
        }
        Call(0x826ff0,{P(v)},{v[0],other[0],other[1]});
        Call(0x826ff0,{P(v)},{v[0]+56,other[0],other[0]+56});
        Call(0x826ff0,{P(v)},{v[1]-56,other[0],other[1]});
        Call(0x8284b0,{0,v[0]+168,0,0,0,P(v)},{v[0]+56});
        Call(0x82ba50,{0,0,0,0,v[0]+112,other[0]+112});
        for (U c=v[0];c<v[1];c+=56) {
            auto& cat=*reinterpret_cast<category32::Category*>(c+8);
            ShowCondition(Word(c+4),floats::FromBits(Word(c+48)),cat.helper,cat.first,cat.begin,cat.end);
        }
        std::puts("");
        Call(0x825d00,{0,0,0,0,P(other)});
        Call(0x829040,{0,0,0,0,P(obj)});
    }
    void Fill(U p,U i) {
        int n=int(i*4127);
        auto f=Value(i,0);
        Call(0x64e0b0,{0,p,0,0,0,P(&n)},{P(keys[0])});
        Call(0x64e0f0,{0,p,0,0,0,P(&f)},{P(keys[1])});
        auto& text=*reinterpret_cast<stats32::Node*>(Call(0x64fbe0,{0,p},{P(keys[2])}));
        text.mType=3;
        stats32::SetText(text,Label(i).c_str());
        stats32::Init(text.mPrevString,"older");
        Call(0x8223b0,{0,p},{P(keys[3]),P(attrs.object),floats::Bits(Value(i,1))});
        if (i%2) Call(0x8223b0,{0,p},{P(keys[3]),0,floats::Bits(Value(i,2))});
        for (U j=0;j<3;++j) {
            Call(0x8226d0,{},{p,P(labels[j])});
            for (U k=0;k<Count(i,j);++k) {
                category32::Category c{};
                c.Init();
                if (armyarchive::Category(i,k)) c.helper=P(&attrs.catalog);
                for (auto n:unitinfo::Ordinals(i,k)) c.Add(n);
                Call(0x822880,{0,P(&c)},{p,P(labels[j]),P(keys[k%4]),(k+i)%4,floats::Bits(Value(i,k))});
                c.Reset();
            }
        }
    }
    void SaveAliases(bvser32::Writer& a,Stats& src) {
        for (U fn:{0x825450,0x825490,0x829e20}) {
            U result[]{0,1};
            Call(fn,{0,0,0,0,0,P(&a)},{P(&src),P(result)});
            Check(result[0]==1 && result[1]==1);
        }
        U extra[45]{},ref[2]{};
        Check(Call(0x63d980,{},{P(extra),P("Extra")})==P(extra));
        Check(Call(0x82a210,{P(extra),0,0,0,P(ref)})==P(ref) && ref[0]==P(extra) && ref[1]==item);
        Call(0x82b7e0,{0,P(extra)},{P(&a)});
        Call(0x82b870,{0,P(extra)},{P(&a)});
        U pair[2]{};
        Call(0x82ba20,{Word(src.data[9])+8},{P(&a)});
        Call(0x82ba20,{P(pair)},{P(&a)});
        Call(0x829b80,{P(&a),P(extra)});
        Call(0x82c0a0,{0,0,0,0,0,P(&a)},{P(extra),0});
        Call(0x82c0e0,{0,0,0,0,0,P(&a)},{P(extra)+0xa8,0});
        Call(0x82c300,{},{P(&a),P(extra),0});
        Call(0x82c370,{},{P(&a),P(extra)+0xa8,0});
        Call(0x63da00,{0,P(extra)},{0});
    }
    void LoadAliases(bvser32::Reader& a,Stats& dst) {
        for (U j=0;j!=3;++j) {
            U brain=~0u;
            Call(0x829eb0,{0,P(&a),0,0,0,P(&brain)});
            Check(brain==(Owner(sequence) ? P(owner):0));
        }
        U owned=0,borrowed=0;
        Call(0x82a830,{0,0,0,0,P(&owned),P(&a)},{0});
        Call(0x82a160,{0,P(&a),0,0,0,P(&borrowed)});
        Check(owned && owned==borrowed);
        U pair[2]{},node=Word(dst.data[9]);
        Call(0x82b8a0,{},{P(&a),P(pair),0});
        Check(pair[0] && pair[0]==Word(node+8) && pair[1] && pair[1]==Word(node+12));
        Call(0x82b8a0,{},{P(&a),P(pair),0});
        Check(!pair[0] && !pair[1]);
        for (U j=0;j!=3;++j) {
            U sample[45]{};
            Call(0x63d980,{},{P(sample),P("Root")});
            if (!j) Call(0x829b70,{P(sample)},{P(&a)});
            else if (j==1) {
                Call(0x82c2d0,{0,0,0,0,P(&a)},{P(sample),0});
                Call(0x82c340,{0,0,0,0,P(&a)},{P(sample)+0xa8,0});
            } else {
                Call(0x82c020,{P(&a)},{P(sample),0});
                Call(0x82c060,{P(&a)},{P(sample)+0xa8,0});
            }
            Check(std::string(reinterpret_cast<stats32::Text*>(P(sample)+0x74)->c_str())=="Extra");
            Call(0x63da00,{0,P(sample)},{0});
        }
        Call(0x63da00,{0,owned},{1});
    }
    void SaveFields(bvser32::Writer& a,Stats& source) {
        U variant=(sequence/6)%4;
        if (variant==0) Call(0x825630,{},{P(&a),P(&source),0,0});
        else if (variant==1) Call(0x829f00,{P(&a),P(&source)});
        else for (U j=0;j<3;++j) {
            U p=P(&source)+(j==0?0:j==1?20:32);
            if (variant==2) Call(0x82c1e0+64*j,{0,0,0,0,0,P(&a)},{p,0});
            else Call(0x82c3e0+0x70*j,{},{P(&a),p,0});
        }
    }
    void LoadFields(bvser32::Reader& a,Stats& dest) {
        U variant=(sequence/6)%4;
        if (variant==0) Call(0x825620,{},{P(&a),P(&dest),0,0});
        else if (variant==1) Call(0x829ef0,{P(&dest)},{P(&a)});
        else for (U j=0;j<3;++j) {
            U p=P(&dest)+(j==0?0:j==1?20:32);
            if (variant==2) Call(0x82c120+64*j,{P(&a)},{p,0});
            else Call(0x82c3b0+0x70*j,{0,0,0,0,P(&a)},{p,0});
        }
    }
    void Save(FILE* file,U n) {
        for (sequence=0;sequence<n;++sequence) {
            U i=sequence;
            Stats source(Owner(i)?P(owner):0);
            Fill(P(&source),i);
            bvser32::Writer a(file);
            attrs.Bind(a);
            U brain[]{P(owner),Lookup(0x153fab0)};
            Call(0xb67050,{P(brain),0,0,0,0,P(&a)});
            if (Mode(i)==1 || Mode(i)==3) {
                Tree tree;
                if (Mode(i)==3) Word(Call(0x64f9a0,{},{P(&tree),P("A"),1})+36)=123;
                U ref[2]{};
                Call(Mode(i)==1?0x829ec0:0x82a130,{Mode(i)==1?P(&source):P(&tree),0,0,0,P(ref)});
                Check(ref[0]==(Mode(i)==1?P(&source):P(&tree)) && ref[1]==(Mode(i)==1?stats:base));
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,0});
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,0});
            } else if (Mode(i)==2) a.Write(base,&source);
            else if (Mode(i)==4) {
                Tree tree;
                Call(0x63da00,{0,tree.data[1]},{1});
                tree.data[1]=0;
                a.Write(base,&tree);
            } else if (Mode(i)==5) SaveFields(a,source);
            else a.Write(stats,&source);
            if (!Mode(i)) SaveAliases(a,source);
        }
    }
    void Dump(U src) {
        auto find=[=](const char* name){ return Call(0x8223f0,{},{src,P(name)}); };
        U active=find(keys[3]);
        Check(active && !find("stale"));
        bptest::Lexical(cache,src+0x14);
        U copy[3]{};
        Check(Call(0x8257d0,{},{P(copy),active+0xa8})==P(copy));
        Check(copy[1]!=Word(active+0xac) && copy[2]==Word(active+0xb0));
        bptest::Lexical(byBlueprint,P(copy));
        U head=copy[1];
        for (U it=Word(head);it!=head;Call(0x64dc40,{0,0,P(&it)})) {
            U bp=Word(it+12);
            Check(!bp || bp==P(attrs.object));
            Show(bool(bp));
            Show(Word(it+16));
        }
        Call(0x64ca80,{P(copy)});
        bptest::Lexical(list,src+0x20);
        head=Word(src+0x24);
        for (U node=Word(head);node!=head;node=Word(node)) {
            U t=Word(node+8);
            std::printf("%s:",reinterpret_cast<stats32::Text*>(t)->c_str());
            U k=0;
            for (U c=Word(t+32);c<Word(t+36);c+=56) {
                Check(Word(c)==find(keys[k++%4]));
                auto* cat=reinterpret_cast<category32::Category*>(c+8);
                Check(!cat->helper || cat->helper==P(&attrs.catalog));
                ShowCondition(Word(c+4),floats::FromBits(Word(c+48)),cat->helper,cat->first,cat->begin,cat->end);
            }
        }
        Show(Word(src+16)!=0);
    }
    void Load(FILE* file,U n) {
        for (sequence=0;sequence<n;++sequence) {
            U i=sequence;
            Stats dest;
            Call(0x64fbe0,{0,P(&dest)},{P("stale")});
            Call(0x8226d0,{},{P(&dest),P("old")});
            bvser32::Reader a(file);
            attrs.Bind(a);
            U brain[]{P(owner),Lookup(0x153fab0)};
            Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(brain)});
            if (Mode(i)==1 || Mode(i)==3) {
                U info=Call(0xb66610,{},{P(&a),0});
                Check(info==Call(0xb66610,{},{P(&a),0}) && Word(info));
                Show(Word(info+16));
                if (Mode(i)==1) {
                    Check(Word(info+4)==stats);
                    Check(Word(Word(info)+16)==(Owner(i)?P(owner):0));
                    Dump(Word(info));
                } else {
                    Check(Word(info+4)==base);
                    Check(Word(Call(0x64f9a0,{},{Word(info),P("A"),0})+36)==123);
                }
            } else if (Mode(i)==2 || Mode(i)==4) {
                a.Read(base,&dest);
                Check(bool(dest.data[1])==(Mode(i)==2));
                if (dest.data[1]) Show(Word(Call(0x64f9a0,{},{P(&dest),P(keys[0]),0})+36));
            } else {
                if (Mode(i)==5) LoadFields(a,dest);
                else a.Read(stats,&dest);
                Dump(P(&dest));
                if (!Mode(i)) LoadAliases(a,dest);
            }
            std::puts("");
        }
        Show(attrs.catalog.finds);
    }
};
} // namespace armyarchive

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<armyarchive::Original>(argc>1?std::atoi(argv[1]):256,"armystatarchive32.tmp");
}
