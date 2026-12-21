#include "../src/moho/ResearchCommand.h"
#include "blueprint_types.h"
#include "gpg/Archive.h"
#include "researchcmd_fixture.h"

namespace research {
using namespace Moho;
using namespace gpg;
static RType *sync,*kind,*id,*constant,*variable;
static_assert(sizeof(SResearchSyncInfo)==8 && sizeof(ResearchCmdId)==4 && sizeof(SResearchCommand)==20);
static_assert(sizeof(SSTIResearchCommandConstantData)==12 && sizeof(SSTIResearchCommandVariableData)==12);
struct Native {
    SResearchSyncInfo s;
    SSTIResearchCommandConstantData c;
    SSTIResearchCommandVariableData v;
    static void Init() {
        RESEARCH_RegisterCommands();
        SER_RunHelpers();
        sync=bptest::Describe<SResearchSyncInfo>();
        kind=bptest::Describe<EResearchCommandType>();
        id=bptest::Describe<ResearchCmdId>();
        constant=bptest::Describe<SSTIResearchCommandConstantData>();
        variable=bptest::Describe<SSTIResearchCommandVariableData>();
        auto* t=static_cast<const REnumType*>(kind->IsEnumType());
        std::printf("%s",t->mPrefix);
        for (auto& token:t->mEnums) std::printf(" %u=%s",unsigned(token.mValue),token.mName);
        std::puts("");
    }
    void Setup(const Values& values) {
        using Copy=RRef*(*)(RRef*,RRef*);
        using Place=RRef*(*)(RRef*,void*);
        using PlaceCopy=RRef*(*)(RRef*,void*,RRef*);
        using Destroy=void(*)(void*);
        alignas(SResearchSyncInfo) unsigned char stack[sizeof(SResearchSyncInfo)];
        std::memset(stack,0xff,sizeof stack);
        auto base=sync->NewRef();
        auto* p=static_cast<SResearchSyncInfo*>(base.mObj);
        Check(p && base.mType==sync && !p->mWord0 && !p->mWord4);
        RRef placed,copy,absent;
        reinterpret_cast<Place>(sync->mFuncs[3])(&placed,stack);
        auto* x=static_cast<SResearchSyncInfo*>(placed.mObj);
        Check(placed.mObj==stack && placed.mType==sync && !x->mWord0 && !x->mWord4);
        reinterpret_cast<Destroy>(sync->mFuncs[5])(stack);
        *p={values.a,values.b};
        reinterpret_cast<Copy>(sync->mFuncs[1])(&copy,&base);
        auto construct=reinterpret_cast<PlaceCopy>(sync->mFuncs[4]);
        construct(&placed,&s,&copy);
        construct(&absent,nullptr,&copy);
        Check(!absent.mObj && absent.mType==sync && copy.mType==sync && placed.mType==sync);
        Check(copy.mObj!=base.mObj && placed.mObj==&s && !std::memcmp(&s,p,8));
        base.Delete();
        copy.Delete();
        SResearchCommand cmd(values.a,values.b);
        Print(cmd);
        Print(v);
        cmd.mId.value=values.id;
        cmd.mUnknown04=int(values.status);
        cmd.mType=EResearchCommandType(values.kind);
        c=SSTIResearchCommandConstantData(cmd);
        v=SSTIResearchCommandVariableData(cmd);
        Print(c); Print(v);
        v.mWord8=values.extra;
    }
    void Save(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.Write(sync,&s,nullptr);
        if (trial%4==0) {
            a.Write(constant,&c,nullptr);
            a.Write(variable,&v,nullptr);
        } else {
            constant->mSerSave(&a,&c,Version(),nullptr);
            variable->mSerSave(&a,&v,Version(),nullptr);
        }
        a.Write(id,&c.mId,nullptr);
        a.Write(kind,&v.mType,nullptr);
    }
    void Read(FILE* f,const Values& values) {
        std::memset(&s,0x42,sizeof s);
        std::memset(&c,0x42,sizeof c);
        std::memset(&v,0x42,sizeof v);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.Read(sync,&s,nullptr);
        if (trial%4==0) {
            a.Read(constant,&c,nullptr);
            a.Read(variable,&v,nullptr);
        } else {
            constant->mSerLoad(&a,&c,Version(),nullptr);
            variable->mSerLoad(&a,&v,Version(),nullptr);
        }
        ResearchCmdId key;
        EResearchCommandType type{};
        a.Read(id,&key,nullptr);
        a.Read(kind,&type,nullptr);
        Check(key.value==values.id && U(type)==values.kind);
        Check(s.mWord0==values.a && s.mWord4==values.b);
        Check(c.mId.value==((trial%4 && Version()<1) ? values.id : 0x42424242));
        Print(s); Print(c); Print(v); Print(key); Print(type);
    }
};
} // namespace research
int main(int argc,char** argv) {
    return research::Cases<research::Native>(argc,argv,"research64.tmp");
}
