#include <algorithm>
#include "sti_sound.h"
#include <stdexcept>

namespace sounds {
using namespace Moho;
struct Native {
    STISoundRequests q;

    void Reserve(U n) { ReserveSoundRequests(q,n); }
    void Add(U i,U mode,U index,bool alias) {
        const auto s=Name(i);
        STISoundRequest value(s.c_str());
        Check(value.mName==s && !value.mKind && value.mUnknown2C==-1 && !value.mArmy &&
              !value.mHero && !value.mFlag35 && value.mEntity.value==0xf0000000u);
        Fill(value,i);
        const auto& request=alias ? q[i%q.size()] : value;
        if (mode<2) AppendSoundRequest(q,request);
        else {
            const auto it=InsertSoundRequest(q,index,request);
            Check(it==q.begin()+index);
        }
    }
    void Counts() const {
        Show(U(q.size()));
        Show(U(q.capacity()));
    }
    void Results(U i) const {
        for (const auto& item:q) Trace(item);
        STISoundRequests copy(q);
        std::fill(copy.begin(),copy.begin()+2,q[i%q.size()]);
        std::copy_backward(copy.begin(),copy.end()-2,copy.end());
        for (const auto& item:copy) Trace(item);
    }
};
} // namespace sounds

int main(int argc,char** argv) {
    sounds::Native d;
    try { d.Reserve(0x4444445); std::abort(); } catch (const std::length_error&) {}
    try { d.Add(1,2,1,false); std::abort(); } catch (const std::out_of_range&) {}
    sounds::Cases<sounds::Native>(argc>1 ? std::atoi(argv[1]) : 256);
}
