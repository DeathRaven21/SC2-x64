#include "matchrows_fixture.h"
#include "../src/moho/MatchmakingRows.h"
#include "../src/moho/UIScene.h"

namespace matchrows {
using namespace Moho;
struct Native {
    MatchmakingRows rows;
    ui::Element nodes[6];
    explicit Native(U) {}
    ui::Element* Ptr(U id) { return id?&nodes[id-1]:nullptr; }
    U Index(ui::Element* p) { return p?U(p-nodes)+1:0; }
    U Size() const { return U(rows.names.size()); }
    void Put(U id,U p,U q,const std::string& name,U hint,U mode) {
        int key=int(id);
        if (!mode) {
            Row(id,Index(rows.Name(key)),Index(rows.Selection(key)),rows.Background(key));
            rows.Name(key)=Ptr(p);
            rows.Selection(key)=Ptr(q);
            rows.Background(key)=name;
        } else {
            auto insert=[=](auto& map,const auto& value) {
                if (mode==1) map.emplace_hint(std::next(map.begin(),hint),key,value);
                else map.emplace(key,value);
            };
            insert(rows.names,Ptr(p));
            insert(rows.selected,Ptr(q));
            insert(rows.backgrounds,name);
        }
    }
    void Dump() {
        Check(rows.names.size()==rows.selected.size() && rows.names.size()==rows.backgrounds.size());
        for (auto& [k,v]:rows.names) Row(U(k),Index(v),Index(rows.selected.at(k)),rows.backgrounds.at(k));
    }
    void Erase(U begin,U end) {
        auto erase=[=](auto& map) {
            auto it=map.erase(std::next(map.begin(),begin),std::next(map.begin(),end));
            std::printf(" next%08x",it==map.end()?~0u:U(it->first));
        };
        erase(rows.names);
        erase(rows.selected);
        erase(rows.backgrounds);
    }
};
} // namespace matchrows
int main(int argc,char** argv) {
    int result=matchrows::Run<matchrows::Native>(argc,argv);
    for (unsigned i:{0,1,2}) {
        try {
            if (i!=2) Moho::ui::CheckMapSize<8>(0x1ffffffe);
            else Moho::ui::CheckMapSize<32>(0x7fffffe);
            matchrows::Check(false);
        } catch (const std::length_error& e) { std::puts(e.what()); }
    }
    return result;
}