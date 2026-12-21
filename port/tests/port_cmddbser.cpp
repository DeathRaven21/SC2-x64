#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDBReflect.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimReflect.h"
#include "blueprint_types.h"
#include "cmddbser_fixture.h"

namespace dbser {
using namespace Moho;
using namespace gpg;
static RType* dbType;
static RRef* NewCommand(RRef* out) {
    *out=REF_MakeDynamic(new CUnitCommand);
    return out;
}
static void SaveCommand(WriteArchive* a,void* p,int,RRef*) {
    a->WriteInt(int(static_cast<CUnitCommand*>(p)->mSequence));
}
static void LoadCommand(ReadArchive* a,void* p,int,RRef*) {
    int sequence{};
    a->ReadInt(&sequence);
    static_cast<CUnitCommand*>(p)->mSequence=unsigned(sequence);
}

struct Native {
    Sim sim;
    static void Init() {
        COMMANDDB_RegisterReflection();
        SER_RunHelpers();
        bptest::Describe<Sim>();
        dbType=bptest::Describe<CCommandDB>();
        Check(dbType->mSerLoadConstruct && dbType->mSerSaveConstructArgs);
        auto* type=RTYPE_Of<CUnitCommand>();
        Check(!type->mFuncs[0] && !type->mSerLoadConstruct);
        type->mFuncs[0]=reinterpret_cast<void*>(NewCommand);
        type->mSerSave=SaveCommand;
        type->mSerLoad=LoadCommand;
    }
    static void Finish() { Check(!CUnitCommand::InstanceCount()); }
    void Save(FILE* f,U mode,bool withSim,U n) {
        auto* source=withSim ? &sim:nullptr;
        CCommandDB db(source);
        for (U i=0;i<n;++i) {
            auto command=std::make_unique<CUnitCommand>();
            U id=(i*7%capacity) | ((i%2)<<31);
            command->mSequence=i*71+29;
            command->mConstant.mId=int(id);
            Check(db.mCommands.emplace(id,command.get()).second);
            command.release();
        }
        CUnitCommand extra;
        extra.mSequence=0x1234;
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        RRef owner{};
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        if (!mode) a.WritePointer(REF_MakeDynamic(&db),kTrackOwned,&owner);
        else if (mode==1) a.Write(dbType,&db,nullptr);
        else {
            SerSaveConstructResult output;
            dbType->mSerSaveConstructArgs(&a,&db,0,nullptr,&output);
            Check(output.mState==kTrackUnowned && output.mSaveFields);
            dbType->mSerSave(&a,&db,0,nullptr);
        }
        Check(&WriteSim(a,source,&owner)==&a);
        Check(&WriteOwnedCommand(a,&extra,&owner)==&a);
        Check(&WriteOwnedCommand(a,nullptr,&owner)==&a);
    }
    void Load(FILE* f,U mode,bool withSim,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        RRef owner{};
        a.PreRegister(REF_MakeDynamic(&sim));
        auto* source=withSim ? &sim:nullptr;
        std::unique_ptr<CCommandDB> db;
        if (!mode) {
            auto* p=a.ReadPointer(&owner);
            Check(p && p->mType==dbType && p->mState==kTrackUnowned);
            p->mState=kTrackOwned;
            db.reset(static_cast<CCommandDB*>(p->mObj));
        } else if (mode==1) {
            db=std::make_unique<CCommandDB>(source);
            a.Read(dbType,db.get(),nullptr);
        } else {
            SerConstructResult out;
            dbType->mSerLoadConstruct(&a,0,nullptr,&out);
            Check(out.mType==dbType && out.mState==kTrackUnowned && out.mLoadFields);
            db.reset(static_cast<CCommandDB*>(out.mObj));
            if (mode==5) {
                db->mIds.mNextId=12;
                db->mIds.mReleased.Add(3);
            }
            dbType->mSerLoad(&a,db.get(),0,nullptr);
        }
        Check(db && db->mSim==source && db->mCommands.size()==n && db->mIds.mNextId==(mode==5 ? 12+n-U(n>0):n));
        for (auto [id,c]:db->mCommands) {
            Check(c && U(c->mConstant.mId)==id);
            Show(id); Show(c->mSequence);
        }
        Sim* found=nullptr;
        Check(&ReadSim(a,found,&owner)==&a && found==source);
        CUnitCommand* result=nullptr;
        Check(&ReadOwnedCommand(a,result,&owner)==&a && result && result->mSequence==0x1234);
        std::unique_ptr<CUnitCommand> extra(result);
        Check(&ReadOwnedCommand(a,result,&owner)==&a && !result);
        RRef{db.release(),dbType}.Delete();
    }
};
} // namespace dbser

int main(int argc,char** argv) {
    return dbser::Cases<dbser::Native>(argc>1?std::atoi(argv[1]):256,"cmddbser64.tmp");
}
