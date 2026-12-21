#include "ResearchTask.h"
#include "BlueprintType.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
template<class Base,class Derived>
void AddBase(BlueprintType<Derived>& t,Derived& object) {
    auto* base=gpg::RTYPE_Of<Base>();
    auto offset=std::uintptr_t(static_cast<Base*>(&object))-std::uintptr_t(&object);
    t.AddBase({base->GetName(),base,int(offset)});
}
} // namespace

gpg::RType* CResearchScriptTask::GetClass() const {
    return gpg::RTYPE_Of<CResearchScriptTask>();
}
gpg::RRef CResearchScriptTask::GetDerivedObjectRef() {
    return {this,GetClass()};
}

void RESEARCH_RegisterTasks() {
    RESEARCH_RegisterList();
    TASK_RegisterReflection();
    static detail::SerializedEnumInfo status(typeid(EResearchQueueStatus),
        "EResearchQueueStatus",".?AW4EResearchQueueStatus@Moho@@",nullptr,nullptr,0);
    RegisterBroadcaster<EResearchQueueStatus>(
        ".?AV?$Broadcaster@W4EResearchQueueStatus@Moho@@@Moho@@",
        ".?AV?$Listener@W4EResearchQueueStatus@Moho@@@Moho@@");
    static BlueprintType<CResearchQueue> queue("CResearchQueue",".?AVCResearchQueue@Moho@@",
        [](auto& t) { t.template Base<Broadcaster<EResearchQueueStatus>>(); });
    detail::RegisterSerializedEnum<EResearchResult>("EResearchResult",".?AW4EResearchResult@Moho@@");
    static BlueprintType<CResearchTask> task("CResearchTask",".?AVCResearchTask@Moho@@",
        [](auto& t) { t.template Base<CTask>(); });
    static BlueprintType<IResearchDispatch> iface("IResearchDispatch",".?AVIResearchDispatch@Moho@@",nullptr);
    static BlueprintType<IResearchDispatchImpl> dispatch("IResearchDispatchImpl",
        ".?AVIResearchDispatchImpl@Moho@@",[](auto& t) {
            IResearchDispatchImpl sample;
            t.mVersion=1;
            t.template Base<CResearchTask>();
            AddBase<IResearchDispatch>(t,sample);
            AddBase<Listener<EResearchQueueStatus>>(t,sample);
        });
    static BlueprintType<CResearchScriptTask> script("CResearchScriptTask",
        ".?AVCResearchScriptTask@Moho@@",[](auto& t) {
            CResearchScriptTask sample;
            t.mVersion=1;
            t.Defaults();
            t.template Base<CResearchTask>();
            AddBase<CScriptObject>(t,sample);
            AddBase<Listener<EResearchCommandEvent>>(t,sample);
        });
}
} // namespace Moho
