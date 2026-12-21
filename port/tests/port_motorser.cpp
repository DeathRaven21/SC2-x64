#include "../src/moho/MotorArchive.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/ScriptState.h"
#include "blueprint_types.h"
#include "motorser_fixture.h"
extern "C" {
#include <lua.h>
}

namespace motorser {
using namespace Moho;
using namespace gpg;

struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    MotorFallDown live;
    MotorSinkAway other;

    static void Setup() {
        MOTOR_RegisterReflection();
        MOTOR_RegisterReflection();
        SER_RunHelpers();
        auto* base=bptest::Describe<Motor>();
        auto* fall=bptest::Describe<MotorFallDown>();
        auto* sink=bptest::Describe<MotorSinkAway>();
        for (auto* t:{fall,sink}) {
            SerConstructResult result;
            t->mSerLoadConstruct(nullptr,0,nullptr,&result);
            Check(result.mObj && result.mType==t && result.mState==kTrackUnowned && result.mLoadFields);
            RRef ref{result.mObj,t};
            auto motor=REF_UpcastStatic(ref,base);
            Check(motor.mType==base && motor.mObj==result.mObj);
            auto script=REF_UpcastStatic(ref,RTYPE_Of<CScriptObject>());
            auto* object=static_cast<CScriptObject*>(script.mObj);
            Check(object && object->GetClass()==t && object->GetDerivedObjectRef().mObj==ref.mObj);
            ref.Delete();
        }
    }
    static void Finish() {
        Check(!MotorFallDown::InstanceCount() && !MotorSinkAway::InstanceCount());
    }
    void Run(const std::string& code) {
        Check(!vm.Run(code,"@motor") && !lua_gettop(L));
    }
    Native() {
        CScriptObject::Register(L);
        Run(init);
        lua_getglobal(L,"current");
        Check(live.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        Run(name);
    }
    static void Set(Motor& m,const Data& d) {
        if (auto* p=dynamic_cast<MotorFallDown*>(&m)) {
            p->mHeading=d.heading;
            p->mAngle=d.angle;
            p->mSpeed=d.speed;
            p->mUprooted=d.uprooted;
        } else dynamic_cast<MotorSinkAway&>(m).mSpeed=d.speed;
    }
    static void Expect(Motor& m,const Data& d,bool falling) {
        if (falling) {
            auto* p=dynamic_cast<MotorFallDown*>(&m);
            Check(p && p->mHeading==d.heading && p->mAngle==d.angle && p->mSpeed==d.speed
                    && p->mUprooted==d.uprooted);
        } else Check(dynamic_cast<MotorSinkAway&>(m).mSpeed==d.speed);
    }
    void Save(FILE* f,const Data& d) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Kore::LuaArchive session(a,L);
        RRef owner{};
        a.Write(RTYPE_Of<Motor>(),static_cast<Motor*>(&live),&owner);
        for (Motor* p:{static_cast<Motor*>(&live),static_cast<Motor*>(&other)}) {
            Set(*p,d);
            auto ref=REF_MakeDynamic(p);
            if (d.i%3==0) a.Write(ref.mType,ref.mObj,nullptr);
            else ref.mType->mSerSave(&a,ref.mObj,0,nullptr);
        }
        std::unique_ptr<Motor> p;
        if (d.HasOwned()) {
            if (d.Fall()) p=std::make_unique<MotorFallDown>();
            else p=std::make_unique<MotorSinkAway>();
            Set(*p,d);
        }
        WriteMotor(a,p,&owner);
    }
    void Load(FILE* f,const Data& d) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Kore::LuaArchive session(a,L);
        RRef owner{};
        a.Read(RTYPE_Of<Motor>(),static_cast<Motor*>(&live),&owner);
        for (Motor* p:{static_cast<Motor*>(&live),static_cast<Motor*>(&other)}) {
            auto ref=REF_MakeDynamic(p);
            if (d.i%3==0) a.Read(ref.mType,ref.mObj,nullptr);
            else ref.mType->mSerLoad(&a,ref.mObj,0,nullptr);
            Expect(*p,d,p==&live);
        }
        std::unique_ptr<Motor> p;
        if (d.i%3) p=std::make_unique<MotorSinkAway>();
        ReadMotor(a,p,&owner);
        Check(bool(p)==d.HasOwned());
        if (p) Expect(*p,d,d.Fall());
        Check(live.Table().Push() && CScriptObject::Find(L,-1)==&live);
        lua_setglobal(L,"current");
    }
};
} // namespace motorser
int main(int argc,char** argv) { return motorser::Cases<motorser::Native>(argc,argv); }
