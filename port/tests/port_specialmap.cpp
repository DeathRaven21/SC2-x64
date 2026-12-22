#include "../src/moho/SpecialFileIndex.h"
#include "specialmap_fixture.h"
#include <iterator>

namespace specialmap {
struct Native {
    Moho::SpecialFileIndex files;
    U Count() const { return U(files.size()); }
    void Add(const std::string& key,const std::string& name) {
        Moho::AddSpecialFile(files,key,name);
        auto it=files.lower_bound(key);
        Check(it!=files.end() && it->first==key && it->second.back()==name);
        auto same=files.insert(*it);
        Check(!same.second && same.first==it);
    }
    void Show() const {
        std::printf("[%u",Count());
        for (auto& row:files) {
            std::printf("|%s",row.first.c_str());
            for (auto& file:row.second) std::printf(":%s",file.c_str());
        }
        for (auto it=files.rbegin();it!=files.rend();++it) std::printf(" %s",it->first.c_str());
        std::putchar(']');
    }
    void Erase(U a,U b) {
        auto end=std::next(files.begin(),b);
        Check(files.erase(std::next(files.begin(),a),end)==end);
    }
    void Clear() { files.clear(); }
    static void Limit() {
        Check(Moho::SimVectorCount<4>(0x3fffffff)==0x3fffffff);
        Moho::CheckSpecialFileCount(0x5d1745b);
        try { Moho::CheckSpecialFileCount(0x5d1745c); }
        catch (const std::length_error& e) { Check(e.what()==std::string("map/set<T> too long"));return; }
        std::abort();
    }
};
} // namespace specialmap
int main(int argc,char** argv) { return specialmap::Cases<specialmap::Native>(argc,argv); }