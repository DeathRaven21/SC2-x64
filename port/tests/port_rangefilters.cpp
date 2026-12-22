#include "rangefilters_fixture.h"
#include "../src/moho/RangeRenderer.h"
#include "../src/moho/SimVectorCount.h"

namespace rangefilters {
using namespace Moho;
struct Native {
    RangeRenderer value;
    unsigned helpers[4]{};
    U trial;
    explicit Native(U i):trial(i) { Check(value.active.empty() && value.filters.empty() && value.featherOut==-1); }
    void Define(const std::string& name,const Values& v,bool wrapper) {
        EntityCategory category;
        category.mHelper.mRules=v.helper?reinterpret_cast<RRuleGameRules*>(helpers+v.helper):nullptr;
        category.mSet.mFirstWord=v.first;
        auto& words=category.mSet.mWords;
        words.resize(v.words.size(),0u);
        std::copy(v.words.begin(),v.words.end(),words.begin());
        draw::Point2 inner{v.inner[0],v.inner[1]},outer{v.outer[0],v.outer[1]};
        if (wrapper) SetOverlayFilter(value,name,category,v.normal,v.selected,v.rollover,inner,outer,v.cutout);
        else value.Define(name,category,v.normal,v.selected,v.rollover,inner,outer,v.cutout);
    }
    void Record(const RangeFilter& filter) {
        auto* helper=reinterpret_cast<unsigned*>(filter.categories.mHelper.mRules);
        const auto& set=filter.categories.mSet;
        const auto& words=set.mWords;
        float data[16];
        std::memcpy(data,&filter.normal,16);
        std::memcpy(data+4,&filter.selected,16);
        std::memcpy(data+8,&filter.rollover,16);
        std::memcpy(data+12,&filter.inner,8);
        std::memcpy(data+14,&filter.outer,8);
        Report(filter.name,helper?unsigned(helper-helpers):0,set.mFirstWord,
               words.begin(),words.end(),data,filter.cutout);
    }
    void Filters() {
        for (const auto& [key,filter]:value.filters) {
            Check(key==filter.name);
            Record(filter);
        }
    }
    void Select(const std::vector<std::string>& names) { value.SetActive(names); }
    void Active() {
        Print(U(value.active.size()));
        Print(U(value.active.capacity()));
        for (const auto& filter:value.active) Record(filter);
    }
    void Insert(U at,U alias) { value.Insert(at,value.active[alias]); }
    void Erase(U first,U last) {
        auto end=std::next(value.filters.begin(),last);
        Check(value.filters.erase(std::next(value.filters.begin(),first),end)==end);
    }
    void Copies() {
        auto it=std::next(value.filters.begin(),trial%12);
        auto copy=it->second;
        auto pair=std::make_pair(it->first,copy);
        auto result=value.filters.insert(pair);
        Check(result.first==it && !result.second);
        Record(pair.second);
    }
    struct Sheet : ID3DVertexSheet {
        void Release() override { std::printf("release 35 ");delete this; }
        unsigned GetCount() const override { return 0; }
        void Bind() override { std::abort(); }
        void Unbind() override { std::abort(); }
    };
    template<class T> static void Set(U i,std::shared_ptr<T>& handle) {
        handle=std::shared_ptr<T>(nullptr,[i](T*) { std::printf("release %u ",i); });
    }
    void Release() {
        for (U i=0;i<32;++i) Set(i,value.instances[i]);
        Set(32,value.format);Set(33,value.geometry);Set(34,value.indices);
        value.quad.sheet.reset(new Sheet);
        value.vertexCount=333;value.indexCount=75;value.pass=31;value.nextInstance=22;
        if (trial%4>=2) {
            value.Reset();value.Reset();
            Check(!value.vertexCount && !value.indexCount);
            Check(value.pass==31 && value.nextInstance==22);
        } else {
            Set(36,value.targets[0]);Set(37,value.targets[1]);
        }
    }
    static void Limits() {
        RangeRenderer::CheckFilterCount(0x1745d15);
        try { RangeRenderer::CheckFilterCount(0x1745d16);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"map/set<T> too long")); }
        try { SimVectorAppendCapacity<0x90>(0x1c71c71);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace rangefilters

int main(int argc,char** argv) { return rangefilters::Run<rangefilters::Native>(argc,argv); }
