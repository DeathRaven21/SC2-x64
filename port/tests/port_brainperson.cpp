#include "blueprint_types.h"
#include "brainperson_native.h"

namespace brainperson {
struct Native {
    Sim sim;
    static void Register() {
        PERSONALITY_RegisterArchive();
        SER_RunHelpers();
        bptest::Describe<SValuePair>();
        auto* t=bptest::Describe<CAiPersonality>();
        Require(!CAiPersonality::InstanceCount());
        SerConstructResult out;
        t->mSerLoadConstruct(nullptr,0,nullptr,&out);
        Require(out.mObj && out.mType==t && out.mState==kTrackUnowned);
        auto r=REF_MakeDynamic(static_cast<CAiPersonality*>(out.mObj));
        Require(r.mObj==out.mObj && r.mType==t && REF_UpcastStatic(r,t).mObj==r.mObj);
        Require(CAiPersonality::InstanceCount()==1);
        r.Delete();
    }
    static void Finish() { Require(!CAiPersonality::InstanceCount()); }
    template<class Archive> static void Transfer(Archive& a,std::unique_ptr<CAiPersonality>& p,const Sample& d) {
        constexpr bool read=std::is_same_v<Archive,BinaryReadArchive>;
        for (U j=0;j<9;++j) {
            SValuePair v{};
            if constexpr (!read) v={d.Value(60+j),d.Value(80+j)};
            if (j>=2) archive_fields::Field(a,v);
            else if constexpr (read) RTYPE_Of<SValuePair>()->mSerLoad(&a,&v,0,nullptr);
            else RTYPE_Of<SValuePair>()->mSerSave(&a,&v,0,nullptr);
            Require(v.first==d.Value(60+j) && v.second==d.Value(80+j));
        }
        if (!d.Mode()) archive_fields::Field(a,*p);
        else if (d.Mode()>=4) archive_fields::TransferOwned(a,p);
        else if constexpr (read) RTYPE_Of<CAiPersonality>()->mSerLoad(&a,p.get(),0,nullptr);
        else RTYPE_Of<CAiPersonality>()->mSerSave(&a,p.get(),0,nullptr);
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        auto p=d.Present()?std::make_unique<CAiPersonality>():nullptr;
        if (p) Fill(*p,sim,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_Make(&sim));
        Transfer(a,p,d);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        auto p=d.Mode()==4 ? nullptr:std::make_unique<CAiPersonality>();
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_Make(&sim));
        Transfer(a,p,d);
        Require(bool(p)==d.Present());
        if (p) Verify(*p,sim,d);
        Require(CAiPersonality::InstanceCount()==int(d.Present()));
    }
};
} // namespace brainperson
int main(int argc,char** argv) {
    try { return simarmy::Cases<brainperson::Native>(argc>1 ? std::atoi(argv[1]):512,"brainperson64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"brainperson %s\n",e.what()); return 2; }
}