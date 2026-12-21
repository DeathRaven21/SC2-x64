#include "../src/moho/AiSiloBuild.h"
#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"
#include "blueprint_types.h"
#include "siloser_fixture.h"

namespace siloser {
using namespace Moho;
using namespace gpg;
static RType* type;
struct Native {
    Unit unit;
    UnitWeapon a,b;
    UnitWeapon* weapons[3]{nullptr,&a,&b};
    static void Init() {
        SILO_RegisterReflection();
        SER_RunHelpers();
        bptest::Describe<IAiSiloBuild>();
        bptest::Describe<ESiloBuildStage>();
        bptest::Describe<SSiloBuildInfo>();
        type=bptest::Describe<CAiSiloBuildImpl>();
        bptest::Describe<std::list<ESiloType>>();
        Check(type->mSerLoadConstruct && !type->mSerSaveConstructArgs);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[2])(nullptr);
    }
    static void Finish() {}
    static CAiSiloBuildImpl* Make() {
        SerConstructResult result;
        type->mSerLoadConstruct(nullptr,0,nullptr,&result);
        Check(result.mState==kTrackUnowned && result.mType==type && result.mLoadFields);
        auto* s=static_cast<CAiSiloBuildImpl*>(result.mObj);
        Check(!s->mUnit && s->mIncrement==1 && s->mQueue.empty() && s->mStage==0);
        for (auto& item:s->mInfo) Check(!item.weapon && !item.ammo && !item.capacity);
        return s;
    }
    void Save(FILE* f,U n) {
        auto* s=Make();
        if (n&1) s->mUnit=&unit;
        for (U k=0;k<3;++k) s->mInfo[k]={weapons[Owner(n,k)],Ammo(n,k),~Ammo(n,k)};
        for (U k=0;k<Count(n);++k) s->mQueue.push_back(ESiloType(Slot(n,k)));
        s->mStage=ESiloBuildStage(int(n%6)-1);
        s->mIncrement=floats::FromBits(Increment(n));
        bptest::Lexical(RTYPE_Of<std::list<ESiloType>>(),&s->mQueue);
        BinaryWriteArchive archive(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto root:{REF_Make(&unit),REF_Make(&a),REF_Make(&b)}) archive.PreRegisterOwned(root);
        if (Mode(n)) type->mSerSave(&archive,s,0,nullptr);
        else archive.Write(type,s,nullptr);
        RRef owner{};
        RTYPE_Of<SSiloBuildInfo>()->mSerSave(&archive,&s->mInfo[1],0,nullptr);
        WriteUnitWeapon(archive,s->mInfo[0].weapon,&owner);
        auto slot=ESiloType(Slot(n,1));
        archive.Write(RTYPE_Of<ESiloType>(),&slot,&owner);
        RRef{s,type}.Delete();
    }
    void Load(FILE* f,U n) {
        auto* s=Make();
        s->mQueue.push_back(ESiloType(19));
        BinaryReadArchive archive(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto root:{REF_Make(&unit),REF_Make(&a),REF_Make(&b)}) archive.PreRegister(root);
        if (Mode(n)) type->mSerLoad(&archive,s,0,nullptr);
        else archive.Read(type,s,nullptr);
        Check(s->mUnit==(n&1?&unit:nullptr));
        for (U k=0;k<3;++k) {
            auto& item=s->mInfo[k];
            Check(item.weapon==weapons[Owner(n,k)] && item.ammo==Ammo(n,k) && item.capacity==~Ammo(n,k));
        }
        U k=0;
        for (auto value:s->mQueue) Check(value==Slot(n,k++));
        Check(k==Count(n) && s->mStage==int(n%6)-1 && floats::Bits(s->mIncrement)==Stored(n));
        RRef owner{};
        SSiloBuildInfo extra;
        RTYPE_Of<SSiloBuildInfo>()->mSerLoad(&archive,&extra,0,nullptr);
        Check(extra.weapon==s->mInfo[1].weapon && extra.ammo==Ammo(n,1) && extra.capacity==~Ammo(n,1));
        UnitWeapon* weapon;
        ReadUnitWeapon(archive,weapon,&owner);Check(weapon==s->mInfo[0].weapon);
        ESiloType slot;
        archive.Read(RTYPE_Of<ESiloType>(),&slot,&owner);Check(slot==Slot(n,1));
        RRef{s,type}.Delete();
    }
};
} // namespace siloser
int main(int argc,char** argv) {
    return siloser::Cases<siloser::Native>(argc,argv,"siloser64.tmp");
}
