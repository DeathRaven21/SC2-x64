#include "GameLightFx.h"
#include "SimVectorCount.h"
#include "lightfxsteps_fixture.h"

namespace lightfxsteps {
struct Native {
    Moho::GameLightFx::Sequence s;
    U Size() const { return U(s.steps.size()); }
    U Capacity() const { return U(s.steps.capacity()); }
    const void* First() const { return s.steps.data(); }
    Step At(U j) const { auto& item=s.steps.at(j);return {item.duration,item.color}; }
    void Append(Step item) { s.Append({item.duration,item.color}); }
    void Insert(U j,Step item) { s.Insert(j,{item.duration,item.color}); }
    void Clear() { s.steps.clear(); }
    void Erase(U a,U b) {
        auto next=s.steps.erase(s.steps.begin()+a,s.steps.begin()+b);
        Check(next==s.steps.begin()+a);
    }
    void Assign(const Native& source) { s=source.s; }
};
} // namespace lightfxsteps

int main(int argc,char** argv) {
    using namespace lightfxsteps;
    Check(Moho::SimVectorCount<8>(0x1fffffffu)==0x1fffffffu);
    Check(Moho::SimVectorAppendCapacity<8>(0x1ffffffeu)==0x1fffffffu);
    for (bool append:{false,true}) {
        bool caught=false;
        try {
            if (append) Moho::SimVectorAppendCapacity<8>(0x1fffffffu);
            else Moho::SimVectorCount<8>(0x20000000u);
        } catch (const std::length_error& e) { caught=!std::strcmp(e.what(),"vector<T> too long"); }
        Check(caught);
    }
    return Run<Native>(argc,argv);
}
