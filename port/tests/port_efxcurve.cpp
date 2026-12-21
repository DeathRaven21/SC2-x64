#include "efxcurve_fixture.h"
#include "../src/moho/EmitterCurve.h"

namespace efxcurve {
struct Curve : Moho::SEfxCurve {};
static Moho::CMersenneTwister random;
void Seed(int64_t sec,unsigned ms) { random=Moho::EFX_CreateRandom(sec,ms); }
int Cursor() { return random.mIndex; }
Curve* Start() { return new Curve; }
void Finish(Curve* p) { delete p; }
void Assign(Curve* p,float range,const std::vector<Key>& keys) {
    Moho::REmitterBlueprintCurve source;
    source.mXRange=range;
    for (auto v:keys) {
        auto& key=source.mKeys.emplace_back();
        key.mX=v.x;
        key.mY=v.y;
        key.mZ=v.z;
    }
    p->Assign(source);
}
void Add(Curve* p,Key key) { p->Insert({key.x,key.y,key.z}); }
void Replace(Curve* p,unsigned i,Key key) { p->Replace(i,{key.x,key.y,key.z}); }
void Erase(Curve* p,unsigned i) { p->Erase(i); }
void Scale(Curve* p,float lo,float hi) { p->SetRange(lo,hi); }
double Eval(Curve* p,float x) { return p->Evaluate(x,random); }
void Check(Curve* p,Point q) {
    auto nearest=p->Nearest({q.x,q.y});
    std::printf("%u %u %u %d ",unsigned(p->mKeys.size()),unsigned(p->mKeys.capacity()),
                unsigned(nearest-p->mKeys.begin()),p->IsConstant());
    floats::Print(p->Range());
    floats::Print(p->mMinimum);
    floats::Print(p->mMaximum);
    floats::Print(p->Peak());
    for (const auto& v:p->mKeys) floats::Print(v);
}
}
int main(int argc,char** argv) { return efxcurve::Run(argc,argv); }
