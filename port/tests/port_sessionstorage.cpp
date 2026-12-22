#include "../src/moho/UISceneManager.h"
#include "../src/moho/WldSessionLoader.h"
#include "../src/moho/WldMap.h"
#include "sessionstorage_fixture.h"

namespace sessionstorage {
using namespace Moho;
struct Native {
    void Reset(U,U,U,U count) {
        CUISceneManager::Scene scene;
        scene.dependencies.reserve(count);
        scene.dependencies.resize(count/2);
        for (int j=0;j<2;++j) {
            std::vector<int>().swap(scene.dependencies);
            auto& v=scene.dependencies;
            std::printf("V%u%u%u",v.data()!=nullptr,!v.empty(),v.capacity()!=0);
        }
    }
    void Empty(U,U b) {
        // No state change for the empty body. Extract only the byte
        // returned by the other one, discarding its register padding.
        std::printf("B%u",b>>24);
    }
    void Owner(bool present,bool) {
        WldSessionLoad load;
        if (present) load.map=std::make_unique<CWldMap>(nullptr);
        auto* get=load.map.get();
        auto first=std::move(load.map);
        auto second=std::move(load.map);
        Check(first.get()==get && !load.map);
        std::printf("O%d%d%d",!!get,!!first,!!second);
    }
};
} // namespace sessionstorage

int main(int argc,char** argv) { return sessionstorage::Run<sessionstorage::Native>(argc,argv); }
