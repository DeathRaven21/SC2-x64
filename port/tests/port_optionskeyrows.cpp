#include "../src/moho/OptionsKeyRows.h"
#include "optionskeyrows_fixture.h"

namespace optionskeyrows {
struct Native {
    Moho::OptionsKeyRows labels;
    explicit Native(U) {}
    U Size() const { return U(labels.rows.size()); }
    void Add(int pos,const std::string& key,const std::string& action,U) {
        auto it=labels.Add(pos,{key,action});
        Check(it->first==pos && it->second.binding==key && it->second.action==action);
    }
    void Dump() {
        for (auto& [pos,row]:labels.rows) Entry(pos,row.binding.c_str(),row.action.c_str());
    }
    void Erase(U start,U end) {
        auto& rows=labels.rows;
        auto it=rows.erase(std::next(rows.begin(),start),std::next(rows.begin(),end));
        if (it==rows.end()) std::printf(" end");
        else Entry(it->first,it->second.binding.c_str(),it->second.action.c_str());
    }
};
} // namespace optionskeyrows
int main(int argc,char** argv) {
    int result=optionskeyrows::Run<optionskeyrows::Native>(argc,argv);
    try {
        Moho::ui::CheckMapSize<60>(0x4444443);
        optionskeyrows::Check(false);
    } catch (const std::length_error& e) { std::puts(e.what()); }
    return result;
}
