#include "transportrefs_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/Unit.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AiTransportReflect.h"
#include "../src/moho/ArchiveFields.h"
#include "gpg/RMapType.h"
#include "gpg/RVectorType.h"

// These two specializations are defined in AiTransportCollections.cpp.
namespace gpg {
using Points=Moho::CAiTransportImpl::Bones;
template<> void RMapType<std::string,Points>::Load(ReadArchive*,void*,int,RRef*);
template<> void RMapType<std::string,Points>::Save(WriteArchive*,void*,int,RRef*);
} // namespace gpg

namespace transportrefs {
using namespace Moho;
using namespace gpg;
using Transport=CAiTransportImpl;
struct Native {
    Transport transport;
    IFormationInstance formations[count];

    template<class Value,class Descriptor> static void CheckDescriptor() {
        auto* source=dynamic_cast<Descriptor*>(bptest::Describe<Value>());
        Check(source!=nullptr);
        Descriptor copy(*source);
        copy.mBases.reserve(1);
        copy.mFields.reserve(1);
        std::unique_ptr<RType> dynamic=std::make_unique<Descriptor>(copy);
        dynamic->mBases.reserve(1);
        dynamic->mFields.reserve(1);
    }
    template<class T> static void Reference(T& object) {
        RRef ref=REF_MakeDynamic(&object);
        Check(ref.mObj==&object && ref.mType==RTYPE_Of<T>());
        ref=REF_MakeDynamic(static_cast<T*>(nullptr));
        Check(!ref.mObj && ref.mType==RTYPE_Of<T>());
    }
    Native() {
        TRANSPORT_RegisterReflection();
        SER_RunHelpers();
        using E=EAiTransportEvent;
        CheckDescriptor<Broadcaster<E>,RBroadcasterRType<E>>();
        CheckDescriptor<Listener<E>,RListenerRType<E>>();
        CheckDescriptor<std::vector<Transport::Attachment>,RVectorType<Transport::Attachment>>();
        CheckDescriptor<Transport::Bones,RVectorType<Transport::Bone>>();
        CheckDescriptor<std::map<std::string,Transport::Bones>,RMapType<std::string,Transport::Bones>>();
        Transport::Attachment attachment;
        Transport::Bone bone{};
        Reference(transport);
        Reference(attachment);
        Reference(bone);
    }
    IFormationInstance* At(U i,U j) {
        U n=Selected(i,j);
        return n?formations+n-1:nullptr;
    }
    void Save(FILE* file,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto& f:formations) a.PreRegisterOwned(REF_MakeDynamic(&f));
        for (U j=0;j<Items(i);++j) {
            auto* p=At(i,j);
            archive_fields::TransferUnowned(a,p);
        }
    }
    void Load(FILE* file,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto& f:formations) a.PreRegister(REF_MakeDynamic(&f));
        IFormationInstance* p=formations;
        for (U j=0;j<Items(i);++j) {
            archive_fields::TransferUnowned(a,p);
            Check(p==At(i,j));
        }
    }
};
} // namespace transportrefs
int main(int argc,char** argv) {
    return entityser::Run<transportrefs::Native>(argc>1?std::atoi(argv[1]):512);
}
