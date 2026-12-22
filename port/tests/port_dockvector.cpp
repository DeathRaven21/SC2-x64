#include "../src/moho/DockPlatform.h"
#include "dockvector_fixture.h"

namespace dockvector {
using namespace Moho;
struct Native {
    DockPlatforms list;
    explicit Native(U capacity) { list.reserve(capacity); }
    void Insert(U index,const Data& data,U source,bool append) {
        DockPlatform entry;
        std::memcpy(&entry,&data,sizeof(entry));
        auto& input=source<list.size()?list[source]:entry;
        if (append) AppendDockPlatform(list,input);
        else {
            auto it=InsertDockPlatform(list,index,input);
            Check(it==list.begin()+index);
        }
    }
    void Dump() {
        std::printf("%u/%u",U(list.size()),U(list.capacity()));
        for (auto& v:list) {
            Data data;
            std::memcpy(&data,&v,sizeof(v));
            Show(data);
        }
        std::puts("");
    }
    static void Limit() {
        for (U n:{1u,3u,13u,64u}) {
            Data sample{99,0xff812345,3};
            DockPlatform entry;
            std::memcpy(&entry,&sample,12);
            DockPlatforms items(n,entry);
            for (const auto& p:items) Check(!std::memcmp(&sample,&p,12));
        }
        Check(SimVectorAppendCapacity<12>(0x15555554u)==0x15555555u);
        try {
            SimVectorAppendCapacity<12>(0x15555555u);
            std::abort();
        } catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace dockvector
int main(int argc,char** argv) { return dockvector::Run<dockvector::Native>(argc,argv); }
