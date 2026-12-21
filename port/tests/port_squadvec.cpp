#include "squadvec_fixture.h"
#include "../src/moho/PlatoonBlueprint.h"
#include "gpg/Archive.h"

namespace squadvec {
using Squad=Moho::RSquadMakeup;
using Vector=std::vector<Squad>;
static gpg::RRef owner;

static void Sample(Squad& item,unsigned code,bool fill) {
    int i=0;
    for (auto* s:{&item.mCategory,&item.mSquad,&item.mFormationName}) {
        auto name=Label(code,i++);
        if (fill) *s=name;
        Require(*s==name);
    }
    if (fill) { item.mUnitMin=-int(code);item.mUnitMax=int(code); }
    Require(item.mUnitMin==-int(code) && item.mUnitMax==int(code));
}
struct Driver {
    Vector data;
    gpg::RType* type=gpg::RTYPE_Of<Vector>();
    gpg::RType* item=gpg::RTYPE_Of<Squad>();
    const gpg::RIndexed* index=type->IsIndexed();
    Driver() {
        Require(type->mSerSave && type->mSerLoad && index && !item->mSerLoad && !item->mSerSave);
        owner={&data,type};
        // A test-only element codec checks dispatch and the vector format.
        item->mSerSave=[](gpg::WriteArchive* a,void* p,int version,gpg::RRef* context) {
            Require(!version && context==&owner);
            auto code=Code(ordinal++);
            Sample(*static_cast<Squad*>(p),code,false);
            a->WriteUInt(code);
        };
        item->mSerLoad=[](gpg::ReadArchive* a,void* p,int version,gpg::RRef* context) {
            Require(!version && context && !context->mObj && !context->mType);
            unsigned code=0;
            a->ReadUInt(&code);
            Require(code==Code(ordinal++));
            Sample(*static_cast<Squad*>(p),code,true);
        };
    }
    ~Driver() { item->mSerSave=nullptr; item->mSerLoad=nullptr; }
    void Check(Vector& v,bool fill) {
        Require(unsigned(index->GetCount(&v))==Count());
        for (unsigned i=0;i<Count();++i) {
            auto r=index->SubscriptIndex(&v,i);
            Require(r.mObj==&v[i] && r.mType==item);
            Sample(v[i],Code(i),fill);
        }
    }
    void Process(FILE* file,U n,bool read) {
        std::shared_ptr<FILE> ref(std::shared_ptr<FILE>{},file);
        if (read) {
            gpg::BinaryReadArchive in(ref);
            for (step=0;step<n;++step) {
                ordinal=0;
                in.Read(type,&data,&owner);
                Require(ordinal==Count());
                Check(data,false);
            }
            return;
        }
        gpg::BinaryWriteArchive out(ref);
        for (step=0;step<n;++step) {
            unsigned old=data.size();
            index->SetCount(&data,Count());
            for (unsigned i=old;i<Count();++i)
                Require(data[i].mUnitMin==-1 && data[i].mUnitMax==-1 && data[i].mCategory.empty());
            Check(data,true);
            Vector copy=data;
            Check(copy,false);
            if (step%3==1 && !copy.empty()) {
                copy.reserve(49);
                auto mid=copy.begin()+copy.size()/2;
                auto pos=copy.insert(mid,copy.back());
                Sample(*pos,Code(Count()-1),false);
                copy.erase(pos);
                Check(copy,false);
            }
            if (step&1) copy.swap(data);
            Check(data,false);
            Lexical(type->GetName(),type->GetLexical(owner),&data);
            ordinal=0;
            out.Write(type,&data,&owner);
            Require(ordinal==Count());
        }
    }
};
} // namespace squadvec
int main(int argc,char** argv) {
    Moho::PLATOON_RegisterReflection();
    return squadvec::Run<squadvec::Driver>(argc,argv);
}
