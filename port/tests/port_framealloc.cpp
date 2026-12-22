#include "../src/moho/DecalBuffer.h"
#include "../src/moho/ResearchCommand.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/SimVectorCount.h"
#include "framealloc_fixture.h"
#include <algorithm>
#include <deque>

namespace framealloc {
using namespace Moho;
struct Native {
    static void Back(U offset,U n,U shift,U seed) {
        std::deque<U> queue;
        for (U i=0;i<n+shift;++i) queue.push_back(seed*71+i);
        auto start=std::copy_backward(queue.begin(),queue.begin()+n,queue.end());
        Print(offset+U(start-queue.begin()));
        for (U v:queue) Print(v);
    }
    template<class T,U stride> static void Storage(U n) {
        std::vector<T> data;
        data.reserve(SimVectorCount<stride>(n));
        Print(U(data.capacity()));
    }
    static void Alloc(U n) {
        Storage<SSTIResearchCommandConstantData,12>(n);
        Storage<ResearchCmdId,4>(n);
        Storage<SDecalInfo,144>(n);
        Storage<STISceneRequest,16>(n);
        Storage<std::pair<EntId,std::shared_ptr<CAniPose>>,12>(n);
    }
    template<class T,U stride> static void Grow(U n) {
        std::vector<T> data;
        for (U i=0;i<n;++i) {
            if (data.size()==data.capacity()) data.reserve(SimVectorAppendCapacity<stride>(data.size()));
            data.emplace_back();
            Print(U(data.capacity()));
        }
    }
    static void Append(U n) {
        Grow<SSTIResearchCommandConstantData,12>(n);
        Grow<ResearchCmdId,4>(n);
        Grow<SDecalInfo,144>(n);
    }
    template<U stride> static void Limit() {
        constexpr U limit=0xffffffffu/stride;
        Check(SimVectorCount<stride>(limit)==limit);
        Check(SimVectorAppendCapacity<stride>(limit-1)==limit);
        Check(SimVectorAppendCapacity<stride>(limit-2)==limit-1);
        try { (void)SimVectorCount<stride>(limit+1);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
        try { (void)SimVectorAppendCapacity<stride>(limit);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
    static void Limits() { Limit<12>();Limit<4>();Limit<144>();Limit<16>(); }
};
} // namespace framealloc
int main(int argc,char** argv) {
    return framealloc::Cases<framealloc::Native>(argc,argv);
}
