#include "sti_unit_constant.h"
#include "blueprint_types.h"
#include "build_occupancy.h"
#include "buildersites_fixture.h"
#include "../src/moho/BuilderSites.h"

namespace buildersites {
using namespace Moho;
using namespace gpg;
using Ptr=RPointerType<RUnitBlueprint>;

struct Native : unit64::Setup {
    unit64::AttributesSetup attrs{*this};
    RUnitBlueprint other{"second-unit",&attrs.catalog};
    occupancy::Spatial spatial;
    BuilderSites sites;
    RType *map=nullptr,*ptr=nullptr;

    Native() {
        BUILDER_RegisterSites();
        BUILDER_RegisterSites();
        SER_RunHelpers();
        map=bptest::Describe<BuilderSiteMap>();
        ptr=Ptr::Get();
        Check(ptr==bptest::Describe<RUnitBlueprint*>() && ptr->mUnk60);
        Check(ptr->IsIndexed()==ptr->IsPointer());
        SOCellPos cell{2,2};
        sites.Set(cell,nullptr);
        Check(!sites.Nearest(cell,spatial.view,{}) && cell.x==0 && cell.z==0);
    }
    void Pointer(bool valid) {
        RUnitBlueprint* p=valid?&attrs.unit:nullptr;
        RRef ref=Ptr::MakeRef(&p);
        Check(ref.mObj==&p && ref.mType==ptr && Ptr::FromRef(ref)==&p);
        ShowPointer(ptr->GetLexical(ref),p);
        auto* idx=ptr->IsPointer();
        Check(idx->GetCount(&p)==valid);
        auto target=idx->SubscriptIndex(&p,0);
        Check(target.mObj==p && target.mType==RTYPE_Of<RUnitBlueprint>());
        TrackedPointerInfo info;
        info.mObj=target.mObj;
        info.mType=target.mType;
        auto* slot=&other;
        idx->AssignPointer(&slot,&info);
        Check(slot==p);
        info.mType=RTYPE_Of<unsigned>();
        idx->AssignPointer(&slot,&info);
        Check(!slot);
        auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(ptr->mFuncs[1]);
        auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(ptr->mFuncs[3]);
        auto copyPlace=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(ptr->mFuncs[4]);
        auto temp=ptr->NewRef();
        Check(temp.mObj && temp.mType==ptr);
        temp.Delete();
        Check(copy(&temp,&ref)==&temp && temp.mType==ptr);
        Check(*static_cast<RUnitBlueprint**>(temp.mObj)==p);
        temp.Delete();
        slot=&other;
        Check(place(&temp,&slot)==&temp && temp.mObj==&slot && temp.mType==ptr && slot==&other);
        Check(copyPlace(&temp,&slot,&ref)==&temp && temp.mObj==&slot && temp.mType==ptr && slot==p);
        Check(copyPlace(&temp,nullptr,&ref)==&temp && !temp.mObj && temp.mType==ptr);
    }
    void Begin(const occupancy::Query& s) {
        spatial.Begin(s);
        spatial.Clear();
        if (anires::sequence%8) spatial.Fill(s.mask,s.area,s.fill);
        attrs.unit.mFootprint=spatial.main;
        other.mFootprint=spatial.alternate;
    }
    void Block() {
        for (U layer:{0,1}) spatial.Fill(layer,{0,0,16,16},true);
    }
    void Clear() { sites.Clear(); }
    void Set(Pos pos,U id) {
        sites.Set({pos.x,pos.z},id==1?&attrs.unit:id==2?&other:nullptr);
    }
    void Remove(Pos pos) { sites.Remove({pos.x,pos.z}); }
    U Id(const RUnitBlueprint* bp) const {
        Check(!bp || bp==&attrs.unit || bp==&other);
        return !bp?0:bp==&attrs.unit?1:2;
    }
    void Nearest(Vector3 point) {
        SOCellPos pos{-1,-1};
        auto* bp=sites.Nearest(pos,spatial.view,point);
        ShowSite({pos.x,pos.z},Id(bp));
    }
    void Dump() {
        bptest::Lexical(map,&sites.mEntries);
        for (auto [key,bp]:sites.mEntries) {
            Show(key);
            Show(Id(bp));
        }
        std::putchar('\n');
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        attrs.Bind(a);
        for (U i=0;i<n;++i) {
            buildersites::Fill(*this,i);
            if (i&1) a.Write(map,&sites.mEntries,nullptr);
            else map->mSerSave(&a,&sites.mEntries,1,nullptr);
        }
        a.WriteUInt(4);
        for (U j=0;j<4;++j) {
            a.WriteUInt(j/2);
            a.WritePointer(REF_MakeDynamic(j==1 || j==2 ? &attrs.unit : nullptr),kTrackUnowned,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        attrs.Bind(a);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            sites.Set({32767,32767},&other);
            if (i&1) a.Read(map,&sites.mEntries,nullptr);
            else map->mSerLoad(&a,&sites.mEntries,1,nullptr);
            Dump();
        }
        map->mSerLoad(&a,&sites.mEntries,1,nullptr);
        Check(sites.mEntries.size()==2 && !sites.mEntries.at(0) && sites.mEntries.at(1)==&attrs.unit);
        Dump();
        Show(attrs.catalog.lookups);
    }
};
} // namespace buildersites

int main(int argc,char** argv) {
    return anires::Run<buildersites::Native>(argc>1?std::atoi(argv[1]):256,"buildersites64.tmp");
}
