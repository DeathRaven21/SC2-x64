#include "transportcollections_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/Unit.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AiTransportCollections.h"
#include "../src/moho/ArchiveFields.h"

namespace transportcollections {
using namespace gpg;
using namespace Moho;
using Attachments=std::vector<CAiTransportImpl::Attachment>;
using Bones=CAiTransportImpl::Bones;
using Map=std::map<std::string,Bones>;
struct Native {
    Unit actors[count];
    Attachments a;
    Bones b;
    Map tree;
    RType* types[3]{};
    FILE* seed=std::tmpfile();
    Native() {
        TRANSPORT_RegisterCollections();
        TRANSPORT_RegisterCollections();
        SER_RunHelpers();
        types[0]=bptest::Describe<Attachments>();
        types[1]=bptest::Describe<Bones>();
        types[2]=bptest::Describe<Map>();
        Check(seed!=nullptr);
    }
    ~Native() { std::fclose(seed); }
    static auto File(FILE* file) { return std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file); }
    void Points(Case d,U list,Bones& v,bool read) {
        auto* idx=types[1]->IsIndexed();
        if (!read) idx->SetCount(&v,d.Points(list));
        Check(U(idx->GetCount(&v))==d.Points(list));
        for (U j=0;j<v.size();++j) {
            Data item=d.At(list,j);
            auto ref=idx->SubscriptIndex(&v,j);
            Check(ref.mObj==&v[j] && ref.mType==RTYPE_Of<CAiTransportImpl::Bone>());
            if (!read) v[j]={int(item.Point()),{item.Value(0),item.Value(1),item.Value(2)},item.Value(3)};
            Check(U(v[j].index)==item.Point() && v[j].value==item.Value(3));
            auto p=v[j].position;
            Check(p.x==item.Value(0) && p.y==item.Value(1) && p.z==item.Value(2));
        }
    }
    void Seed(Case d) {
        std::rewind(seed);
        {
            BinaryWriteArchive w(File(seed));
            w.WriteUInt(d.i%12);
            d.Entries([&](const std::string& key,U list) {
                w.WriteString(key);
                Points(d,list,b,false);
                w.Write(types[1],&b,nullptr);
            });
        }
        std::rewind(seed);
        BinaryReadArchive input(File(seed));
        types[2]->mSerLoad(&input,&tree,1,nullptr);
    }
    void Values(Case d,bool read) {
        auto* idx=types[0]->IsIndexed();
        if (!read) {
            Seed(d);
            idx->SetCount(&a,d.Reservations());
        }
        Check(U(idx->GetCount(&a))==d.Reservations());
        for (U j=0;j<a.size();++j) {
            Data item=d.At(0,j);
            auto ref=idx->SubscriptIndex(&a,j);
            Check(ref.mType==RTYPE_Of<CAiTransportImpl::Attachment>() && ref.mObj==&a[j]);
            auto* unit=d.Link(j)?actors+d.Link(j)-1:nullptr;
            if (!read) {
                a[j].index=int(item.Index());
                a[j].childBone=int(item.Child());
                a[j].unit.Set(unit);
            }
            Check(U(a[j].index)==item.Index() && U(a[j].childBone)==item.Child() && a[j].unit.Get()==unit);
        }
        Points(d,0,b,read);
        auto expected=d.Sorted();
        Check(tree.size()==expected.size());
        for (auto& entry:expected) Points(d,entry.second,tree.at(entry.first),true);
        bptest::Lexical(types[0],&a);
        bptest::Lexical(types[1],&b);
        bptest::Lexical(types[2],&tree);
    }
    void Save(FILE* file,U i) {
        Values({i},false);
        BinaryWriteArchive w(File(file));
        for (auto& unit:actors) w.PreRegisterOwned(REF_MakeDynamic(&unit));
        archive_fields::Field(w,a);
        archive_fields::Field(w,b);
        archive_fields::Field(w,tree);
        a.clear();
        b.clear();
    }
    void Load(FILE* file,U i) {
        a.resize(3);
        b.resize(4);
        a.front().unit.Set(actors);
        BinaryReadArchive r(File(file));
        for (auto& unit:actors) r.PreRegister(REF_MakeDynamic(&unit));
        archive_fields::Field(r,a);
        archive_fields::Field(r,b);
        archive_fields::Field(r,tree);
        Values({i},true);
        a.clear();
        b.clear();
    }
};
} // namespace transportcollections
int main(int argc,char** argv) {
    return entityser::Run<transportcollections::Native>(argc>1?std::atoi(argv[1]):512);
}
