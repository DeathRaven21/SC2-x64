#include "sti_entity_support.h"
#include "blueprint_types.h"
#include "sticommand_fixture.h"
#include "../src/moho/STICommand.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include "lua.h"
}

namespace sticmd {
using namespace Moho;
using namespace gpg;

struct Native : sti64::EntitySetup {
    ScriptState vm;
    RType *fixed,*changing;
    Native() {
        STI_RegisterCommands();
        SER_RunHelpers();
        fixed=bptest::Describe<SSTICommandConstantData>();
        changing=bptest::Describe<SSTICommandVariableData>();
    }
    void Trace(SSTICommandConstantData& c,SSTICommandVariableData& v) {
        Show(c.mId);
        Show(c.mFormationId);
        Raw(&c.mOrientation,16);
        Raw(&c.mScale,4);
        Check(!c.mBlueprint || c.mBlueprint==&entity);
        Show(c.mBlueprint!=nullptr);
        Payload(c.mData.data(),U(c.mData.size()));
        Show(v.mType);
        Raw(&v.mTarget,20);
        Raw(&v.mSecondaryTarget,20);
        Show(U(v.mEntities.size()));
        Raw(v.mEntities.begin(),U(v.mEntities.size()*4));
        Show(U(v.mCells.size()));
        Raw(v.mCells.begin(),U(v.mCells.size()*4));
        Show(v.mUnknown60);
        Show(v.mUnknown64);
        Raw(&v.mUnknown68,4);
        Raw(&v.mUnknown6C,4);
        Show(v.mUnknown70);
    }
    void Save(FILE* f,U i,const Sample& s) {
        SUnitCommand cmd(EUnitCommandType(s.type));
        cmd.mId=s.id;
        cmd.mFormationId=s.formation;
        std::memcpy(&cmd.mOrientation,s.pose,16);
        std::memcpy(&cmd.mScale,s.pose+4,4);
        cmd.mBlueprint=s.entity ? &entity:nullptr;
        std::memcpy(&cmd.mTarget,s.target,20);
        std::memcpy(&cmd.mSecondaryTarget,s.target+5,20);
        cmd.mUnknown70=s.extra[0];
        cmd.mUnknown74=s.extra[1];
        std::memcpy(&cmd.mUnknown78,s.extra+2,4);
        std::memcpy(&cmd.mUnknown7C,s.extra+3,4);
        cmd.mCells.resize(s.cells,{});
        for (U j=0;j<s.cells;++j) {
            U x=Value(i,j);
            std::memcpy(&cmd.mCells[j],&x,4);
        }
        if (i%9) {
            Check(!vm.Run(Script(i),"@fixture"));
            lua_getglobal(vm.Get(),"payload");
            cmd.mData=LuaObject(vm.Get(),-1);
            lua_pop(vm.Get(),1);
        }
        SSTICommandConstantData c(cmd);
        SSTICommandVariableData v(cmd);
        Trace(c,v);
        v.mEntities.resize(s.ids,{});
        for (U j=0;j<s.ids;++j) v.mEntities[j]={Value(i,j+13)};
        v.mUnknown70=s.tag;

        SSTICommandConstantData source(c);
        std::memcpy(&source.mOrientation,s.pose,16);
        std::memcpy(&source.mScale,s.pose+4,4);
        SSTICommandConstantData copy(source);
        Trace(copy,v);
        copy=source;
        Trace(copy,v);

        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        if (i%3==0) {
            a.Write(fixed,&c,nullptr);
            a.Write(changing,&v,nullptr);
        } else {
            fixed->mSerSave(&a,&c,0,nullptr);
            changing->mSerSave(&a,&v,0,nullptr);
        }
        RRef owner{};
        Check(&WriteEntityPointer(a,c.mBlueprint,&owner)==&a);
    }
    void Load(FILE* f,U i) {
        SSTICommandConstantData c;
        SSTICommandVariableData v;
        Trace(c,v);
        c.mId=~i;
        v.mEntities.resize(5,{});
        v.mCells.resize(4,{});
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        if (i%3==0) {
            a.Read(fixed,&c,nullptr);
            a.Read(changing,&v,nullptr);
        } else {
            fixed->mSerLoad(&a,&c,0,nullptr);
            changing->mSerLoad(&a,&v,0,nullptr);
        }
        RRef owner{};
        REntityBlueprint* bp=&entity;
        Check(&ReadEntityPointer(a,bp,&owner)==&a);
        Check(U(c.mId)==~i && c.mBlueprint==bp);
        Trace(c,v);
    }
};
} // namespace sticmd

int main(int argc,char** argv) {
    return sticmd::Cases<sticmd::Native>(argc>1?std::atoi(argv[1]):256,"sticommand64.tmp");
}
