#include "../src/moho/UnitBlueprint.h"
#include "blueprint_vector.h"

namespace abilityvec {
using namespace Moho;
static void Labels(std::vector<std::string>& values,U code,bool fill) {
    if (fill) values.resize(code%5);
    Check(values.size()==code%5);
    for (U i=0;i<values.size();++i) {
        if (fill) values[i]=Label(code,i+7);
        Check(values[i]==Label(code,i+7));
    }
}
static void Sample(RUnitBlueprintTransportBones& item,U code,bool fill) {
    if (fill) item.mTransportType=Label(code,0);
    Check(item.mTransportType==Label(code,0));
    Labels(item.mBones,code,fill);
}
static void Sample(RUnitBlueprintBuildArmManipulator& item,U code,bool fill) {
    if (fill) {
        item.mPitchSlew=float(code);
        item.mYawSlew=-float(code);
        item.mAimBone=Label(code,0);
        item.mPitchBone=Label(code,1);
        item.mYawBone=Label(code,2);
        item.mAutoInitiateRepairCommand=bool(code%2);
    }
    Check(item.mPitchSlew==float(code) && item.mYawSlew==-float(code));
    Check(item.mAimBone==Label(code,0) && item.mPitchBone==Label(code,1) && item.mYawBone==Label(code,2));
    Check(item.mAutoInitiateRepairCommand==bool(code%2));
}
static void Sample(RUnitBlueprintUpgradeInfo& item,U code,bool fill) {
    if (fill) { item.mERUpgrade=ERuleBPUnitUpgradeType(code%4); item.mEnabled=bool(code%2); }
    Check(int(item.mERUpgrade)==int(code%4) && item.mEnabled==bool(code%2));
    Labels(item.mUpgradeUnits,code,fill);
}
static void Sample(RUnitBlueprintAbilityInfo& item,U code,bool fill) {
    if (fill) { item.mBlueprint=Label(code,0); item.mSlot=Label(code,1); }
    Check(item.mBlueprint==Label(code,0) && item.mSlot==Label(code,1));
}

template<class T> struct Direct {
    using Vector=std::vector<T>;
    gpg::RType* type=gpg::RTYPE_Of<Vector>();
    const gpg::RIndexed* index=type->IsIndexed();
    Vector data;
    gpg::RRef owner{&data,type};
    Direct() {
        Check(index && type->mSize==sizeof(Vector) && type->mSerLoad && type->mSerSave);
        std::printf("%s %d\n",type->GetName(),type->mVersion);
    }
    void CheckList(Vector& list,bool fill) {
        Check(unsigned(index->GetCount(&list))==Count());
        for (U i=0;i<Count();++i) {
            auto ref=index->SubscriptIndex(&list,i);
            Check(ref.mObj==&list[i] && ref.mType==gpg::RTYPE_Of<T>());
            if constexpr (std::is_same_v<T,RResId>) {
                auto name=Label(Code(i),i);
                if (fill) list[i].mName=name;
                Check(list[i].mName==name);
            } else {
                auto value=std::is_same_v<T,float> ? T(-float(Code(i))*.25f) : T(Code(i));
                if (fill) list[i]=value;
                Check(list[i]==value);
            }
        }
    }
    void Save(FILE* f,U n) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Vector previous;
        for (trial=0;trial<n;++trial) {
            index->SetCount(&data,Count());
            CheckList(data,true);
            Vector copy(data);
            CheckList(copy,false);
            previous=copy;
            CheckList(previous,false);
            if (trial==1) data.reserve(32);
            if (trial%2) data.swap(copy);
            CheckList(data,false);
            Lexical(type->GetName(),type->GetLexical(owner),&data);
            out.Write(type,&data,&owner);
        }
    }
    void Load(FILE* f,U n) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (trial=0;trial<n;++trial) {
            in.Read(type,&data,&owner);
            CheckList(data,false);
        }
    }
};
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 896;
    UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    constexpr const char* file="unitvec64.tmp";
    Cases<Direct<unsigned char>,7>(n,file,0);
    Cases<Direct<RResId>,7>(n,file,1);
    Cases<Direct<float>,7>(n,file,2);
    Cases<Driver<RUnitBlueprintTransportBones,Sample>,7>(n,file,3);
    Cases<Driver<RUnitBlueprintBuildArmManipulator,Sample>,7>(n,file,4);
    Cases<Driver<RUnitBlueprintUpgradeInfo,Sample>,7>(n,file,5);
    Cases<Driver<RUnitBlueprintAbilityInfo,Sample>,7>(n,file,6);
}
