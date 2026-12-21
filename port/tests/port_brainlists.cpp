#include "blueprint_types.h"
#include "brainlists_native.h"

namespace brainlists {
struct Native {
    References refs;
    static void Register() {
        BRAIN_RegisterCollections();
        SER_RunHelpers();
        bptest::Describe<Points>();
        bptest::Describe<BuildReserveMap>();
    }
    static void Finish() {}
    void Write(FILE* file,U i) {
        Sample d{i};
        Points list;
        BuildReserveMap map;
        refs.Fill(list,map,d);
        bptest::Lexical(RTYPE_Of<Points>(),&list);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        refs.Bind(a);
        archive_fields::Field(a,list);
        archive_fields::Field(a,map);
        SPointVector pos{{d.Axis(i,0),0,0},{0,0,0}};
        Vector2i cell{d.X(i%11),d.Y(i%11)};
        auto site=refs.Site(d,i%11);
        archive_fields::Field(a,pos);
        archive_fields::Field(a,cell);
        archive_fields::Field(a,site);
        Require(!a.mResets);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        Points list(11);
        BuildReserveMap map;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        refs.Bind(a);
        archive_fields::Field(a,list);
        archive_fields::Field(a,map);
        SPointVector pos{};
        Vector2i cell{};
        auto site=refs.Site(d,0);
        archive_fields::Field(a,pos);
        archive_fields::Field(a,cell);
        archive_fields::Field(a,site);
        Require(pos.position.x==d.Axis(i,0));
        refs.CheckPair(cell,site,d,i%11);
        refs.Verify(list,map,d);
    }
};
} // namespace brainlists

int main(int argc,char** argv) {
    try { return simarmy::Cases<brainlists::Native>(argc>1 ? std::atoi(argv[1]):512,"brainlists64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"brainlists %s\n",e.what()); return 2; }
}