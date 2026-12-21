#include "skirmish_vectors.h"

namespace abilityvec {
using namespace gpg;
namespace {
RRef owner{};
template<class T,auto Member>
void Probe() {
    auto* type=RTYPE_Of<T>();
    Check(!type->mSerLoad && !type->mSerSave);
    type->mSerSave=[](WriteArchive* a,void* p,int version,RRef* context) {
        Check(!version && context==&owner);
        auto& item=*static_cast<T*>(p);
        U code=U(item.*Member);
        Sample(item,code,false);
        a->WriteUInt(code);
    };
    type->mSerLoad=[](ReadArchive* a,void* p,int version,RRef* context) {
        Check(!version && context && !context->mObj && !context->mType);
        U code=0;
        a->ReadUInt(&code);
        Sample(*static_cast<T*>(p),code,true);
    };
}
} // namespace

template<class T>
struct Vectors {
    std::vector<T> v;
    RType* type=RTYPE_Of<std::vector<T>>();
    RType* item=RTYPE_Of<T>();
    const RIndexed* index=type->IsIndexed();
    const char* name=type->GetName();
    Vectors() {
        Check(index && type->mSize==sizeof(v) && type->mSerSave && type->mSerLoad);
        Check(type->GetName()==name && RTYPE_FindNamed(name)==type);
        std::printf("%s %u\n",name,type->mVersion);
        owner={&v,type};
    }
    void Verify(bool fill) {
        Check(U(index->GetCount(&v))==Count());
        for (U i=0;i<Count();++i) {
            auto ref=index->SubscriptIndex(&v,int(i));
            Check(ref.mType==item && ref.mObj==&v[i]);
            auto other=REF_MakeDynamic(&v[i]);
            Check(other.mType==ref.mType && other.mObj==ref.mObj);
            Sample(v[i],Code(i),fill);
        }
    }
    void Save(FILE* file,U n) {
        BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (trial=0;trial<n;++trial) {
            index->SetCount(&v,Count());
            Verify(true);
            Lexical(name,type->GetLexical(owner),&v);
            out.Write(type,&v,&owner);
            if (!v.empty()) for (int j=0;j<2;++j) out.Write(item,v.data(),&owner);
        }
    }
    void Load(FILE* file,U n) {
        BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (trial=0;trial<n;++trial) {
            in.Read(type,&v,nullptr);
            Verify(false);
            if (v.empty()) continue;
            RRef blank{};
            for (int j=0;j<2;++j) in.Read(item,v.data(),&blank);
            Verify(false);
        }
    }
};
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    SKIRMISH_RegisterVectors();
    SER_RunHelpers();
    Probe<RSkirmishFactoryPlatoon,&RSkirmishFactoryPlatoon::mNumToBuild>();
    Probe<RArchetypeResearchPlan,&RArchetypeResearchPlan::mNavalResearchPriority>();
    Probe<RArchetypeEconomyItem,&RArchetypeEconomyItem::mMassCap>();
    Probe<RArchetypeNeuralPlatoonItem,&RArchetypeNeuralPlatoonItem::mAggressiveness>();
    Run<Vectors>(argc>1 ? unsigned(std::atoi(argv[1])):512,"skirmishvec64.tmp");
}
