#include "worldser_fixture.h"
#include "../src/moho/WorldParticle.h"
#include "gpg/Archive.h"
#include <type_traits>

namespace worldser {
using namespace Moho;
using Beam=SWorldBeam;
using Particle=SWorldParticle;
using Texture=CParticleTexture;

template<class T> void Info() {
    auto* t=gpg::RTYPE_Of<T>();
    std::printf("%s %d %d %d %d %d %d\n",t->GetName(),t->mSize==sizeof(T),t->mVersion,
                t->IsEnumType()==t,t->mSerLoad!=nullptr,t->mSerSave!=nullptr,
                gpg::RTYPE_FindNamed(t->GetName())==t);
}
void Setup() {
    WORLDPARTICLE_RegisterReflection();
    WORLDPARTICLE_RegisterReflection();
    for (int i=0;i<2;++i) {
        if (i) gpg::SER_RunHelpers();
        Info<Beam::BlendMode>();
        Info<Beam>();
        Info<Particle::BlendMode>();
        Info<Particle::ZMode>();
        Info<Particle>();
    }
}

template<class F> void Nested(Beam& b,Particle& p,F fn) {
    fn(b.start[0]);
    fn(b.color[0]);
    fn(b.textures[0]);
    fn(b.blend);
    fn(p.blend);
    fn(p.z);
}

void Test(FILE* f,const Case& c,unsigned mode) {
    Beam b,out;
    Particle p,outp;
    c.Fill(b,p);
    out.textureRepeat=-13.5f;
    ParticleTexturePtr tex[3];
    for (int i=1;i<=2;++i) tex[i].reset(new Texture(c.name.c_str()));
    for (int i=0;i<2;++i) b.textures[i]=tex[c.textures[i]];
    for (int i=0;i<3;++i) p.textures[i]=tex[c.textures[i+2]];
    auto file=std::shared_ptr<FILE>(f,[](FILE*){});
    auto* bt=gpg::RTYPE_Of<Beam>();
    auto* pt=gpg::RTYPE_Of<Particle>();
    {
        gpg::BinaryWriteArchive a(file);
        if (mode&1) {
            bt->mSerSave(&a,&b,0,nullptr);
            pt->mSerSave(&a,&p,0,nullptr);
        } else {
            a.Write(bt,&b,nullptr);
            a.Write(pt,&p,nullptr);
        }
        Nested(b,p,[&](auto& v) { a.Write(gpg::RTYPE_Of<std::remove_reference_t<decltype(v)>>(),&v,nullptr); });
    }
    TraceFile(f);
    {
        gpg::BinaryReadArchive a(file);
        if (mode&1) {
            bt->mSerLoad(&a,&out,0,nullptr);
            pt->mSerLoad(&a,&outp,0,nullptr);
        } else {
            a.Read(bt,&out,nullptr);
            a.Read(pt,&outp,nullptr);
        }
        c.Dump(out,outp);
        Nested(out,outp,[&](auto& v) { a.Read(gpg::RTYPE_Of<std::remove_reference_t<decltype(v)>>(),&v,nullptr); });
    }
    c.Dump(out,outp);
    Texture* slots[]{out.textures[0].get(),out.textures[1].get(),outp.textures[0].get(),
                     outp.textures[1].get(),outp.textures[2].get()};
    c.Aliases(slots);
    for (auto* t:slots) if (t) std::printf("%d %s ",t->mRefCount.load(),t->GetName().c_str());
}

void Finish() {}
} // namespace worldser
int main(int argc,char** argv) { return worldser::Run(argc,argv,"worldser64.tmp"); }
