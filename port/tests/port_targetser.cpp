#include "../src/moho/CommandTargetReflect.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "targetser_fixture.h"

namespace targetser {
using namespace Moho;
using namespace gpg;
static RType *target,*kind;
struct Native {
    std::unique_ptr<Unit> unit=std::make_unique<Unit>();
    std::unique_ptr<Entity> entity=std::make_unique<Entity>();
    CAiTarget value;

    static void Init() {
        TARGET_RegisterReflection();
        Unit::RegisterReflection();
        SER_RunHelpers();
        kind=bptest::Describe<EAiTargetType>();
        target=bptest::Describe<CAiTarget>();
        auto& t=static_cast<REnumType&>(*kind);
        std::printf("%s",t.mPrefix);
        for (auto& e:t.mEnums) std::printf(" %d=%s",e.mValue,e.mName);
        std::puts("");
    }
    static void Finish() {}
    void Assign(const Sample& s) {
        value.mType=int(s.type);
        auto type=EAiTargetType(value.mType);
        EAiTargetType* empty=nullptr;
        for (auto p:{empty,&type}) {
            auto ref=REF_MakeDynamic(p);
            Check(ref.mObj==p && ref.mType==kind);
        }
        value.mEntity.Set(!s.entity?nullptr:s.entity==1?unit.get():entity.get());
        std::memcpy(&value.mPosition,s.point,12);
        value.mBone=int(s.bone);
        value.mMobile=s.mobile;
    }
    void Trace() {
        auto p=value.mEntity.Get();
        Check(!p || p==unit.get() || p==entity.get());
        Report(value.mType,!p?0:p==unit.get()?1:2,&value.mPosition,value.mBone,value.mMobile);
        if (unit) Show(bool(static_cast<Entity*>(unit.get())->mWeakHead));
        if (entity) Show(bool(entity->mWeakHead));
    }
    void Save(FILE* f,U mode) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        w.PreRegisterOwned(REF_MakeDynamic(unit.get()));
        w.PreRegisterOwned(REF_MakeDynamic(entity.get()));
        if (mode==0) w.Write(target,&value,nullptr);
        else target->mSerSave(&w,&value,0,nullptr);
        w.Write(kind,&value.mType,nullptr);
    }
    void Load(FILE* f,U mode) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        r.PreRegister(REF_MakeDynamic(unit.get()));
        r.PreRegister(REF_MakeDynamic(entity.get()));
        if (mode==0) r.Read(target,&value,nullptr);
        else target->mSerLoad(&r,&value,0,nullptr);
        int t=0;
        r.Read(kind,&t,nullptr);
        Check(t==value.mType);
    }
    void Drop(bool first) { if (first) unit.reset();else entity.reset(); }
};
} // namespace targetser
int main(int argc,char** argv) {
    return targetser::Cases<targetser::Native>(argc>1?std::atoi(argv[1]):512,"targetser64.tmp");
}
