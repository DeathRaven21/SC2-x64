#include "sca_fixture.h"
#include "../src/moho/ScaResource.h"

namespace scatest {
using namespace Moho;
struct Native {
    RScaResource clip;
    bool Load(const std::string& path) {
        if (!clip.Load(path.c_str(),gpg::CopyMemBuffer(file.data(),unsigned(file.size())))) return false;
        Check(clip.mName==path && !std::memcmp(&clip.Header(),file.data(),36));
        return true;
    }
    const char* Bytes() { return clip.Bytes().mBegin; }
    size_t Size() { return clip.Bytes().Size(); }
    const char* Name(U i) { return clip.BoneName(i); }
    int Parent(U i) { return clip.Parent(i); }
    void Root(Digest& d) {
        auto root=clip.Root();
        d.Add(&root,sizeof root);
    }
    void Dense(Digest& d,U frame,U bone) {
        ScaTransform value{};
        Check(clip.DenseBone(frame,bone,value));
        d.Add(&value,sizeof value);
    }
    void Keys(Digest& d,int bone,float time,const char*,U) {
        ScaKey left{},right{};
        Check(clip.HasValidTracks() && clip.FindKeys(bone,time,left,right));
        d.Add(&left,sizeof left);
        d.Add(&right,sizeof right);
    }
    void Invalid() {
        ScaKey left{},right{};
        Check(!clip.HasValidTracks() && !clip.FindKeys(0,0,left,right));
    }
    void Drop() {
        ScaTransform value{};
        ScaKey left{},right{};
        auto& h=clip.Header();
        Check(!clip.BoneName(h.bones) && clip.Parent(h.bones)==-1);
        Check(!clip.DenseBone(h.frames,0,value) && !clip.DenseBone(0,h.bones,value));
        Check(!clip.FindKeys(int(h.bones),0,left,right));
        Check(!clip.FindKeys(0,floats::FromBits(0x7f800000),left,right));
        clip={};
    }
};

static void Limits() {
    RScaResource clip;
    for (U seed:{0u,5u}) {
        Generate(seed);
        auto frame=Word(file.data()+28);
        for (U n:{0u,35u,frame,frame+27})
            Check(!clip.Load("short",gpg::CopyMemBuffer(file.data(),n)));
        auto shortFile=gpg::CopyMemBuffer(file.data(),unsigned(file.size()-1));
        Check(clip.Load("short",shortFile)==(seed==5));
        Check(!clip.HasValidTracks());
    }
}
} // namespace scatest
int main(int argc,char** argv) {
    scatest::Limits();
    return scatest::Cases<scatest::Native>(argc,argv);
}
