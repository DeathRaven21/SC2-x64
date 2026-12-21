#pragma once
#include "brainperson_fixture.h"
#include "../src/moho/AiPersonality.h"
#include "../src/moho/AiPersonalityArchive.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Sim.h"

namespace brainperson {
using namespace Moho;
using namespace gpg;

inline void Fill(CAiPersonality& p,Sim& sim,const Sample& d) {
    p.mSim=d.Sim()?&sim:nullptr;
    p.mPersonalityName=d.Text(0,0);
    p.mChatPersonality=d.Text(0,1);
    U k=0;
    auto pairs=[&](auto& values) {
        for (auto& v:values) {
            v.first=d.Value(k++);
            v.second=d.Value(k++);
        }
    };
    pairs(p.mPreferences);
    pairs(p.mUnitEmphasis);
    pairs(p.mBehaviour);
    p.mWeight=d.Value(k);
    for (U j=0;j<d.Size(1);++j) p.mFavouriteStructures.push_back(d.Text(1,j));
    for (U j=0;j<d.Size(2);++j) p.mFavouriteUnits.push_back(d.Text(2,j));
}

inline void Verify(CAiPersonality& p,Sim& sim,const Sample& d) {
    Require(p.mSim==(d.Sim()?&sim:nullptr));
    Require(p.mPersonalityName==d.Text(0,0) && p.mChatPersonality==d.Text(0,1));
    U k=0;
    auto pairs=[&](const auto& values) {
        for (const auto& v:values) {
            Require(v.first==d.Value(k++));
            Require(v.second==d.Value(k++));
        }
    };
    pairs(p.mPreferences);
    pairs(p.mUnitEmphasis);
    pairs(p.mBehaviour);
    Require(p.mWeight==d.Value(k));
    Require(p.mFavouriteStructures.size()==d.Size(1) && p.mFavouriteUnits.size()==d.Size(2));
    for (U j=0;j<d.Size(1);++j) Require(p.mFavouriteStructures[j]==d.Text(1,j));
    for (U j=0;j<d.Size(2);++j) Require(p.mFavouriteUnits[j]==d.Text(2,j));
}
} // namespace brainperson