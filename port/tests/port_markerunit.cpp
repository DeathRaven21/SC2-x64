#include "markerunit_fixture.h"
#include "../src/moho/CommandMarkers.h"

int main(int argc,char** argv) {
    return markerunit::Run(argc>1?std::atoi(argv[1]):512,[](const auto& diffuse,const auto& normal) {
        auto m=Moho::draw::CommandMarkers::Material(diffuse,normal);
        if (!m.mShaderMacros.empty() || m.mSetOrdinal) std::abort();
        for (auto* p:{&m.mMaskName,&m.mMaskSampler,&m.mTeamName,&m.mTeamSampler,
                      &m.mRampName,&m.mRampSampler,&m.mDamageSampler,&m.mDetailSampler,
                      &m.mEffectName,&m.mEffectSampler}) if (!p->empty()) std::abort();
        std::printf("%s|%s|%s|%s|%s|%s|%s\n",m.mShaderFile.c_str(),m.mShaderPrefix.c_str(),
                    m.mShaderState.c_str(),m.mDiffuseName.c_str(),m.mDiffuseSampler.c_str(),
                    m.mNormalName.c_str(),m.mNormalSampler.c_str());
    });
}
