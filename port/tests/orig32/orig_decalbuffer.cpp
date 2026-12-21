#include "decal_handle.h"
#include <map>
#include <set>

namespace decalinfo {
struct Original {
    U sim[0xb70/4]{0x1381b24};
    U type;
    Original() {
        type=bptest::Describe(0x155d334,0xcf0);
        bptest::ReleaseType(type);
        U tmp[26]{};
        Call(0xb5cb00,{0,P(tmp)});
        tmp[0]=Word(type);
        for (U f:{0x8b0a60,0x8b2250,0x8b2d50,0x8b2d60}) Call(f,{P(tmp)});
        for (U i=18;i<24;++i) Check(tmp[i]==Word(type+4*i));
        Call(0x8b0a20,{0,0,0,0,P(tmp)});
        Check(tmp[0]==0x131f4a4);
        alignas(8) U words[0xcf0/4]{};
        U ref[2]{};
        Check(Call(0x8b3cb0,{},{P(ref),P(words)})==P(ref));
        Check(ref[0]==P(words) && ref[1]==type && !words[0]);
        Call(0x8b3d10,{},{P(words)});
        Call(0x8b3c10,{},{P(ref)});
        Check(ref[0] && ref[1]==type && !Word(ref[0]));
        Call(0x8b3c90,{},{ref[0]});
        EmptyContainers();
    }
    void EmptyContainers() {
        for (U f:{0x8b1d40,0x8b29f0,0x8b39d0}) {
            U map[3]{};
            Call(f,{0,0,0,0,P(map)});
            Check(Word(map[1])==map[1] && !map[2]);
            Call(0x8b1eb0,{P(map)});
            Check(!map[1]);
        }
        for (U i=0;i<3;++i) {
            U item[7]{};
            Call(i==0?0x8b23c0:i==1?0x8b3060:0x8b4170,{0,0,0,0,P(item+4)});
            Check(Word(item[5])==item[5] && !item[6]);
            if (!i) Call(0x8b23f0,{P(item+4)});
            else Call(i==1?0x8b2d20:0x8b5430,{P(item)});
            Check(!item[5]);
        }
    }
    U Append(U b) {
        U ref[2]{};
        Call(0x8b43f0,{},{P(ref)});
        Call(0x8b1d00,{ref[0],b+0xcb8});
        return ref[0];
    }
    void Populate(U b,Data d) {
        for (U j=0;j<17;++j) Check(Call(0x403850,{0,b+8})==j);
        Call(0x403880,{0,b+8},{2});
        Call(0x4038c0,{},{b+8});
        for (U j:{4,16}) Call(0x403880,{0,b+8},{j});
        for (U j=0;j<d.Count();++j) {
            U p=Append(b);
            Fill(p+0x3c,d,j);
            Word(p+0xcc)=d.i*17+j;
            Word(p+0xd0)=d.i-j;
            Word(p+0xd4)=1;
        }
        Info v;
        Fill(P(v.words),d,2);
        Call(0x8b1bd0,{b+0xccc,P(v.words)});
        Call(0x5f1ee0,{0,0,b+0xcdc,0,0,P(&d.i)});
    }
    void VerifyBuffer(U b,Data d,U prior) {
        Check(b && Word(b)==(d.i%3 ? P(sim):0) && Word(b+8)==16);
        for (U j:{2,4,16}) Check(Call(0x403850,{0,b+8})==j);
        Check(!Word(b+0xcd0) && !Word(b+0xce0));
        U link=Word(b+0xcbc);
        if (prior) {
            Check(link==prior+0x34);
            link=Word(link+4);
        }
        std::map<U,std::set<U>> buckets;
        for (U j=0;j<d.Count();++j) {
            Check(link!=b+0xcb8);
            U p=link-0x34;
            Verify(p+0x3c,d,j);
            Check(Word(p+0xcc)==d.i*17+j && Word(p+0xd0)==d.i-j && !(Word(p+0xd4)&255));
            if (auto expires=Word(p+0xa0)) buckets[expires].insert(p);
            link=Call(0x8b1d30,{link})+0x34;
        }
        Check(link==b+0xcb8 && Word(b+0xcc8)==buckets.size());
        for (auto& [expires,expected]:buckets) {
            U set=Call(0x8b1d70,{0,b+0xcc0},{P(&expires)});
            Check(Word(set+8)==expected.size());
            U head=Word(set+4);
            for (U node=Word(head);node!=head;Call(0x8b2570,{0,0,0,0,P(&node)}))
                Check(expected.erase(Word(node+12))==1);
            Check(expected.empty());
        }
    }
    template<class A> void Transfer(A& a,Data d,bool read) {
        U ref[]{P(sim),Lookup(0x153feb4)},owner[2]{};
        if (read) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        alignas(8) U words[0xcf0/4]{};
        U i=d.i,b=P(words),prior=0;
        Call(0x8b0bb0,{},{b,!read && i%3 ? P(sim):0});
        if (!read) Populate(b,d);
        else if (i%7) prior=Append(b);
        switch (i%7) {
        case 0: {
            if (read) {
                Check(Call(0x88fb00,{P(owner),0,0,0,0,P(&a)},{P(&b)})==P(&a) && b && b!=P(words));
                U empty=b;
                Check(Call(0x88fb00,{P(owner),0,0,0,0,P(&a)},{P(&empty)})==P(&a) && !empty);
            } else {
                Check(Call(0x88fb70,{P(owner),b},{P(&a)})==P(&a));
                Check(Call(0x88fb70,{P(owner),0},{P(&a)})==P(&a));
            }
            break;
        }
        case 1:
            if (read) Call(0xb66560,{type,0,0,0,P(&a)},{b,0});
            else Call(0xb66df0,{P(&a),0,0,0,type},{b,0});
            break;
        case 2: Call(read?0x8b1760:0x8b1770,{},{P(&a),b,0,0}); break;
        case 3: case 4:
            if (read) Call(i%7==3?0x8b5260:0x8b5e50,{P(&a),b});
            else Call(i%7==3?0x8b5270:0x8b5e60,{b},{P(&a)});
            break;
        default:
            if (read) Call(0x8b6b80,{P(&a),b});
            else Call(0x8b6bf0,{P(&a)},{b});
            break;
        }
        if (read) VerifyBuffer(b,d,prior);
        else Check(Word(b+8)==17 && Word(b+0xcd4)-Word(b+0xcd0)==144 && Word(b+0xce4)-Word(b+0xce0)==4);
        if (b!=P(words)) Call(0x8b3c90,{},{b});
        Call(0x8b0cb0,{},{P(words)});
        Check(!taskcounts32::Count(0x8b28c0));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,{i},false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,{i},true); }
    }
};
} // namespace decalinfo
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    decalinfo::RegisterHandles();
    bvser32::Register();
    for (auto f:{0x4034e0,0x403660,0x403c10,0x107fdd0,0x8b1780,0x8b17b0,0x8b25e0,0x8b17e0,
                 0x1081350,0x1081370,0xb661b0}) Call(f);
    int code=anires::Run<decalinfo::Original>(argc>1?std::atoi(argv[1]):512,"decalbuffer32.tmp");
    for (auto f:{0x10b3290,0x10b3230,0x10b3320,0x10b32c0}) Call(f);
    scripttask32::Finish();
    return code;
}
