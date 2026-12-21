#include "transport_collections.h"
#include "../transportcollections_fixture.h"

namespace transportcollections {
using namespace bvser32;
using transport32::Resize;
using transport32::Element;
using transport32::Size;
struct Original : transport32::Actors<count> {
    FILE* seed=std::tmpfile();
    U types[3]{},a[4]{},b[4]{},tree[3]{};
    Original() {
        transport32::SetupRecords();
        transport32::RegisterCollections();
        Call(0xb661b0);
        types[0]=bptest::Describe(0x1546af8,16);
        types[1]=bptest::Describe(0x15469f0,16);
        types[2]=bptest::Describe(0x1546b68,12);
        Check(seed && Call(0x6afc40)==types[0] && Call(0x6aa1d0)==types[1] && Call(0x6afc60)==types[2]);
        U root=tree[1]=Call(0x6ab410);
        Word(root)=Word(root+4)=Word(root+8)=root;
        *reinterpret_cast<unsigned char*>(root+0x39)=1;
    }
    ~Original() {
        CheckLinks();
        U root=tree[1];
        Call(0x6a9a80,{0,P(tree)},{Word(root+4)});
        Call(0xbbc8a0,{},{root});
        for (U t:types) bptest::ReleaseType(t);
        transport32::FinishCollections();
        std::fclose(seed);
    }
    static U Bits(float v) { U word; std::memcpy(&word,&v,4);return word; }
    void Points(Case d,U list,U v,bool read) {
        if (!read) Resize(types[1],v,d.Points(list));
        Check(Size(types[1],v)==d.Points(list));
        for (U j=0;j<d.Points(list);++j) {
            Data item=d.At(list,j);
            U p=Element(types[1],v,j,Lookup(0x1546960));
            Check(p==Word(v+4)+j*20);
            if (!read) {
                Word(p)=item.Point();
                for (U k=0;k<4;++k) Word(p+4+k*4)=Bits(item.Value(k));
            }
            Check(Word(p)==item.Point());
            for (U k=0;k<4;++k) Check(Word(p+4+k*4)==Bits(item.Value(k)));
        }
    }
    void Seed(Case d) {
        std::rewind(seed);
        {
            Writer w(seed);
            U n=d.i%12;
            std::fwrite(&n,4,1,seed);
            d.Entries([&](const std::string& key,U list) {
                transport32::SeedKey(seed,key);
                Points(d,list,P(b),false);
                w.Write(types[1],b);
            });
        }
        std::rewind(seed);
        Reader reader(seed);
        Call(0x6a92b0,{},{P(&reader),P(tree),1,0});
    }
    void Values(Case d,bool read) {
        if (!read) {
            Seed(d);
            Resize(types[0],P(a),d.Reservations());
        }
        Check(Size(types[0],P(a))==d.Reservations());
        for (U j=0;j<d.Reservations();++j) {
            Data item=d.At(0,j);
            U p=Element(types[0],P(a),j,Lookup(0x1546934));
            Check(p==a[1]+16*j);
            if (!read) Call(0x6a2790,{p,Actor(d.Link(j))},{item.Index(),item.Child()});
            Check(Word(p)==item.Index() && Word(p+4)==item.Child());
            Check(Word(p+8)==(d.Link(j)?Actor(d.Link(j))+4:0));
        }
        Points(d,0,P(b),read);
        auto expected=d.Sorted();
        Check(tree[2]==expected.size());
        U node=Word(tree[1]);
        for (auto& entry:expected) {
            auto& key=*reinterpret_cast<const reftest::Text*>(node+12);
            Check(std::string(reftest::Data(key),key.size)==entry.first);
            Points(d,entry.second,node+40,true);
            Call(0x6ab500,{0,0,P(&node)});
        }
        Check(node==tree[1]);
        bptest::Lexical(types[0],P(a));
        bptest::Lexical(types[1],P(b));
        bptest::Lexical(types[2],P(tree));
    }
    void Clear() {
        transport32::Clear(types[0],P(a));
        transport32::Clear(types[1],P(b));
        CheckLinks();
    }
    void Save(FILE* file,U i) {
        Values({i},false);
        Writer writer(file);
        U w=P(&writer),owner[2]{},obj[]{P(a),P(b),P(tree)};
        U direct[]{0x6af7e0,0x6ac800,0x6af890},field[]{0x6afaf0,0x6ad2b0,0x6afc00};
        Bind(w,false);
        for (U j=0;j<3;++j) {
            if (i%3==0) writer.Write(types[j],reinterpret_cast<void*>(obj[j]));
            else if (i%3==1) Check(Call(direct[j],{0,0,0,0,0,w},{obj[j],P(owner)})==w);
            else Call(field[j],{},{w,obj[j],P(owner)});
        }
        Clear();
    }
    void Load(FILE* file,U i) {
        Resize(types[0],P(a),3);
        Resize(types[1],P(b),4);
        Call(0x664000,{a[1]+8,Actor(1)});
        Reader reader(file);
        U r=P(&reader),owner[2]{},obj[]{P(a),P(b),P(tree)};
        U direct[]{0x6af6d0,0x6ac7c0,0x6af760},field[]{0x6afac0,0x6ad280,0x6afbd0};
        Bind(r,true);
        for (U j=0;j<3;++j) {
            if (i%3==0) reader.Read(types[j],reinterpret_cast<void*>(obj[j]));
            else if (i%3==1) Check(Call(direct[j],{r},{obj[j],P(owner)})==r);
            else Call(field[j],{0,0,0,0,r},{obj[j],P(owner)});
        }
        Values({i},true);
        Clear();
    }
};
} // namespace transportcollections
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<transportcollections::Original>(argc>1?std::atoi(argv[1]):512);
}
