#include "recondetect_fixture.h"
#include "../src/moho/ReconDetection.h"
#include "../src/moho/Unit.h"
#include <stdexcept>
#include <utility>
#include <vector>

namespace recondetect {
struct Native {
    Moho::Unit units[9];
    std::vector<Moho::ReconDetection> requests;
    Native(U reserve) { requests.reserve(reserve); }
    void Append(Request r) { requests.push_back({units+r.id,bool(r.decoy),r.mask}); }
    void Insert(U at,U index) {
        auto item=requests.insert(requests.begin()+at,requests.at(index));
        Check(item==requests.begin()+at);
    }
    void Show() {
        auto range=std::make_pair(requests.begin(),requests.end());
        std::printf(" [%u]",U(requests.size()));
        for (auto i=range.first;i!=range.second;++i)
            Request{U(i->unit-units),i->fake,i->flags}.Show();
    }
};
} // namespace recondetect

int main(int argc,char** argv) {
    std::vector<Moho::ReconDetection> items;
    try { items.reserve(items.max_size()+1);return 3; }
    catch (const std::length_error&) {}
    return recondetect::Run<recondetect::Native>(argc,argv);
}
