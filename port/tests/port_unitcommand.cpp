#include "../src/moho/UnitCommand.h"
#include "gpg/Archive.h"
#include "blueprint_types.h"
#include "unitcommand_fixture.h"

namespace unitcommand {
using namespace Moho;
using namespace gpg;
static RType* type;
static void Trace(const SUnitCommand& cmd) {
    Word(cmd.mId); Word(cmd.mUnknown04); Word(cmd.mUnknown08); Word(cmd.mType);
    for (auto* target:{&cmd.mTarget,&cmd.mSecondaryTarget}) {
        Word(target->mType); Word(target->mEntity.value);
        for (auto x:{target->mPosition.x,target->mPosition.y,target->mPosition.z}) Word(Bits(x));
    }
    Word(cmd.mFormationId);
    auto& q=cmd.mOrientation;
    for (auto f:{q.w,q.x,q.y,q.z,cmd.mScale}) Word(Bits(f));
    Word(bool(cmd.mBlueprint));
    Check(cmd.mCells.empty() && cmd.mCells.capacity()==2 && cmd.mCells.mStart==cmd.mCells.mInline);
    Word(cmd.mUnknown70); Word(cmd.mUnknown74);
    Word(Bits(cmd.mUnknown78)); Word(Bits(cmd.mUnknown7C));
    Check(!cmd.mData.State());
}
struct Native {
    static void Init() {
        UNITCOMMAND_RegisterEnums();
        SER_RunHelpers();
        type=bptest::Describe<EUnitCommandType>();
        auto* e=static_cast<REnumType*>(type);
        std::printf("%s",e->mPrefix);
        for (auto& t:e->mEnums) std::printf(" %d=%s",t.mValue,t.mName);
        std::puts("");
    }
    static void Finish() {}
    static void Save(FILE* f,U n) {
        BinaryWriteArchive writer(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            auto value=EUnitCommandType(Code(i));
            writer.Write(type,&value,nullptr);
        }
    }
    static void Load(FILE* f,U n) {
        BinaryReadArchive reader(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            EUnitCommandType value{};
            reader.Read(type,&value,nullptr);
            Check(U(value)==Code(i));
            std::printf("%s %u ",UnitCommandName(value),unsigned(IsMovementCommand(value)));
            SUnitCommand cmd(value);
            Trace(cmd);
            Quaternionf orientation{Float(Element(i,0)),Float(Element(i,1)),Float(Element(i,2)),Float(Element(i,3))};
            cmd.SetFormation(int(~i),orientation,Float(Element(i,4)));
            Trace(cmd);
            std::puts("");
        }
    }
};
} // namespace unitcommand
int main(int argc,char** argv) {
    return unitcommand::Cases<unitcommand::Native>(argc>1?std::atoi(argv[1]):256,"unitcommand64.tmp");
}
