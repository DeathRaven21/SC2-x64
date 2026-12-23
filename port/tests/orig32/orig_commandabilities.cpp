#include "statvalues.h"
#include "../commandabilities_fixture.h"

namespace commandabilities {
using stats32::Text;
using stats32::Vector;
struct Item {
    U vt,bp;
    int activation,cooldown,state;
    bool enabled,active;
    Text name;
    U task;

    void Set(const Data& v) {
        vt=0x1361d10;
        bp=v.bp;
        task=v.task;
        activation=v.activation;
        cooldown=v.cooldown;
        state=v.state;
        enabled=v.enabled;
        active=v.active;
        stats32::Init(name,v.name.c_str());
    }
    void Print() const {
        Check(vt==0x1361d10);
        Record(bp,activation,cooldown,state,enabled,active,name.c_str(),task);
    }
    void Drop() { Call(0x61bc40,{0,0,0,0,P(this)}); }
};
static_assert(sizeof(Item)==56 && offsetof(Item,task)==52);

struct Original {
    Vector<Item> list{};
    void Append(const Data& v) {
        Item source{};
        source.Set(v);
        Call(0xbcf370,{P(&list)},{P(&source)});
        source.Drop();
    }
    void Insert(const Data& v,U pos,U alias,U size) {
        Item source{};
        source.Set(v);
        Item* out=nullptr;
        auto* at=list.begin?list.begin+pos:nullptr;
        auto* value=alias<size?list.begin+alias:&source;
        Check(Call(0xbcf4d0,{0,0,0,0,0,P(&list)},{P(&out),P(at),P(value)})==P(&out));
        Check(out==list.begin+pos);
        source.Drop();
    }
    void Erase(U first,U last) {
        Item* out=nullptr;
        Check(Call(0xbcf540,{},{P(&list),P(&out),P(list.begin+first),P(list.begin+last)})==P(&out));
        Check(out==list.begin+first);
    }
    void Show() const {
        std::printf(" [%u/%u]",U(list.end-list.begin),U(list.cap-list.begin));
        for (auto* it=list.begin;it!=list.end;++it) it->Print();
    }
    void Release(bool direct) {
        if (direct) Call(0xbcf5f0,{},{P(&list)});
        else Call(0xbcf330,{P(&list)});
        Check(!list.begin && !list.end && !list.cap);
    }
    void Raw(U n,const Data& one,const Data& two) {
        Item a{},b{};
        a.Set(one);
        b.Set(two);
        auto* first=reinterpret_cast<Item*>(Call(0xbcfca0,{0,n*2+1}));
        auto* end=first+n;
        auto* dest=end+n;
        Check(Call(0xbcf640,{0,0,0,0,n,P(first)},{P(&a)})==P(end));
        Check(Call(0xbcfc30,{0,0,P(end)},{P(first),P(end)})==P(dest));
        Call(0xbcff30,{0,0,0,0,0,P(&b)},{P(dest)});
        dest->Print();
        if (n) {
            auto name=one.name+"!";
            Call(0x405770,{0,P(&first->name)},{P(name.c_str()),U(name.size())});
            first->Print();
            end->Print();
        }
        Check(Call(0xbcfc70,{},{P(first),P(end),P(end+1)})==P(first+1));
        end->Print();
        Call(0xbcfe40,{P(first),0,0,0,0,P(&b)},{P(end)});
        first->Print();
        Call(0xbcf6d0,{P(first),0,0,0,0,P(dest+1)});
        Call(0xbbc8a0,{},{P(first)});
        a.Drop();
        b.Drop();
    }
    void Names(U i,U remove) {
        Text a[7]{};
        for (U k=0;k<7;++k) stats32::Init(a[k],Data(i+k%5).name.c_str());
        Vector<Text> ids{0,a,a+7,a+7};
        Text* out=nullptr;
        Check(Call(0xbcf2c0,{0,0,0,0,P(&ids)},{P(&out),P(a+remove)})==P(&out));
        Check(out==a+remove && ids.end==a+6);
        for (auto* it=a;it!=ids.end;++it) std::printf(" |%s",it->c_str());
        for (auto& key:{Data(i+remove).name,Data(i+1).name,std::string("HUNKER"),std::string()}) {
            auto* needle=key.c_str();
            Check(Call(0xbcfcf0,{},{P(&out),P(a),P(ids.end),P(&needle)})==P(&out));
            std::printf(" %d",int(out-a));
        }
        for (auto* it=a;it!=ids.end;++it) stats32::Take(*it);
    }
};
} // namespace commandabilities

int main(int argc,char** argv) {
    using namespace commandabilities;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Check(Call(0xbcf6c0)==0xffffffffu/56);
    return Run<Original>(argc,argv);
}
