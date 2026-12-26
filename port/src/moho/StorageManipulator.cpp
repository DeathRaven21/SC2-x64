#include "StorageManipulator.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "LuaDiagnostic.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "Unit.h"

namespace Moho {
namespace {
using Storage=CStorageManipulator;
LuaMetatableFactory& StorageMethods() {                                        // 0x1577d74
    static LuaMetatableFactory factory{LuaSaveSlot::Storage};
    return factory;
}

template<class Archive> void Fields(Archive* a,void* p,int,gpg::RRef*) {       // 0x726c10, 0x726d50
    using namespace archive_fields;
    auto& m=*static_cast<Storage*>(p);
    Field<IAniManipulator>(*a,m);
    TransferUnowned(*a,m.mUnit);
    Field(*a,m.mMinimum);
    Field(*a,m.mMaximum);
    Field(*a,m.mCurrent);
    Field(*a,m.mResource);
}
} // namespace

void CStorageManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    ECON_RegisterReflection();
    static BlueprintType<Storage> type("CStorageManipulator",".?AVCStorageManipulator@Moho@@",[](auto& t) {
        t.Defaults();
        t.template Base<IAniManipulator>();
    });
    static gpg::SerSaveLoadHelper<Storage> fields(Fields<gpg::ReadArchive>,Fields<gpg::WriteArchive>);
}
gpg::RType* CStorageManipulator::GetClass() const { return gpg::RTYPE_Of<Storage>(); }
gpg::RRef CStorageManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CStorageManipulator::CStorageManipulator(Unit& unit,int bone,EEconResource resource,
                                         gpg::Vector3 minimum,gpg::Vector3 maximum)
    : IAniManipulator(*unit.mActor,*unit.mSim,0),mUnit(&unit),mMinimum(minimum),
      mMaximum(maximum),mCurrent(minimum),mResource(resource) {
    Initialize(mSim->mLua ? StorageMethods().Get(mSim->mLua):LuaObject{});
    AddBone(bone);
    mSet=false;
    if (mController->mPose)
        if (auto* destination=mController->mPose->Bone(bone)) destination->Translate(mCurrent);
}

void CStorageManipulator::Update() {
    if (mBones.empty() || !(mBones[0].flags&0x8000) || !mController ||
        !mController->mPose || !mUnit) return;
    auto* destination=mController->mPose->Bone(mBones[0].index);
    if (!destination) return;
    if (!mUnit->IsBeingBuilt()) {
        float fraction=0;
        auto* economy=mUnit->mArmy ? mUnit->mArmy->GetEconomy():nullptr;
        if (economy) {
            auto& totals=economy->mTotals;
            double capacity=totals.Total(mResource);
            if (capacity>0) fraction=totals.mValues[0][mResource]/float(capacity);
        }
        // The original extrapolates beyond the limits when stored exceeds
        // capacity. It moves one tenth of the way to this target per tick.
        auto target=mMinimum*(1.f-fraction)+mMaximum*fraction;
        mCurrent=mCurrent*.9f+target*.1f;
    }
    destination->Translate(mCurrent);
    Set(true);
}

namespace {
int Create(lua_State* L) {                                                    // 0x726470
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    int bone=LookupBone(*unit->mActor,LuaArgument(L,2));
    EEconResource resource{};
    const char* name=LuaArgument(L,3).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&resource),name ? name:"");
    auto vector=[&](int i) {
        return gpg::Vector3{LuaArgument(L,i).ToNumber(),LuaArgument(L,i+1).ToNumber(),
                            LuaArgument(L,i+2).ToNumber()};
    };
    auto m=std::make_unique<Storage>(*unit,bone,resource,vector(4),vector(7));
    if (!m->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    m.release();
    return 1;
}
const LuaBinding create{"CreateStorageManip",
    "CreateStorageManip(unit, bone, resouceName, minX, minY, minZ, maxX, maxY, maxZ)",
    ani_lua::Invoke<Create>};
} // namespace

StorageLuaBindings::StorageLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.StorageManipulator",StorageMethods(),"CStorageManipulator"),
      mBase(groups.sim,StorageMethods(),AniManipulatorMethods(),"CStorageManipulator",
            "derived from IAniManipulator"),
      mCreate(groups.sim,create) {
    Storage::RegisterReflection();
}
} // namespace Moho
