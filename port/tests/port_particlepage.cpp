#include "particle_stream_probe.h"
#include "particlepage_fixture.h"

namespace pagetest {
using namespace stream64;

static void ExerciseVector() {
    std::vector<ParticleLifetime> a;
    for (int i=0;i<10;++i) a.insert(a.begin(),{float(i),float(i+2)});
    a.reserve(16);
    a.insert(a.begin()+2,{1,2});
    a.insert(a.end(),{3,4});
    Print(Hash(a.data(),a.size()*sizeof(a.front())));
}

void ParticleTest(const Case& c) {
    ExerciseVector();
    ParticleBuffer buffer(c.capacity);
    ParticlePage page(buffer);
    auto upload=[&](const auto& data,float time,bool fail) {
        failParticle=fail;
        std::vector<SWorldParticle> pending(data.size());
        for (U i=0;i<data.size();++i)
            std::memcpy(static_cast<void*>(&pending[i]),data[i].values,112);
        std::size_t next=c.seed%3;
        page.Upload(time,pending,next);
        State(page.First(),page.Written(),page.Times().data(),U(next));
        page.Draw();
    };
    auto prune=[&](int t) {
        bool expired=page.Expired(t);
        Advance(expired,page.First());
        page.Draw();
    };
    upload(c.first,c.time,c.seed%13==3);
    prune(int(c.time));
    upload(c.second,c.time+1,c.seed%13==4);
    prune(int(c.time)+5);
    prune(2000000);
}

void TrailTest(const Case& c) {
    ExerciseVector();
    {
        TrailBuffer buffer;
        auto* format=CD3DDevice::Get().GetResources()->GetVertexFormat(10);
        Require(buffer.Initialize(format));
        if (!(c.seed%8)) {
            failTrail=false;
            auto* v=buffer.Lock(1);
            Require(v);
            std::memset(v,0,4*sizeof(*v));
            buffer.Unlock();
            buffer.Unlock();
        }
        TrailPage page(buffer);
        auto upload=[&](const auto& data,float time,bool fail) {
            failTrail=fail;
            std::vector<WorldTrail> pending;
            for (auto& d:data) {
                WorldTrail t;
                std::memcpy(static_cast<void*>(&t),d.values,80);
                for (int k=0;k<2;++k) t.textures[k]=tex[d.texture[k]];
                if (c.seed&1) pending.push_back(CopyTrail(t));
                else pending.push_back(t);
            }
            page.Upload(time,pending);
            State(page.First(),page.Written(),page.Times().data(),U(pending.size()));
            Remaining(U(pending.size()),pending.data());
            page.Draw();
        };
        auto prune=[&](float time) {
            bool expired=page.Expired(time);
            Advance(expired,page.First());
            page.Draw();
        };
        upload(c.first,c.time,c.seed%11==5);
        prune(c.time);
        upload(c.second,c.time+1,c.seed%11==6);
        prune(c.time+5.25f);
        prune(2000000);
    }
    if (c.seed%31==0) TrailBuffer::ResetIndices();
    Verify();
}
} // namespace pagetest

int main(int argc,char** argv) {
    stream64::Start();
    auto result=pagetest::Run(argc,argv);
    stream64::Stop();
    return result;
}
