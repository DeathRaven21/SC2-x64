#include "catalog_tree.h"
#include "blueprint.h"
#include "../rulecatalog_fixture.h"

namespace rulecatalog {
using namespace blueprint32;
struct Link { Link *next,*prev; U hash; void* value; };
struct HashTable {
    Link head{&head,&head,0,nullptr},nodes[32]{};
    Link* starts[9]{};
    unsigned size=0;
    void Add(const std::string& key,void* token) {
        auto& node=nodes[size++];
        node.hash=Call(0xb7c7a0,{0,P(key.data()),U(key.size())});
        node.value=token;
    }
    void Finish(U map) {
        Word(map+8)=P(&head);
        Word(map+12)=size;
        Word(map+20)=P(starts);
        Word(map+24)=Word(map+28)=P(starts+9);
        Word(map+32)=7;
        Word(map+36)=6;
        auto bucket=[map](const Link& entry) { return Call(0x5c0950,{P(&entry.hash),0,0,0,map}); };
        std::sort(nodes,nodes+size,[&](const Link& a,const Link& b) {
            U left=bucket(a),right=bucket(b);
            return left!=right ? left<right : a.hash<b.hash;
        });
        unsigned next=0;
        for (unsigned i=0;i<9;++i) {
            starts[i]=next<size ? nodes+next : &head;
            while (next<size && bucket(nodes[next])==i) {
                auto* node=nodes+next++;
                node->next=&head;
                node->prev=head.prev;
                head.prev->next=node;
                head.prev=node;
            }
        }
        Require(next==size);
    }
};
struct Fixture {
    script32::State vm,target;
    U raw[0x1f8/4]{0x135e86c},ordinals[8]{};
    Tree trees[21];
    HashTable effects[3];
    void Add(unsigned type,const std::string& key,void* token) {
        if (type<21) trees[type].Add(key,token);
        else effects[type-21].Add(key,token);
    }
    U Invoke(U slot,std::initializer_list<U> args={}) {
        return Call(Word(raw[0]+slot),{0,P(raw)},args);
    }
    void Finish(int n) {
        Word(P(raw)+0x3c)=P(vm.wrapper);
        const U offsets[]={0x5c,0x68,0x74,0x80,0x110,0x11c,0x128,0x134,0x140,0x14c,0x158,0x164,0x170,0x17c,0x188,0x194,0x1a0,0x1ac,0x1b8,0x1c4,0x1d0};
        for (U i=0;i<21;++i) trees[i].Finish(P(raw)+offsets[i]);
        for (U i=0;i<3;++i) effects[i].Finish(P(raw)+0x8c+44*i);
        for (auto [slot,offset]:std::array<std::pair<U,U>,12>{{
            {0x20,0x50},{0xdc,0x34},
            {0x28,0x5c},{0x30,0x68},{0x2c,0x74},{0x34,0x80},{0x64,0x188},{0x68,0x194},{0x6c,0x1a0},{0x84,0x1b8},{0x8c,0x1c4},{0x90,0x1d0}
        }}) Require(Invoke(slot)==P(raw)+offset);
        for (int i=0;i<n;++i) ordinals[i]=P(ordinals+i);
        Word(P(raw)+0x1e0)=P(ordinals);
        Word(P(raw)+0x1e4)=P(ordinals+n);
        Word(P(raw)+0x1e8)=P(ordinals+8);
        std::printf("%u %u ",Invoke(0xc4),Invoke(0x18));
        for (int i=-1;i<=n;++i) {
            U result=Invoke(0x1c,{U(i)});
            std::printf("%d ",result ? int((result-P(ordinals))/4) : -1);
        }
    }
    void Find(const std::string& name) {
        reftest::Text id;
        id.assign(name.data(),name.size());
        for (U slot:{0x3c,0x48,0x40,0x44,0x9c,0xac,0xa0,0xa4,0xa8,0xb0,0xb4,0xb8,0xbc,0xc0,0x74,0x78,0x7c,0x80,0x88,0x94,0x98,
                     0x50,0x4c,0x54,0x5c,0x58,0x38,0x70,0x60})
            std::printf("%u ",Index(reinterpret_cast<void*>(Invoke(slot,{P(&id)}))));
    }
    void Script(const std::string& code) { blueprint32::Run(vm,code); }
    bool Resolve(std::string& s) {
        reftest::Text text;
        text.assign(s.data(),s.size());
        bool ok=Invoke(0xd4,{P(&text)})&255;
        s.assign(reftest::Data(text),text.size);
        return ok;
    }
    void Copy(int n,bool same) {
        auto& dest=same ? vm : target;
        U object[5]{};
        Require(Invoke(0xd8,{P(object),P(dest.wrapper),U(n)})==P(object));
        Call(0x4267e0,{0,P(object)});
        U kind=Call(0x50d8a0,{0,P(object)});
        std::printf("%u ",kind);
        if (kind) Print(bpdata::Export(dest.Get(),-1));
        Call(0x426690,{},{dest.Get(),1});
        Release(object);
        Require(!vm.Top() && !target.Top() && !Word(P(raw)+0x34));
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    return rulecatalog::Run<rulecatalog::Fixture>(argc>1 ? std::atoi(argv[1]) : 128);
}
