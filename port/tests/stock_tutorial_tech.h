#pragma once

namespace stocktutorial {
// SC2_CA_TUT_02 gives the total cost of the three unlocked technologies.
// CampaignBranch charges four points for Assault Bot. Only the last two
// purchases count toward the objective.
struct LessonPurchase {
    const char* id;
    int before,after;
    const char* progress;
};
inline constexpr LessonPurchase researchLesson[]={
    {"ULB_RANGE",10,7,"(0/2)"},
    {"ULU_ARTILLERY",7,4,"(1/2)"},
    {"ULU_ASSAULTBOT",4,0,"(2/2)"}
};
} // namespace stocktutorial
