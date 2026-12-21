#pragma once
#include "entity_category.h"
#include "../rulecategories_fixture.h"

namespace rulecategories {
using namespace category32;
struct Strings {
    reftest::Text values[6];
    void Set(U obj,const Names& names) {
        Check(names.size()<=6);
        for (unsigned i=0;i<names.size();++i)
            values[i].assign(names[i].data(),names[i].size());
        Word(obj+4)=P(values);
        Word(obj+8)=Word(obj+12)=P(values+names.size());
    }
};
struct Fixture {
    U raw[0x1f8/4]{0x135e86c},p=P(raw),categories[16]{},entries[140]{},n=0;
    U records[140][0x70/4]{};
    alignas(8) U target[0x900/4]{};
    Category& Build() { return *reinterpret_cast<Category*>(P(target)+0x578); }
    Category& Exclude() { return *reinterpret_cast<Category*>(P(target)+0x3a8); }
    Fixture() {
        Word(p+0x1ec)=Call(0x605b90,{0,0,0,0,0,p},{P(categories)});
        Word(p+0x1e0)=Word(p+0x1e4)=P(entries);
        Word(p+0x1e8)=P(entries+140);
        Build().Init(); Exclude().Init();
        Build().helper=Exclude().helper=p;
    }
    ~Fixture() {
        Build().Reset(); Exclude().Reset();
        Call(0x5d1a80,{P(categories)});
    }
    void Add(const std::string& id,const Names& names,const char* group) {
        U obj=P(records[n]);
        entries[n]=obj;
        Word(obj+0x5c)=n++;
        Word(p+0x1e4)+=4;
        Word(obj+8+24)=15;
        Call(0x405770,{0,obj+8},{P(id.data()),U(id.size())});
        Strings strings;
        strings.Set(obj+0x60,names);
        Call(0x5ad700,{0,obj},{p,P(group)});
        Call(0x4034a0,{0,obj+8});
    }
    void Show(Category& cat) { Trace(cat.helper==p,cat.first,cat.begin,U(cat.end-cat.begin)); }
    void Lookup(const char* value) {
        auto* cat=reinterpret_cast<Category*>(Call(0x5b6f90,{0,p},{P(value)}));
        Show(*cat);
    }
    void Parse(const char* value) {
        Category cat{};
        Check(Call(0x5b7040,{0,p},{P(&cat),P(value)})==P(&cat));
        Show(cat);
        cat.Reset();
    }
    void Apply(const Names& build,const Names& exclude) {
        Strings options,blocked;
        options.Set(P(target)+0x558,build);
        blocked.Set(P(target)+0x398,exclude);
        Call(0x5b4a80,{0,0,0,0,P(target)},{p});
        Show(Build()); Show(Exclude());
    }
};
}
