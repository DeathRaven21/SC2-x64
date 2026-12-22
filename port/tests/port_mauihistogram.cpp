#include "mauiframe_native.h"
#include "mauihistogram_fixture.h"
#include "../src/moho/MauiHistogram.h"

namespace mauitest {
struct Native : FrameRoot {
    CMauiHistogram* child=nullptr;
    Native() { MAUI_RegisterHistogramMethods(vm.Get()); }
    void Direct() {
        auto probe=Global("probe");
        Check(probe.Push() && LuaLength(vm.Get(),-1)==5);
        lua_pop(vm.Get(),1);
        auto source=Values({0xdeadbeef,2,{0x7f891234,0x7f800000}});
        MauiHistogramSeries row(source);
        Check(row.color==source.color && Bits(row.samples[0])==0x7fc91234 && Bits(row.samples[1])==0x7f800000);
        row=source;
        Check(Bits(row.samples[0])==0x7f891234);
        CMauiHistogram manual(Global("manual"));
        Check(!manual.mParent && !manual.mXIncrement && !manual.mYIncrement);
        manual.SetXIncrement(-42);
        manual.SetYIncrement(55);
        Check(manual.mXIncrement==-42 && manual.mYIncrement==55);
    }
    void BindChild() {
        child=dynamic_cast<CMauiHistogram*>(frame->Next(frame.get()));
        Check(child);
        auto ref=child->GetDerivedObjectRef();
        Check(ref.mType==child->GetClass() && ref.mObj==child);
        Check(std::strcmp(ref.mType->GetName(),"CMauiHistogram")==0);
    }
    static MauiHistogramSeries Values(const Series& s) {
        MauiHistogramSeries a;
        a.color=s.color;
        a.samples.resize(s.n);
        if (s.n) std::memcpy(a.samples.data(),s.bits,4*s.n);
        return a;
    }
    void Add(const Series& s) { child->AddSeries(Values(s)); }
    void Insert(U i,const Series& s) { child->InsertSeries(i,Values(s)); }
    void Alias(U index,U source) { child->InsertSeries(index,child->mSeries[source]); }
    void Erase(U first,U last) { child->EraseSeries(first,last); }
    void Clear() { child->ClearSeries(); }
    void Snapshot(Summary& digest) {
        digest.Add(child->mXIncrement);digest.Add(child->mYIncrement);
        digest.Add(U(child->mSeries.size()));digest.Add(U(child->mSeries.capacity()));
        for (auto& a:child->mSeries) {
            digest.Add(a.color);digest.Add(U(a.samples.size()));digest.Add(U(a.samples.capacity()));
            for (auto value:a.samples) digest.Add(Bits(value));
        }
    }
    void Draw() {
        Target target;
        geometry={};
        child->Draw(target,0);
        Check(!geometry.count);
        dump=true;
        child->Dump();
        dump=false;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    mauitest::Sink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return mauitest::HistogramCases<mauitest::Native>(argc,argv);
}
