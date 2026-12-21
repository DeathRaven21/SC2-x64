#pragma once
#include "userorders_fixture.h"
#include <initializer_list>

namespace userarmylua {
using userorders::U;
using userorders::Show;
using userorders::Wire;

struct Plan {
    explicit Plan(U n):index(n),source(n%19==18?255:n%253),sender((n*3)%200),
        tech(n%5==4?0x80000000u:50+n),beat(n%2?0xfffffffeu:n+31),
        focus(n%17==16?~0u:n%2),army(2+n%6),sources(n%7==3?0:n%7==6?2:1) {}
    U index,source,sender,tech,beat,focus,army,sources;
};
template<class Client> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):192;
    for (int i=0;i<n;++i) {
        Plan p(i);
        Client driver(p);
        char id[90];
        std::snprintf(id,sizeof(id),"key=%u cost=%u",p.tech,4+p.index%9);
        driver.Run(id);
        U k=0;
        for (const char* script:{
                "IssueResearchCommand(key, cost)",
                "IssueResearchCommand(key, 1.9, 1.75, true)",
                "IssueResearchCommand(key+1024, 99, 0, false)",
                "IssueResearchCommand(key, '9', nil, false)",
                "IssueResearchCommand(key, 7, 3)",
                "IssueResearchCommand(key, 4, 1, 0)",
                "IssueArmyCommand('ARMYCOMMAND_None', 17)",
                "IssueArmyCommand('ARMYCOMMAND_Ability', 9)",
                "IssueArmyCommand('ARMYCOMMAND_Ability', {3,7,8})",
                "IssueArmyCommand('ARMYCOMMAND_Ability', 'support')",
                "IssueArmyCommand('ARMYCOMMAND_Ability', nil)"}) {
            Show(i);Show(k++);
            driver.Run(script);
            driver.Read();
            std::putchar('\n');
        }
    }
    return 0;
}
} // namespace userarmylua
