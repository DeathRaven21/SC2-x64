#include "SteamRating.h"
#include "ratingteams_fixture.h"
#include <map>
#include <iterator>

namespace ratingteams {
struct Native {
    std::map<int,Moho::SteamRatingMean> teams;
    explicit Native(bool) {}
    U Size() const { return U(teams.size()); }
    bool Insert(int k,float v,int count) {
        return teams.emplace(k,Moho::SteamRatingMean{v,count}).second;
    }
    void Add(int k,float v) { teams[k].Add(v); }
    void Find(int k) const {
        auto it=teams.find(k);
        if (it==teams.end()) std::printf(" E");
        else Show(k,Bits(it->second.value),it->second.count);
    }
    void Erase(U first,U last) {
        auto out=teams.erase(std::next(teams.begin(),first),std::next(teams.begin(),last));
        if (out!=teams.end()) Find(out->first);
        else std::printf(" E");
    }
    void Snapshot() const {
        std::printf(" M%u",Size());
        for (const auto& pair:teams) Show(pair.first,Bits(pair.second.value),pair.second.count);
        for (auto i=teams.rbegin();i!=teams.rend();++i) std::printf(" %d",i->first);
    }
};
} // namespace ratingteams
int main(int argc,char** argv) { return ratingteams::Run<ratingteams::Native>(argc,argv); }
