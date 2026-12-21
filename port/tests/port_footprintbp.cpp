#include "footprintbp_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/FootprintBlueprint.h"
#include "gpg/Archive.h"
namespace footprintbp {
using namespace Moho;
using namespace bptest;
using List=std::list<SNamedFootprint>;
static gpg::RType *list,*base;
void Setup() {
    FOOTPRINT_RegisterReflection();
    FOOTPRINT_RegisterReflection();
    auto* flags=Describe<EFootprintFlags>();
    auto* named=Describe<SNamedFootprint>();
    Describe<SRuleFootprintsBlueprint>();
    list=Describe<List>();
    base=gpg::RTYPE_Of<SFootprint>();
    gpg::SER_RunHelpers();
    for (auto name:{"FPFLAG_None","FPFLAG_IgnoreStructures","IgnoreStructures","FPFLAGS_FPFLAG_None","1","0"}) {
        int value=-1;
        gpg::RRef ref{&value,flags};
        auto ok=flags->SetLexical(ref,name);
        std::printf("%d %d %s\n",ok,value,flags->GetLexical(ref).c_str());
    }
    Check(!named->mSerLoad && !named->mSerSave && !flags->mSerLoad && !flags->mSerSave);
    // Stand-in record codec for exercising the list helpers. Named footprint
    // metadata itself registers no element codec.
    named->mSerLoad=[](gpg::ReadArchive* a,void* p,int,gpg::RRef* owner) {
        auto& value=*static_cast<SNamedFootprint*>(p);
        Check(value.mIndex==-1 && value.mName.empty() && !value.mMaxWaterDepth);
        base->mSerLoad(a,&value,0,owner);
        a->ReadString(&value.mName);
        a->ReadInt(&value.mIndex);
    };
    named->mSerSave=[](gpg::WriteArchive* a,void* p,int,gpg::RRef* owner) {
        auto& value=*static_cast<SNamedFootprint*>(p);
        base->mSerSave(a,&value,0,owner);
        a->WriteString(value.mName);
        a->WriteInt(value.mIndex);
    };
}
static List items;
void Save(FILE* f,const Item* source,unsigned count,bool direct) {
    items.clear();
    for (unsigned i=0;i<count;++i) {
        SNamedFootprint value;
        std::memcpy(static_cast<SFootprint*>(&value),&source[i].data,sizeof(Data));
        value.mName=source[i].name;
        value.mIndex=source[i].index;
        items.push_back(value);
    }
    Lexical(list,&items);
    gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
    if (direct) list->mSerSave(&out,&items,1,nullptr);
    else out.Write(list,&items,nullptr);
}
void Read(FILE* f,bool direct) {
    gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
    if (direct) list->mSerLoad(&in,&items,1,nullptr);
    else in.Read(list,&items,nullptr);
    for (const auto& item:items) {
        Data data{};
        std::memcpy(&data,static_cast<const SFootprint*>(&item),sizeof(Data));
        Trace(data,item.mName.c_str(),item.mIndex);
    }
}
void Finish() { items.clear(); }
}
int main(int argc,char** argv) { return footprintbp::Run(argc,argv,"footprintbp64.tmp"); }
