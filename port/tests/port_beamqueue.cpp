#include "particle_render_probe.h"
#include "beamqueue_fixture.h"

namespace beamqueue {
using namespace render64;

static void Programs(const Case& c) {
    auto& device=CD3DDevice::Get();
    auto& shaders=*device.GetShaders();
    auto& renderer=*device.GetRenderer();
    SWorldParticle p;
    WorldTrail t;
    for (U i=0;i<3;++i) {
        if (c.seed&(1u<<i)) p.textures[i]=tex[i+1];
        if (i<2) t.textures[i]=p.textures[i];
    }
    ParticleProgram pp(shaders,p);
    TrailProgram tp(shaders,t);
    Activate(shaders,renderer,pp);
    Activate(shaders,renderer,tp);
    Color color;
    BindRefraction(shaders,renderer,pp,c.seed&1 ? &color : nullptr);
}

void Test(const Case& c) {
    {
        ParticleTexturePtr ptr=tex[1];
        ptr.reset(tex[2].get());
        Require(ptr.get()==tex[2].get() && tex[1]->mRefCount==1 && tex[2]->mRefCount==2);
        ptr=tex[1];
        Require(ptr.get()==tex[1].get() && tex[1]->mRefCount==2 && tex[2]->mRefCount==1);
    }
    Programs(c);
    Verify();
    {
        BeamQueue q;
        for (unsigned i=0;i<c.beams.size();++i) {
            const auto& b=c.beams[i];
            SWorldBeam beam;
            std::memcpy(static_cast<void*>(&beam),b.values,sizeof(b.values));
            for (int j=0;j<2;++j) {
                beam.textures[j]=tex[b.texture[j]];
                beam.textureParameters[j]=b.parameters[j];
            }
            beam.textureRepeat=b.repeat;
            beam.blend=SWorldBeam::BlendMode(b.blend);
            beam.separateEnd=b.separate;
            ParticleCommands::beams=(i+c.seed)%7!=0;
            q.Add(beam);
        }
        std::printf("G%u ",unsigned(q.Groups().size()));
        for (const auto& [key,group]:q.Groups()) {
            std::printf("%d/%u ",key.program,unsigned(group.size()));
            Print(group.front().color[0]);
        }
        if (!q.Groups().empty()) {
            auto copy=q.Groups().begin()->second;
            copy.clear();
            copy.reserve(6);
            for (int i=0;i<4;++i) copy.insert(copy.begin(),q.Groups().begin()->second.front());
            Print(copy.back().color[0]);
        }
        q.Draw(c.time);
        blocked^=6;
        if (c.seed&1) q.Draw(-c.time);
        if (c.seed&2) {
            q.Clear();
            Require(!q.Groups().size());
            q.Draw(c.time);
        }
    }
    Verify();
}
} // namespace beamqueue

int main(int argc,char** argv) {
    render64::Start();
    auto rc=beamqueue::Run(argc,argv);
    render64::Stop();
    return rc;
}
