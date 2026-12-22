#include "customaioptions_fixture.h"
#include "../src/moho/CustomAIOptions.h"
#include <algorithm>
#include <iterator>

namespace customaioptions {
using namespace Moho;
using namespace Moho::UICustomAI;
using floats::Bits;
using floats::FromBits;
struct Native {
    OptionRanges range;
    OptionSelection selection;
    void SetBounds(U lo,U hi) { range.SetBounds(FromBits(lo),FromBits(hi)); }
    void Set(U n) { range.Set(FromBits(n)); }
    void Bounds() const {
        std::printf(" %08x/%08x/%08x",Bits(range.minimum),Bits(range.maximum),Bits(range.value));
    }
    void AddName(const std::string& s) { selection.AddName(s); }
    void AddValue(const std::string& s) { selection.AddValue(s); }
    int Find(const std::string& s) const { return selection.FindValue(s); }
    void Select(const std::string& s) { selection.Select(s); }
    void Selected() const {
        std::printf(" %d",selection.SelectedIndex());
        Text(selection.Selected());
    }
    void SetDefault(U k,U v) {
        range.SetDefault(ECustomAIDiff(k),FromBits(v));
        selection.SetDefault(ECustomAIDiff(k),int(v));
    }
    void GetDefault(U k) const {
        std::printf(" %08x/%08x",Bits(range.Default(ECustomAIDiff(k))),U(selection.Default(ECustomAIDiff(k))));
    }
    void Insert(U k,U v,U at) {
        auto& a=range.defaults;
        auto& b=selection.defaults;
        at%=a.size()+1;
        auto i=a.emplace_hint(std::next(a.begin(),at),ECustomAIDiff(k),FromBits(v));
        auto j=b.emplace_hint(std::next(b.begin(),at),ECustomAIDiff(k),int(v));
        Check(i->first==j->first && Bits(i->second)==U(j->second));
        Entry(i->first,Bits(i->second));
    }
    void Copy(U) const {
        OptionRanges copy=range;
        std::printf(" %08x/%08x/%08x",Bits(copy.minimum),Bits(copy.maximum),Bits(copy.value));
        std::printf(" copy%u",U(copy.defaults.size()));
        for (auto& value:copy.defaults) Entry(value.first,Bits(value.second));
        copy.defaults.clear();
    }
    void Erase(U start,U stop) {
        auto& a=range.defaults;
        auto& b=selection.defaults;
        start%=a.size()+1;stop%=a.size()+1;
        if (stop<start) std::swap(start,stop);
        auto i=a.erase(std::next(a.begin(),start),std::next(a.begin(),stop));
        auto j=b.erase(std::next(b.begin(),start),std::next(b.begin(),stop));
        Check((i==a.end())==(j==b.end()));
        if (i!=a.end()) Check(i->first==j->first);
        std::printf(" erase%08x",i==a.end()?~0u:U(i->first));
    }
    void Dump() const {
        std::printf(" maps%u",U(range.defaults.size()));
        for (auto& e:range.defaults) Entry(e.first,Bits(e.second));
        for (auto& e:selection.defaults) Entry(e.first,U(e.second));
    }
};
} // namespace customaioptions

int main(int argc,char** argv) {
    int result=customaioptions::Run<customaioptions::Native>(argc,argv);
    for (int i=0;i<2;++i) {
        Moho::UICustomAI::CheckMapSize<8>(0x1ffffffdu);
        try { Moho::UICustomAI::CheckMapSize<8>(0x1ffffffeu);std::abort(); }
        catch (const std::length_error& error) { std::puts(error.what()); }
    }
    return result;
}