#pragma once
#include "researchpanel_fixture.h"
#include <string>
#include <cstdio>

namespace researchrefresh {
using namespace researchpanel;
constexpr const char* wires[]{"prereq_beta_alpha","prereq_choice_alpha","prereq_choice_beta"};
constexpr const char* active="/ui/research/line_active.dds";
constexpr const char* inactive="off";
constexpr const char* prerequisites[]{
    "ResearchDefinitions.choice.PREREQUISITES='alpha,beta'",
    "ResearchDefinitions.choice.PREREQUISITES='  alpha,beta  '",
    "ResearchDefinitions.choice.PREREQUISITES='  alpha,beta'",
    "ResearchDefinitions.choice.PREREQUISITES='alpha,beta  '",
    "ResearchDefinitions.choice.PREREQUISITES='beta,alpha,alpha'"
};
inline void Paint(const char* line,const char* path) { std::printf("line:%s=%s ",line,path); }
inline void Refresh(const char* item) { std::printf("node:%s ",item); }
template<class Client> int Execute(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Plan p(i);
        Client client(p);
        Show(i);
        client.Update(i%5!=2);
        client.Update(true);
        std::puts("");
    }
    return 0;
}
} // namespace researchrefresh
