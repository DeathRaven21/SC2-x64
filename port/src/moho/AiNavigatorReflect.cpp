#include "AiNavigatorReflect.h"
#include "AiNavigator.h"
#include "BlueprintType.h"
#include "CommandMoveReflect.h"
#include <type_traits>
#include "RWeakPtrType.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;
using Channel=Broadcaster<EAiNavigatorEvent>;
using Land=CAiNavigatorLand;
using Air=CAiNavigatorAir;

template<class T,class B>
void Base(BlueprintType<T>& type,T& object,B* base) {
    auto* info=RTYPE_Of<B>();
    int offset=int(std::uintptr_t(base)-std::uintptr_t(&object));
    type.AddBase({info->GetName(),info,offset});
}
void DescribeInterface(BlueprintType<IAiNavigator>& type) {
    Land sample;
    Base<IAiNavigator>(type,sample,static_cast<Channel*>(&sample));
}
void DescribeImpl(BlueprintType<CAiNavigatorImpl>& type) {
    Land sample;
    type.mVersion=1;
    Base<CAiNavigatorImpl>(type,sample,static_cast<IAiNavigator*>(&sample));
    Base<CAiNavigatorImpl>(type,sample,static_cast<CTask*>(&sample));
    Base<CAiNavigatorImpl>(type,sample,static_cast<CScriptObject*>(&sample));
}
template<class T> void Describe(BlueprintType<T>& type) {
    type.template Base<CAiNavigatorImpl>();
}

template<class T> void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {
    result->SetUnowned(REF_MakeDynamic(new T),0);
}
template<class T> void Destroy(void* p) { delete static_cast<T*>(p); }

template<class T> void Field(ReadArchive& a,T& value) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Field(WriteArchive& a,T& value) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&value,&owner);
}
void UnitRef(ReadArchive& a,Unit*& unit) {
    RRef owner{};
    unit=RWeakPtrType<Unit>::ReadTarget(&a,&owner);
}
void UnitRef(WriteArchive& a,Unit*& unit) {
    RRef owner{};
    RWeakPtrType<Unit>::WriteTarget(&a,unit,&owner);
}
SOCellPos Cell(ReadArchive& a,SOCellPos) {
    unsigned word;
    a.ReadUInt(&word);
    return {std::int16_t(word),std::int16_t(word>>16)};
}
SOCellPos Cell(WriteArchive& a,SOCellPos p) {
    a.WriteUInt(std::uint16_t(p.x)|(unsigned(std::uint16_t(p.z))<<16));
    return p;
}
template<class A> void Interface(A* a,void* p,int,RRef*) {                   // 0x65ffd0, 0x65ffe0
    Field(*a,static_cast<Channel&>(*static_cast<IAiNavigator*>(p)));
}
template<class A> void Impl(A* a,void* p,int,RRef*) {                         // 0x665be0, 0x665d10
    auto& nav=*static_cast<CAiNavigatorImpl*>(p);
    Field(*a,static_cast<IAiNavigator&>(nav));
    Field(*a,static_cast<CScriptObject&>(nav));
    Field(*a,static_cast<CTask&>(nav));
    UnitRef(*a,nav.mUnit);
    if constexpr (std::is_same_v<A,ReadArchive>) nav.SetSyncCell(Cell(*a,{}));
    else Cell(*a,nav.GetSyncCell());
    Field(*a,nav.mStatus);
}
template<class A> void Ground(A* a,void* p,int,RRef*) {                       // 0x665e50, 0x665f60
    auto& nav=*static_cast<Land*>(p);
    Field(*a,static_cast<CAiNavigatorImpl&>(nav));
    Field(*a,static_cast<WeakPtr<Entity>&>(nav.mTracked));
    Field(*a,nav.mGoal);
    if constexpr (std::is_same_v<A,ReadArchive>) nav.mGoalCell=Cell(*a,{});
    else Cell(*a,nav.mGoalCell);
    Field(*a,nav.mMovement);
    if constexpr (std::is_same_v<A,ReadArchive>) {
        if (nav.mUnit && nav.mUnit->mNavigationAgent && nav.mStatus!=AINAVSTATUS_Idle) {
            auto goal=nav.GoalPosition();
            nav.RequestGoal({goal.x,goal.y},true);
        }
    }
}
template<class A> void Flight(A* a,void* p,int,RRef*) {                       // 0x666060, 0x666150
    auto& nav=*static_cast<Air*>(p);
    Field(*a,static_cast<CAiNavigatorImpl&>(nav));
    Field(*a,static_cast<WeakPtr<Entity>&>(nav.mTracked));
    Field(*a,nav.mRequested);
    Field(*a,nav.mGoal);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadBool(&nav.mUnknown84);
    else a->WriteBool(nav.mUnknown84);
}
} // namespace

void NAVIGATOR_RegisterReflection() {
    Unit::RegisterReflection();
    UNIT_RegisterEnums();
    NAVIGATOR_RegisterEvents();
    static BlueprintType<IAiNavigator> iface("IAiNavigator",".?AVIAiNavigator@Moho@@",DescribeInterface);
    static SerSaveLoadHelper<IAiNavigator> ifaceData(Interface<ReadArchive>,Interface<WriteArchive>);
    static BlueprintType<CAiNavigatorImpl> impl("CAiNavigatorImpl",".?AVCAiNavigatorImpl@Moho@@",DescribeImpl);
    static SerSaveLoadHelper<CAiNavigatorImpl> control(Impl<ReadArchive>,Impl<WriteArchive>);
    static BlueprintType<Land> land("CAiNavigatorLand",".?AVCAiNavigatorLand@Moho@@",Describe<Land>);
    static SerConstructHelper<Land> restoreLand(Construct<Land>,Destroy<Land>);
    static SerSaveLoadHelper<Land> ground(Ground<ReadArchive>,Ground<WriteArchive>);
    static BlueprintType<Air> air("CAiNavigatorAir",".?AVCAiNavigatorAir@Moho@@",Describe<Air>);
    static SerConstructHelper<Air> restoreAir(Construct<Air>,Destroy<Air>);
    static SerSaveLoadHelper<Air> flight(Flight<ReadArchive>,Flight<WriteArchive>);
}
} // namespace Moho
