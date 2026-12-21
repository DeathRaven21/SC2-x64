#pragma once
#include "ai_marker.h"
#include "../markerrecords_fixture.h"

namespace markerrecords {
using namespace bvser32;
struct Records {
    U marker,list,categories,index;
    explicit Records(bool primitives=true) {
        if (primitives) {
            Redirect();
            for (U f:{0xb5d550,0xb5e800,0xb5ea60,0x1066fe0,0x1067000}) Call(f);
        }
        for (U f:{0x1083d60,0x913550,0x913580,
                  0x915130,0x9135b0,0x1083d80,0x1083e60,0x1083e80,0xb661b0}) Call(f);
        marker=bptest::Describe(0x1563acc,40);
        list=bptest::Describe(0x1563ae8,16);
        categories=bptest::Describe(0x1563d88,12);
        Check(marker==Call(0x916fc0) && list==Call(0x916fe0) && categories==Call(0x91c4e0));
        for (U t:{marker,list,categories}) bptest::ReleaseType(t);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(marker);
        Call(0x9134e0,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4);
        index=Call(Slot(list,6),{0,list});
        Check(index==list+100);
    }
    ~Records() {
        for (U f:{0x10b6780,0x10b67b0,0x10b6840,0x10b68a0,0x10b66c0,0x10b6660}) Call(f);
    }
    U Get(U v,U k) {
        U ref[2]{};
        Call(Slot(index,0),{0,index},{P(ref),v,k});
        Check(ref[0]==Word(v+4)+40*k && ref[1]==marker);
        return ref[0];
    }
    void Resize(U v,U n) { Call(Slot(index,2),{0,index},{v,n}); }
    void Fill(U m,Data d) {
        for (U j=0;j<d.Count();++j) {
            int key=d.Key(j);
            U v=Call(0x914ad0,{0,m,P(&key)});
            Resize(v,d.Size(j));
            for (U k=0;k<d.Size(j);++k) {
                U p=Get(v,k);
                auto entry=d.Value(j,k);
                Word(p)=marker32::Utility::Bits(entry.x);
                Word(p+4)=marker32::Utility::Bits(entry.y);
                Word(p+8)=marker32::Utility::Bits(entry.z);
                Call(0x405770,{0,p+12},{P(entry.name.data()),U(entry.name.size())});
            }
        }
    }
    void Verify(U m,Data d) {
        Check(Word(m+8)==d.Count());
        bptest::Lexical(categories,m);
        U head=Word(m+4),node=Word(head);
        for (U j=0;j<d.Count();++j) {
            U v=node+16;
            Check(node!=head && int(Word(node+12))==d.Key(j));
            Check(Call(Slot(index,1),{0,index},{v})==d.Size(j));
            bptest::Lexical(list,v);
            for (U k=0;k<d.Size(j);++k) {
                U p=Get(v,k);
                auto entry=d.Value(j,k);
                auto& s=*reinterpret_cast<reftest::Text*>(p+12);
                Check(entry.name==std::string(reftest::Data(s),s.size));
                Check(Word(p)==marker32::Utility::Bits(entry.x) && Word(p+4)==marker32::Utility::Bits(entry.y)
                      && Word(p+8)==marker32::Utility::Bits(entry.z));
            }
            Call(0x918f60,{0,0,P(&node)});
        }
        Check(node==head);
    }
};
} // namespace markerrecords
