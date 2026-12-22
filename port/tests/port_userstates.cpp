#include "userlist_native.h"
#include "userstates_fixture.h"

namespace userlist {
struct Form : Native {
    void Test(U i) {
        States s{i};
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mDead=s.Dead(j);
            for (U k:{0,1,3}) u.mUnitVariable.mFlags68[k]=s.Flag(j,k);
            u.mLayer=ELayer(s.Layer(j));
            u.mUnitVariable.mUnknown20=std::int64_t(s.High(j))<<32;
        }
        Submit(modes);
        Session(i%7!=0);
        Submit(calls);
        Session(true);
    }
};
} // namespace userlist
int main(int argc,char** argv) { return userlist::Run<userlist::Form>(argc,argv); }
