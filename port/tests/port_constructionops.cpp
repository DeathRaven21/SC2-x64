#include "constructionmaps_native.h"
#include "constructionops_fixture.h"
#include "gpg/RVectorType.h"

namespace constructionmaps {
struct Native : Maps {
    Native() {
        using Type=gpg::RVectorType<Strings>;
        constexpr U limit=0xffffffffu/12;
        Check(Type::CheckCount(limit)==limit);
        for (U n:{limit+1,0xffffffffu}) {
            try {
                Type::CheckCount(n);
                Check(false);
            } catch (const std::length_error& e) {
                Check(std::string(e.what())=="vector<T> too long");
            }
        }
    }
    void Exercise(Edit d) {
        Utility m;
        Fill(m,d);
        auto& v=m.mBuildingTypeToId;
        if (d.Reserve()) v.reserve(d.Factions()+d.Count()+3);
        auto* begin=v.data();
        v.insert(v.begin()+d.Position(),d.Count(),d.Extra());
        if (d.Reserve()) Check(v.data()==begin);
        Check(v==d.FinalMaps());
        decltype(m.mBuildingTypeToId){}.swap(v);
        Check(v.empty() && !v.capacity());

        auto& t=m.mTemplates;
        U n=U(t.size());
        auto first=std::next(t.begin(),d.First(n)),last=std::next(first,d.Remove(n));
        Check(t.erase(first,last)==last);
        auto expected=d.Remaining();
        Check(t.size()==expected.size());
        auto node=t.begin();
        for (auto& pair:expected) {
            Check(node!=t.end() && node->first==pair.first);
            Check(node->second==(pair.second ? &attrs.unit:nullptr));
            ++node;
        }
        Check(node==t.end());
        auto key=Data::Key(d.i);
        std::string{}.swap(key);
        Check(key.empty());
    }
};
} // namespace constructionmaps
int main(int argc,char** argv) {
    return constructionmaps::RunEdits<constructionmaps::Native>(argc,argv);
}
