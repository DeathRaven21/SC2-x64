#include "stock_lethal.h"
#include "stock_prison.h"
#include "stock_steamed.h"
#include "stock_cliff.h"
#include "stock_fact.h"
#include "stock_server.h"
#include "stock_prime.h"
#include "stock_great.h"
#include "stock_gate.h"
#include "stock_surface.h"
#include "stock_final.h"

namespace {
using namespace stockcampaign;

struct Trial {
    const Mission& mission;
    PlayCampaign play;
};
const Trial routes[]={
    {Lethal::mission,PlayRoute<Lethal>},
    {Prison::mission,PlayRoute<Prison>},
    {Steamed::mission,PlayRoute<Steamed>},
    {Cliff::mission,PlayRoute<Cliff>},
    {FactFinder::mission,PlayRoute<FactFinder>},
    {Server::mission,PlayRoute<Server>},
    {PrimeTime::mission,PlayRoute<PrimeTime>},
    {GreatLeap::mission,PlayRoute<GreatLeap>},
    {Gatekeeper::mission,PlayRoute<Gatekeeper>},
    {SurfaceTension::mission,PlayRoute<SurfaceTension>},
    {FinalCountdown::mission,PlayRoute<FinalCountdown>},
};
} // namespace

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        for (const auto& route:routes) {
            const auto& mission=route.mission;
            if (std::string(argv[2])!=mission.id) continue;
            unsigned previous=unsigned(mission.id[9]-'1');
            int result=RunCampaignMap(argv[1],mission,previous,nullptr,route.play,73531u);
            if (!result) std::printf("stockoperations passed %s\n",mission.id);
            return result;
        }
        throw std::runtime_error("unknown campaign route");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockoperations: %s\n",e.what());
        return 1;
    }
}
