#include "WldTerrainTexture.h"
#include "texturepairs_fixture.h"
#include <algorithm>

namespace worldtextures {
struct Native {
    Moho::CWldTerrainRes::EnvironmentNames values;
    U Size() const { return U(values.size()); }
    void Insert(U index,const Pair& entry) {
        auto result=Moho::detail::InsertEnvironment(values,index,entry);
        Check(result==values.begin()+index);
    }
    void InsertAlias(U index,U ref) { Insert(index,values[ref]); }
    void Erase(U first,U last) {
        auto after=values.erase(values.begin()+first,values.begin()+last);
        Check(after==values.begin()+first);
    }
    void Trace() const {
        std::printf(" [%u,%u]",Size(),U(values.capacity()));
        for (auto& [name,path]:values) { Text(name);Text(path); }
    }
    void Copies(const Pair& entry) {
        auto saved=values;
        decltype(values) moved(values.size());
        std::swap_ranges(values.begin(),values.end(),moved.begin());
        Check(moved==saved);
        for (auto& p:values) Check(p==Pair());
        std::fill(values.begin(),values.end(),entry);
    }
};
} // namespace worldtextures
int main(int argc,char** argv) { return worldtextures::Pairs<worldtextures::Native>(argc,argv); }
