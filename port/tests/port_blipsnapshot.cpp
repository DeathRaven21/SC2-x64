#include "blipsnapshot_fixture.h"
#include "../src/moho/SimFrame.h"
#include <cstdint>
#include <stdexcept>

namespace blipsnapshot {
using namespace Moho;
struct Native {
    decltype(SimFrame::mNewUnits) constants;
    decltype(STISnapshotVectors::mUnits) units;
    std::shared_ptr<int> refs[3]{std::make_shared<int>(),std::make_shared<int>(),std::make_shared<int>()};
    struct Temporary {
        STIUnitCreation c;
        STIUnitUpdate u;
        Temporary(Native& host,Sample s) {
            c.mEntity.mEntity=u.mId={s.word};
            c.mEntity.mBlueprint=reinterpret_cast<REntityBlueprint*>(std::uintptr_t(s.Id(1)));
            c.mEntity.mUnknown08=s.Id(2);
            c.mEntity.mUnknown0C=s.Flag(3);
            c.mUnit.mUnknown00=s.Flag(4);
            c.mUnit.mUnknown0C=s.Flag(6);
            c.mUnit.mUnknown1C=s.Flag(7);
            if (s.Flag(0)) c.mUnit.mStats={host.refs[0],reinterpret_cast<Stats<StatItem>*>(host.refs[0].get())};
            for (U i=0;i<3;++i) c.mUnit.mValues[i]=s.Value(i);
            u.mUnknown458=s.Id(3);
            auto& v=u.mData;
            v.mUnknown00={s.Id(4)};
            for (U i=0;i<2;++i) if (s.Flag(i+1))
                v.mPoses[i]={host.refs[i+1],reinterpret_cast<CAniPose*>(host.refs[i+1].get())};
            for (U i=0;i<s.Count();++i) AppendUnitId(v.mLocalIds[1],{s.Id(i)});
            char text[16];
            std::snprintf(text,sizeof text,"%x",s.word);
            v.mUnknown78[0]=text;
        }
    };
    void Seed(Sample s,U count,U room) {
        Temporary temp(*this,s);
        constants.reserve(room);units.reserve(room);
        constants.assign(count,temp.c);units.assign(count,temp.u);
    }
    void Insert(Sample s,U at,U source) {
        Temporary temp(*this,s);
        auto c=constants.insert(constants.begin()+at,source==constants.size()?temp.c:constants[source]);
        Check(c==constants.begin()+at);
        Out(c->mEntity.mEntity.value);
        auto u=units.insert(units.begin()+at,source==units.size()?temp.u:units[source]);
        Check(u==units.begin()+at);
        Out(u->mId.value);
    }
    void Show() {
        Out(U(constants.size()));
        for (auto& r:refs) Out(U(r.use_count()));
        for (auto& c:constants) {
            const auto& v=c.mUnit;
            Out(c.mEntity.mEntity.value);Out(U(std::uintptr_t(c.mEntity.mBlueprint)));
            Out(c.mEntity.mUnknown08);Out(c.mEntity.mUnknown0C);
            Out(v.mUnknown00);Out(bool(v.mStats));Out(v.mUnknown0C);
            Check(!v.mStats || static_cast<void*>(v.mStats.get())==refs[0].get());
            for (float x:v.mValues) Out(Bits(x));
            Out(v.mUnknown1C);
        }
        Out(U(units.size()));
        for (auto& u:units) {
            auto& v=u.mData;
            Out(u.mId.value);Out(u.mUnknown458);Out(v.mUnknown00.value);
            for (U i=0;i<2;++i) {
                Out(v.mPoses[i]?i+2:0);
                Check(!v.mPoses[i] || static_cast<void*>(v.mPoses[i].get())==refs[i+1].get());
            }
            auto& list=v.mLocalIds[1];
            Out(U(list.size()));
            for (auto id:list) Out(id.value);
            std::printf(" %s",v.mUnknown78[0].c_str());
        }
    }
    void End() {
        constants.clear();units.clear();
        for (auto& r:refs) { Out(U(r.use_count()));Check(r.use_count()==1); }
    }
};
} // namespace blipsnapshot

int main(int argc,char** argv) {
    decltype(Moho::SimFrame::mNewUnits) v;
    try { v.reserve(v.max_size()+1);return 3; }
    catch (const std::length_error&) {}
    return blipsnapshot::Run<blipsnapshot::Native>(argc,argv);
}
