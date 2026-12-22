#include "user_list.h"
#include "../userstates_fixture.h"

namespace userlist {
struct Form : Original {
    void Test(U i) {
        States s{i};
        for (U j=0;j<3;++j) {
            U p=units[j].Address();
            Byte(p+0x15d)=s.Dead(j);
            for (U k:{0,1,3}) Byte(p+0x290+k)=s.Flag(j,k);
            Word(p+0x124)=s.Layer(j);
            Word(p+0x24c)=s.High(j);
        }
        Submit(modes);
        Session(i%7!=0);
        Submit(calls);
        Session(true);
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    userlist::Prepare({0x108de80,0x108dea0,0x108deb0,0x108dec0,0x108ded0,
                       0x108dee0,0x108def0,0x108df00,0x108df10});
    return userlist::Run<userlist::Form>(argc,argv);
}
