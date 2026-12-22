#include "engine_stats.h"
#include <vector>
#include "ref_view.h"
#include "../texturepairs_fixture.h"

namespace worldtextures {
struct Source {
    reftest::Text key,path;
    explicit Source(const Pair& p) {
        key.assign(p.first.data(),p.first.size());
        path.assign(p.second.data(),p.second.size());
    }
};
struct Item {
    stats32::Text key,path;
    Pair Read() const {
        return {{key.c_str(),key.size},{path.c_str(),path.size}};
    }
};
static_assert(sizeof(Item)==56 && sizeof(Source)==sizeof(Item));
struct Original {
    stats32::Vector<Item> table{};
    ~Original() {
        Call(0xa97870,{P(&table)});
        if (table.begin) Call(0xbbc8a0,{},{P(table.begin)});
    }
    U Size() const { return (P(table.end)-P(table.begin))/56; }
    U At(U index) const {
        U it=0;
        Call(0xa98df0,{P(&it),P(table.begin)});
        Call(0xa98dd0,{P(&it),index});
        Check(it==P(table.begin)+56*index);
        return it;
    }
    void InsertRaw(U pos,U source) {
        U result=0;
        Check(Call(0xa97fc0,{0,0,0,0,0,P(&table)},{P(&result),At(pos),source})==P(&result));
        U expected=At(pos);
        Check(Call(0xa98e00,{P(&result),0,P(&expected)})&255);
    }
    void Insert(U pos,const Pair& p) {
        Source entry(p);
        InsertRaw(pos,P(&entry));
    }
    void InsertAlias(U pos,U ref) { InsertRaw(pos,At(ref)); }
    void Erase(U first,U last) {
        U result=0;
        Check(Call(0xa98030,{0,0,0,0,0,P(&table)},{P(&result),At(first),At(last)})==P(&result));
        Check(result==At(first));
    }
    void Trace() const {
        std::printf(" [%u,%u]",Size(),(P(table.cap)-P(table.begin))/56);
        for (auto* it=table.begin;it!=table.end;++it) {
            auto pair=it->Read();
            Text(pair.first);Text(pair.second);
        }
    }
    void Copies(const Pair& entry) {
        Source item(entry);
        Check(Call(0xa98d20)==0x4924924);
        for (U i=0;i<3;++i) {
            Item dst{};
            Call(i&1?0xa99640:0xa997a0,{0,0,0,0,0,P(&item)},{P(&dst)});
            Check(dst.Read()==entry);
            if (i==0) Check(Call(0xa99800,{P(&dst)})==P(&dst));
            else Call(i==1?0xa99690:0xa997f0,{0,0,0,0,P(&dst)});
            Check(!dst.key.size && !dst.path.size);
        }
        std::vector<Pair> saved;
        for (U i=0;i<Size();++i) saved.push_back(table.begin[i].Read());
        U p=Call(0xa98db0,{0,Size()});
        U end=Call(0xa994c0,{0,0,p},{P(table.begin),P(table.end)});
        Check(end==p+Size()*56);
        for (U i=0;i<Size();++i) {
            Check(reinterpret_cast<Item*>(p)[i].Read()==saved[i]);
            Check(table.begin[i].Read()==Pair());
        }
        Call(0xa987b0,{0,end},{p});
        Call(0xbbc8a0,{},{p});
        Call(0xa991b0,{P(&item),P(table.end)},{P(table.begin)});
    }
};
} // namespace worldtextures
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return worldtextures::Pairs<worldtextures::Original>(argc,argv);
}
