#pragma once
#include "userorders_fixture.h"

namespace userlist {
using userorders::U;
using userorders::Wire;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"unit list check at %u\n",line);
        std::abort();
    }
}
constexpr const char* init=R"lua(
a={id=1} b={id=2} c={id=3}
function listtext(t)
    if t==nil then return '-' end
    local s=''
    for _,u in ipairs(t) do s=s..u.id end
    return '['..s..']'
end
)lua";

template<class Test> int Run(int argc,char** argv) {
    Test form;
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (U i=0;i<n;++i) {
        form.Beat(i+1);
        form.Test(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace userlist
