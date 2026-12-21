#pragma once
#include "../src/moho/SkirmishVectors.h"
#include "blueprint_vector.h"

namespace abilityvec {
using namespace Moho;
inline void SetText(std::string& text,U code,U index,bool fill) {
    if (fill) text=Label(code,index);
    Check(text==Label(code,index));
}
inline void Strings(std::vector<std::string>& texts,U code,bool fill) {
    if (fill) texts.resize(code%4);
    Check(texts.size()==code%4);
    for (U j=0;j<code%4;++j) SetText(texts[j],code,j,fill);
}
inline void Sample(RAiSkirmishCondition& c,U code,bool fill) {
    if (fill) {
        c.mConditionType=ESkirmishConditionType(code%68);
        c.mConditionIntegerOne=int(code);
        auto& s=c.mConditionCategoryOne.mSet;
        s.ResetStorage();
        s.Add(code%64);
        s.Add(code%64+150);
    }
    Check(c.mConditionType==int(code%68) && c.mConditionIntegerOne==int(code));
    Check(c.mConditionCategoryOne.mSet.Count()==2);
    SetText(c.mConditionStringOne,code,0,fill);
    SetText(c.mConditionStringTwo,code,1,fill);
    SetText(c.mConditionCategoryStringOne,code,2,fill);
    SetText(c.mConditionCategoryStringTwo,code,3,fill);
}
inline void Sample(RSkirmishFactoryPlatoon& p,U code,bool fill) {
    SetText(p.mUnitId,code,0,fill);
    if (fill) p.mNumToBuild=int(code);
    Check(p.mNumToBuild==int(code));
}
inline void Sample(RAiSkirmishEventBlueprint& e,U code,bool fill) {
    if (fill) {
        e.mEventType=ESkirmishEventType(code%11);
        e.mMinimum=int(code);
    }
    SetText(e.mCategoryString,code,0,fill);
    Strings(e.mEventStrings,code,fill);
    SetText(e.mResType,code,1,fill);
    Check(e.mEventType==int(code%11) && e.mMinimum==int(code));
}
inline void Sample(RArchetypeResearchPlan& p,U code,bool fill) {
    Strings(p.mResearchItems,code,fill);
    if (fill) p.mNavalResearchPriority=int(code);
    Check(p.mNavalResearchPriority==int(code));
}
inline void Sample(RArchetypeEconomyItem& p,U code,bool fill) {
    if (fill) {
        p.mResourceType=ESkirmishResourceType(code%10);
        p.mMassCap=float(code);
    }
    Check(p.mResourceType==int(code%10) && p.mMassCap==float(code));
}
inline void Sample(RArchetypeNeuralPlatoonItem& p,U code,bool fill) {
    if (fill) {
        p.mPlatoonTaskType=ESkirmishPlatoonTaskType(code%38);
        p.mAggressiveness=float(code);
    }
    Check(p.mPlatoonTaskType==int(code%38) && p.mAggressiveness==float(code));
}
template<class T>
void Sample(std::vector<T>& v,U code,bool fill) {
    if (fill) v.resize(code%4);
    Check(v.size()==code%4);
    for (U j=0;j<code%4;++j) Sample(v[j],code+j,fill);
}
template<template<class> class Fixture>
void Run(U n,const char* path) {
    SKIRMISH_RegisterVectors();
    gpg::SER_RunHelpers();
    Cases<Fixture<RAiSkirmishCondition>,8>(n,path,0);
    Cases<Fixture<std::vector<RAiSkirmishCondition>>,8>(n,path,1);
    Cases<Fixture<RSkirmishFactoryPlatoon>,8>(n,path,2);
    Cases<Fixture<std::vector<RSkirmishFactoryPlatoon>>,8>(n,path,3);
    Cases<Fixture<RAiSkirmishEventBlueprint>,8>(n,path,4);
    Cases<Fixture<RArchetypeResearchPlan>,8>(n,path,5);
    Cases<Fixture<RArchetypeEconomyItem>,8>(n,path,6);
    Cases<Fixture<RArchetypeNeuralPlatoonItem>,8>(n,path,7);
}
} // namespace abilityvec
