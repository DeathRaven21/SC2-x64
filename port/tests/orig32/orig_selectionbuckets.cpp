#include "bvser.h"
#include "menu_vector_cleanup.h"
#include "session_storage.h"
#include "../selectionbuckets_fixture.h"

namespace selectionbuckets {
using bvser32::Word;
struct Host {
    U raw[targets][0x1b0/4]{},data[4]{};
    void Hits(U at,U count) {
        U values[100]{},p=P(values),vec[]{p,p,p+sizeof(values),p};
        U added[]{P(raw[3]),P(raw[1]),P(raw[4])};
        for (U i=0;i<4;++i) {
            U item=P(raw[i]);
            Call(0xc13830,{P(vec),0,P(&item)});
        }
        Call(0xc139b0,{P(vec)},{p+4*at,P(added),P(added+count)});
        Check(vec[1]==p+4*(4+count));
        for (U i=0;i<4+count;++i) Put(Index(values[i]));
    }
    U Head(U i) { return raw[i][2]; }
    U Next(U link) { return Word(link+4); }
    U Index(U key) {
        for (U i=0;i<targets;++i) if (key==P(raw[i])) return i;
        std::abort();
    }
    U Slot(U index) { return Call(0xc13820,{index,P(data)}); }
    U Link(U row,U id) {
        U head=Word(Slot(row)+4);
        for (U p=Word(head);p!=head;Call(0x74dd60,{0,0,P(&p)}))
            if (Word(p+12)==P(raw[id])) return p+16;
        return 0;
    }
    U Mask(U set) {
        U head=Word(set+4),n=0,result=0;
        for (U p=Word(head);p!=head;Call(0x74dd60,{0,0,P(&p)})) {
            U id=Index(Word(p+12));
            Check(!Word(p+16) || Word(p+16)==P(raw[id])+8);
            result|=(Word(p+16)?0x101u:1u)<<id;
            ++n;
        }
        Check(n==Word(set+8));
        return result;
    }
    U Row(U i) { return Mask(Slot(i)); }
    U Size() { return Call(0xc13800,{P(data)}); }
    U Capacity() { return (data[3]-data[1])/12; }
    void Reserve(U n) { Check(Call(0xc13900,{0,0,0,0,n,P(data)})&255); }
    void Resize(U n) { Call(0xc137a0,{},{P(data),n}); }
    void Add(U i,U id) {
        U out[3]{};
        Call(0x9c5d70,{0,0,0,0,P(out)},{Slot(i),P(raw[id])});
    }
    void Insert(U pos,U n,U from) { Call(0xc13b80,{},{P(data),Slot(pos),n,Slot(from)}); }
    void Erase(U begin,U end) {
        U out=0,first=Slot(begin);
        Check(Call(0xc13af0,{},{P(data),P(&out),first,Slot(end)})==P(&out));
        Check(out==first);
    }
    void Copy(U i,U j) {
        U a[3]{},b[3]{};
        Call(0xc148c0,{},{P(a),Slot(i)});
        Call(0xc148c0,{},{P(b),Slot(j)});
        Put(Mask(P(a)));
        Put(Mask(P(b)));
        Check(Call(0xc14380,{},{P(a),P(a+3),P(b)})==P(b+3));
        Call(0xc13b60,{P(a),0,0,0,0,P(a+3)});
        Put(Mask(P(b)));
        Call(0xc143b0,{P(b),0,0,0,0,P(b+3)});
    }
    void Expire(U i) {
        auto& head=raw[i][2];
        while (head) {
            U p=head;
            head=Word(p+4);
            Word(p)=Word(p+4)=0;
        }
    }
    // Same scan as 0xc0f8df. First seek prunes expired leading nodes,
    // then the range copy drops any expired links in the chosen row.
    U First() {
        U out[3]{};
        Call(0x9c5d40,{0,0,0,0,P(out)});
        for (U i=0;i<Size();++i) {
            U row=Slot(i),head=Word(row+4),pos=0;
            Call(0x74d300,{0,0,0,0,row,P(&pos)},{Word(head)});
            if (pos==head) continue;
            Call(0xc144b0,{},{P(out),row,pos,row,head});
            break;
        }
        U result=Mask(P(out));
        Call(0x9c2560,{P(out)});
        return result;
    }
    void Release(bool direct) {
        if (direct) Call(0xc13930,{},{P(data)});
        else Call(0xc13790,{P(data)});
        Check(!data[1] && !data[2] && !data[3]);
        for (auto& entity:raw) Check(!entity[2]);
    }
};

void Limits() {
    using namespace storage32;
    menu32::Cleanup(0xc13b80,{0xc13d0c,0xc13dde});
    Calls(0xc13d20,0xc13b60);
    Calls(0xc13d3d,0xc13b60);
    Calls(0xc13d43,0xbbc8a0);
    Calls(0xc13df5,0xc13b60);
    menu32::Cleanup(0xc14790,{0xc14809});
    Calls(0xc14815,0x9c2560);
    menu32::Cleanup(0xc14960,{0xc149d6});
    Calls(0xc149e2,0x9c2560);
    // Verify the size guard and its exception metadata without crossing CRTs.
    Check(Read(0xc13903)==0x15555555 && Read(0xc13beb)==0x15555555);
    Calls(0xc13909,0xc13e80);
    Calls(0xc13bf5,0xc13e80);
    Check(!std::strcmp(reinterpret_cast<const char*>(Read(0xc13e9b)),"vector<T> too long"));
    Check(Read(0xc13ed4)==0x1443214);
    Calls(0xc13edd,0xf0dc2a);
    Check((Read(0xc13f44)&0xffffff)==0x0cf883);
    Calls(0xc13f31,0xefe00e);
}
} // namespace selectionbuckets
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    selectionbuckets::Limits();
    return selectionbuckets::Run<selectionbuckets::Host>(argc,argv);
}
