#include "sceneentries_fixture.h"
#include "../src/moho/UISceneEntries.h"

namespace sceneentries {
using namespace Moho::ui;
struct Native {
    struct Memory : gpg::BdfIO {} io;
    SceneEntries list;
    Scene* nodes[40]{};
    gpg::Bdf* files[40]{};
    unsigned Id(Scene* node) {
        if (!node) return ~0u;
        for (U i=0;i<40;++i) if (node==nodes[i]) return i;
        std::abort();
    }
    void Insert(U id,U at,bool append,bool) {
        SceneEntry item{std::make_unique<gpg::Bdf>(io),Name(id),std::make_unique<Scene>()};
        nodes[id]=item.scene.get();
        files[id]=item.file.get();
        if (append) AppendScene(list,std::move(item));
        else {
            auto inserted=InsertScene(list,at,std::move(item));
            Check(inserted==list.begin()+at && inserted->scene.get()==nodes[id]);
        }
    }
    void Erase(U first,U last,bool one) {
        auto next=one?list.erase(list.begin()+first):list.erase(list.begin()+first,list.begin()+last);
        Check(next==list.begin()+first);
    }
    void Clear() {
        list.clear();
        std::fill_n(nodes,40,nullptr);
        std::fill_n(files,40,nullptr);
    }
    void Dump() {
        std::printf(" [%u/%u]",U(list.size()),U(list.capacity()));
        for (auto& entry:list) {
            U id=Id(entry.scene.get());
            Check(id<40 && files[id]==entry.file.get() && Name(id)==entry.alias);
            std::printf(" %u",id);
        }
    }
    void Move(U id,bool back) {
        if (back) RaiseScene(list,nodes[id]);
        else LowerScene(list,nodes[id]);
    }
    void Lookup(const char* name) { std::printf(" =%u",Id(FindScene(list,name))); }
};
} // namespace sceneentries
int main(int argc,char** argv) {
    int result=sceneentries::Run<sceneentries::Native>(argc,argv);
    try {
        Moho::SimVectorAppendCapacity<8>(0x1fffffffu);
        sceneentries::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}