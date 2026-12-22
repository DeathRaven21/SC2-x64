#include "SteamRating.h"
#include "steamrating_fixture.h"

namespace steamrating {
struct Native {
    Moho::SteamRatingMean mean;
    void Pair(float& a,float& b,bool won) { Moho::AdjustSteamRatings(a,b,won); }
    void Add(float v) { mean.Add(v); }
    float Mean() const { return mean.value; }
    int Count() const { return mean.count; }
};
} // namespace steamrating
int main(int argc,char** argv) { return steamrating::Run<steamrating::Native>(argc,argv); }
