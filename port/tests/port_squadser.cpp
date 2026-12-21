#include "blueprint_types.h"
#include "squadser_native.h"

namespace squadser {
struct Native {
    References refs;

    static void Register() {
        SQUAD_RegisterArchive();
        SER_RunHelpers();
        auto* t=bptest::Describe<CSquad>();
        SerConstructResult result;
        t->mSerLoadConstruct(nullptr,0,nullptr,&result);
        Require(result.mObj && result.mType==t && result.mState==kTrackUnowned);
        auto* squad=static_cast<CSquad*>(result.mObj);
        auto ref=REF_MakeDynamic(squad);
        Require(ref.mObj==squad && ref.mType==t && REF_UpcastStatic(ref,t).mObj==squad);
        ref.Delete();
    }
    static void Finish() {}

    void Write(FILE* file,U i) {
        Sample d{i};
        CPlatoon platoon;
        CSquad extra;
        refs.Populate(platoon,d);
        refs.Fill(extra,d,15);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        refs.Bind(a);
        archive_fields::Field(a,extra.mClass);
        if (i%3==0) archive_fields::Field(a,extra);
        else RTYPE_Of<CSquad>()->mSerSave(&a,&extra,0,nullptr);
        WriteSquads(a,platoon);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        CPlatoon platoon;
        CSquad extra;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            refs.Bind(a);
            ESquadClass kind{};
            archive_fields::Field(a,kind);
            Require(U(kind)==d.Class(15));
            if (i%3==0) archive_fields::Field(a,extra);
            else RTYPE_Of<CSquad>()->mSerLoad(&a,&extra,0,nullptr);
            ReadSquads(a,platoon);
        }
        refs.Check(extra,d,15);
        refs.Verify(platoon,d);
    }
};
} // namespace squadser

int main(int argc,char** argv) {
    try { return simarmy::Cases<squadser::Native>(argc>1 ? std::atoi(argv[1]):512,"squadser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"squadser %s\n",e.what()); return 2; }
}
