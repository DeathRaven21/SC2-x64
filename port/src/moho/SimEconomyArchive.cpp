#include "SimEconomyArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "SimReflect.h"
#include "UnitEconomy.h"

namespace Moho {
using namespace gpg;
using namespace archive_fields;

// A first reference in the request list may create the object before the
// owning unit or economy event is read. Adoption by its consumer is separate.
struct SimEconomyArchive {
    template<class T>
    static void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {
        result->SetUnowned(REF_MakeDynamic(new T),0);                         // 0x8a4bd0, 8a5100, 8a5610
    }

    static void Requests(ReadArchive& a,CEconomy& economy) {                   // 0x8a4cd0
        for (;;) {
            CEconRequest* request=nullptr;
            TransferUnowned(a,request);
            if (!request) return;
            request->MoveToTailOf(&economy.mRequests);
        }
    }
    static void Requests(WriteArchive& a,CEconomy& economy) {                  // 0x8a4db0
        auto* head=&economy.mRequests;
        for (auto* p=head->mNext;p!=head;p=p->mNext)
            TransferUnowned(a,static_cast<CEconRequest*>(p));
        TransferUnowned(a,static_cast<CEconRequest*>(nullptr));
    }

    template<class Archive>
    static void Economy(Archive* a,void* object,int,RRef*) {                    // 0x8a61b0, 8a62e0
        auto& economy=*static_cast<CEconomy*>(object);
        RRef owner{};
        if constexpr (std::is_same_v<Archive,ReadArchive>) {
            ReadSim(*a,economy.mSim,&owner);
            a->ReadUInt(&economy.mArmyIndex);
        } else {
            WriteSim(*a,economy.mSim,&owner);
            a->WriteUInt(economy.mArmyIndex);
        }
        Field(*a,economy.mGiven);
        Field(*a,economy.mRecorded);
        Field(*a,economy.mTotals);
        TransferOwned(*a,economy.mStorage);
        Value(*a,economy.mSharing);
        Requests(*a,economy);
    }
    template<class Archive>
    static void Storage(Archive* a,void* object,int,RRef*) {                    // 0x8a6410, 8a6470
        auto& storage=*static_cast<CEconStorage*>(object);
        TransferUnowned(*a,storage.mOwner);
        // Storage has already contributed to the serialized totals. Calling
        // Set here would account for it a second time.
        Field(*a,storage.mValue);
    }
    template<class Archive>
    static void Request(Archive* a,void* object,int,RRef*) {                    // 0x8a64f0, 8a6570
        auto& request=*static_cast<CEconRequest*>(object);
        Field(*a,request.mRequested);
        Field(*a,request.mAvailable);
    }

    template<class T> static void Register(const char* name,const char* descriptor,
                                           decltype(&Economy<ReadArchive>) load,
                                           decltype(&Economy<WriteArchive>) save) {
        static BlueprintType<T> type(name,descriptor,nullptr);
        static SerConstructHelper<T> create(Construct<T>,[](void* p){ delete static_cast<T*>(p); });
        static SerSaveLoadHelper<T> fields(load,save);
    }
};

void ECON_RegisterSimArchive() {
    ECON_RegisterReflection();
    SIM_RegisterReflection();
    using A=SimEconomyArchive;
    A::Register<CEconomy>("CEconomy",".?AVCEconomy@Moho@@",
                          A::Economy<ReadArchive>,A::Economy<WriteArchive>);
    A::Register<CEconStorage>("CEconStorage",".?AVCEconStorage@Moho@@",
                              A::Storage<ReadArchive>,A::Storage<WriteArchive>);
    A::Register<CEconRequest>("CEconRequest",".?AVCEconRequest@Moho@@",
                              A::Request<ReadArchive>,A::Request<WriteArchive>);
}
} // namespace Moho
