#include "../src/moho/ConstructionController.h"
#include "constructcargo_fixture.h"
#include <iterator>

namespace cargo {
using namespace Moho;
static void Case(Plan p) {
    UserUnit units[3];
    for (U k=0;k<3;++k) units[k].mId={k+1};
    std::printf("%u ",p.n);
    {
        ui::ConstructionHost host;
        ui::ConstructionController panel(host);
        auto& rows=panel.cargo;
        Check(rows.empty());
        for (U i=0;i<p.Size();++i) {
            auto key=p.Key(i);
            ui::ConstructionController::Cargo source;
            source.count=p.Count(i);
            for (U k=0;k<3;++k)
                if (p.Passenger(i,k)) source.passengers.try_emplace(&units[k],&units[k]);
            auto pair=std::make_pair(key.c_str(),source);
            source.passengers.clear();
            decltype(panel.cargo)::value_type node(pair);
            pair.second.passengers.clear();
            std::printf("%u",U(rows.insert(node).second));
        }
        auto print=[](const auto& row) { Value(row.first.c_str(),row.second.count,U(row.second.passengers.size())); };
        auto dump=[&] {
            std::printf("|%u",U(rows.size()));
            for (const auto& row:rows) print(row);
            std::printf("|");
            for (auto it=rows.rbegin();it!=rows.rend();++it) print(*it);
        };
        dump();
        auto [first,last]=p.Range(U(rows.size()));
        auto result=rows.erase(std::next(rows.begin(),first),std::next(rows.begin(),last));
        std::printf(" ->");
        if (result==rows.end()) std::printf(" end");
        else print(*result);
        dump();
    }
    for (auto& unit:units) Check(!static_cast<UserEntity&>(unit).mWeakHead);
    std::puts("");
}
} // namespace cargo

int main(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) cargo::Case({cargo::U(i)});
}
