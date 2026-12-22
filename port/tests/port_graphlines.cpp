#include "../src/moho/GraphLines.h"
#include "graphlines_fixture.h"
#include <cstdint>
#include <iterator>
#include <string>

namespace linegroups {
using namespace Moho;
struct Native {
    GraphLines groups;
    GraphLines::Texture refs[owners];
    Native() {
        for (auto& ref:refs) ref=GraphLines::Texture(nullptr,[](ID3DTextureSheet*){});
        std::sort(refs,refs+owners,std::owner_less<GraphLines::Texture>{});
    }
    ~Native() {
        groups.clear();
        for (auto& ref:refs) Check(ref.use_count()==1);
    }
    static void CheckErrors() {
        GraphLines::CheckSize(0x0aaaaaa8u);
        try { GraphLines::CheckSize(0x0aaaaaa9u); std::abort(); }
        catch (const std::length_error& e) { Check(std::string(e.what())=="map/set<T> too long"); }
    }
    U Size() const { return U(groups.size()); }
    void Erase(U first,U last) {
        auto end=std::next(groups.begin(),last);
        Check(groups.Erase(std::next(groups.begin(),first),end)==end);
    }
    GraphLines::Texture Key(U id,U texture) {
        return GraphLines::Texture(refs[id],reinterpret_cast<ID3DTextureSheet*>(std::uintptr_t(texture)));
    }
    void Append(U id,U texture,U edge) {
        AppendLineEdge(groups.For(Key(id,texture)),reinterpret_cast<CommandEdge*>(std::uintptr_t(edge)));
    }
    bool Insert(U id,U texture,U edge) {
        GraphLines::Lines temp;
        for (U i=0;i<3;++i,++edge) AppendLineEdge(temp,reinterpret_cast<CommandEdge*>(std::uintptr_t(edge)));
        return groups.Insert(Key(id,texture),temp);
    }
    void Show() {
        Print(Size());
        for (auto it=groups.end();it!=groups.begin();) {
            const auto& entry=*--it;
            auto* owner=std::lower_bound(refs,refs+owners,entry.first,std::owner_less<GraphLines::Texture>{});
            Print(U(owner-refs));
            Print(U(reinterpret_cast<std::uintptr_t>(entry.first.get())));
            for (auto* p:entry.second) Print(U(reinterpret_cast<std::uintptr_t>(p)));
        }
        for (auto& ref:refs) Print(U(ref.use_count()));
    }
};
} // namespace linegroups
int main(int argc,char** argv) { return linegroups::Run<linegroups::Native>(argc,argv); }
